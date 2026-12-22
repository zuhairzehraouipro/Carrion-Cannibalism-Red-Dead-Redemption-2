// Optional ScriptHookRDR2DotNet 2.2 bridge. Reads only new enRAGE log events.
// No dependency on private methods or changes to NemesisMod or its save files.
using System;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Collections.Generic;
using System.Runtime.InteropServices;
namespace Carrion {
    internal class Person {
        internal string Name;
        internal int Handle;
        internal uint Id, Model;
    }
    internal class EventReader {
        internal Action<int,Person,int> Send;
        internal Dictionary<string,Person> people=new Dictionary<string,Person>(StringComparer.OrdinalIgnoreCase);
        internal HashSet<string> ambiguous=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        internal Dictionary<string,int> seen=new Dictionary<string,int>(StringComparer.OrdinalIgnoreCase);
        static readonly Regex named=new Regex(@"^(?:NAMING met |TALK prompt on |TALK no prompt for |SOCIAL prompt '.*?' on )(.{2,52}?) \(ped (\d+)\)");
        static readonly Regex like=new Regex(@"^LIKE ([^:]{2,52}): (-?\d+) -> (-?\d+) \((.{1,140})\)");
        static readonly Regex talk=new Regex(@"^TALK (.{2,52}?): (remembers your insult|you asked|you talked|answered|told you|spoke to you|conversation)");
        static readonly Regex death=new Regex(@"^PEOPLE (.{2,52}?): killed by you near ");
        internal static uint Tag(string t) {
            uint result=2166136261;foreach(char x in t.ToLowerInvariant())result=unchecked((result^x)*16777619);
            return result==0?1:result;
        }
        internal Person Contact(string name) {
            Person p;
            if(ambiguous.Contains(name))return new Person{Name=name};
            if(!people.TryGetValue(name,out p))p=new Person{Name=name};
            int h;if(seen.TryGetValue(name,out h))p.Handle=h;
            return p;
        }
        internal void Parse(string line){
            if(line.Length>850)return;
            int pos=line.IndexOf("] ",StringComparison.Ordinal);if(pos>=0)line=line.Substring(pos+2);
            Match m=named.Match(line);int h;
            if(m.Success&&int.TryParse(m.Groups[2].Value,out h)&&h>0){
                string name=m.Groups[1].Value;
                if(seen.Count>=256)seen.Clear();seen[name]=h;
                Send(1,Contact(name),0);return;
            }
            m=like.Match(line);
            int before,after;
            if(m.Success&&Int32.TryParse(m.Groups[2].Value,out before)&&Int32.TryParse(m.Groups[3].Value,out after)){
                int delta=after-before;string reason=m.Groups[4].Value.ToLowerInvariant();
                if(delta>0)Send(reason.Contains("favour")||reason.Contains("saved")?3:2,Contact(m.Groups[1].Value),delta);
                if(delta<0)Send(4,Contact(m.Groups[1].Value),delta);
                return;
            }
            m=talk.Match(line);
            if(m.Success){bool bad=m.Groups[2].Value.StartsWith("remembers");Send(bad?4:2,Contact(m.Groups[1].Value),bad?-4:3);return;}
            m=death.Match(line);if(m.Success)Send(5,Contact(m.Groups[1].Value),0);
        }
        static readonly Regex entry=new Regex(@"""(?<k>Name|Model|AcqId|NemesisId|Handle)""\s*:\s*(?:""(?<v>[^""\\]{1,70})""|(?<v>\d+))");
        internal static uint Jo(string s){
            uint v=0;foreach(char c in s.ToLowerInvariant()){v+=c;v+=v<<10;v^=v>>6;}v+=v<<3;v^=v>>11;return v+(v<<15);
        }
        internal void Index(string text){
            string n=null,kind=null,key=null;
            foreach(Match m in entry.Matches(text)){
                string v=m.Groups["v"].Value;
                switch(m.Groups["k"].Value){
                    case "Name":n=v;kind=key=null;break;
                    case "Model":kind=v;break;
                    case "AcqId":case "NemesisId":if(key==null)key=v;break;
                    case "Handle":
                        if(n!=null&&kind!=null&&key!=null&&people.Count<8000){
                            uint id=Tag(key);Person previous;
                            if(people.TryGetValue(n,out previous)&&previous.Id!=id)ambiguous.Add(n);
                            else people[n]=new Person{Name=n,Id=id,Model=Jo(kind)};
                        }
                        n=kind=key=null;break;
                }
            }
        }
        internal string carry="";
        internal long offset=-1;
        internal void Tail(string file,bool active){
            using(var f=new FileStream(file,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
                if(!active||offset<0||offset>f.Length||f.Length-offset>256*1024){offset=f.Length;carry="";return;}
                if(offset==f.Length)return;
                f.Position=offset;
                var bytes=new byte[(int)Math.Min(16384L,f.Length-offset)];
                int count=f.Read(bytes,0,bytes.Length);
                if(count<=0)return;
                int cut=Array.LastIndexOf(bytes,(byte)10,count-1,count);
                if(cut<0){if(count>=16384)offset+=count;return;}
                string data=Encoding.UTF8.GetString(bytes,0,cut+1);offset+=cut+1;
                foreach(string row in data.Split('\n'))if(row.Length>0)Parse(row.TrimEnd('\r'));
            }
        }
    }
#if !CHECK
    public sealed class CarrionBridge:RDR2.Script {
        [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]static extern IntPtr GetModuleHandle(string name);
        [DllImport("kernel32.dll",CharSet=CharSet.Ansi,ExactSpelling=true)]static extern IntPtr GetProcAddress(IntPtr mod,string name);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate uint GetSession();
        [UnmanagedFunctionPointer(CallingConvention.Cdecl,CharSet=CharSet.Unicode)]delegate int SendEvent(uint session,int type,int handle,uint model,int amount,uint id,[MarshalAs(UnmanagedType.LPWStr)]string name);
        readonly string dir=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"Rockstar Games","Red Dead Redemption 2","enRAGE");
        EventReader reader=new EventReader();uint current;GetSession session;SendEvent send;
        int skip,errors,round;DateTime nextIndex=DateTime.MinValue,lastChange=DateTime.MinValue;
        System.Threading.Tasks.Task<EventReader> index;
        IntPtr module;
        public CarrionBridge(){
            Interval=380;Tick+=OnTick;
        }
        static void Log(string line){
            try{File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"scripts","CarrionBridge.log"),DateTime.Now.ToString("HH:mm:ss")+" "+line+Environment.NewLine);}catch{}
        }
        void OnTick(object sender,EventArgs args){
            try{
                if(skip>0){--skip;return;}
                IntPtr m=GetModuleHandle("Cannibalism.asi");
                if(m==IntPtr.Zero){module=m;current=0;index=null;skip=8;return;}
                if(m!=module){
                    var a=GetProcAddress(m,"CarrionSession3");var b=GetProcAddress(m,"CarrionFeed3");
                    if(a==IntPtr.Zero||b==IntPtr.Zero){skip=12;return;}
                    session=(GetSession)Marshal.GetDelegateForFunctionPointer(a,typeof(GetSession));
                    send=(SendEvent)Marshal.GetDelegateForFunctionPointer(b,typeof(SendEvent));module=m;
                }
                string file=Path.Combine(dir,"grudges.log");uint now=session();
                if(current!=now){
                    current=now;++round;reader=new EventReader();index=null;nextIndex=lastChange=DateTime.MinValue;
                    reader.Send=Forward;
                    if(now!=0&&round<10)Log("Carrion 4 | live="+File.Exists(file)+" | session="+now);
                }
                if(!File.Exists(file)){skip=10;return;}
                if(current==0)return;
                reader.Tail(file,true);send(current,0,0,0,0,0,"");
                if(index!=null&&index.IsCompleted){
                    if(!index.IsFaulted&&index.Result!=null){reader.people=index.Result.people;reader.ambiguous=index.Result.ambiguous;}
                    else if(index.IsFaulted){var ignore=index.Exception;}
                    index=null;
                }
                if(DateTime.UtcNow<nextIndex||index!=null)return;
                nextIndex=DateTime.UtcNow.AddSeconds(35);
                string db=Path.Combine(dir,"fingerprints2.json");var changed=File.GetLastWriteTimeUtc(db);
                if(!File.Exists(db)||lastChange==changed)return;
                lastChange=changed;
                index=System.Threading.Tasks.Task.Factory.StartNew(delegate{
                    try{var parsed=new EventReader();
                        using(var f=new FileStream(db,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
                            if(f.Length>8*1024*1024)return null;
                            using(var r=new StreamReader(f,Encoding.UTF8))parsed.Index(r.ReadToEnd());
                        }return parsed;
                    }catch{return null;}
                });
            }catch(Exception e){if(++errors<6)Log("Waiting "+e.GetType().Name);skip=5;}
        }
        void Forward(int type,Person p,int amount){
            send(current,type,p.Handle,p.Model,amount,p.Id,p.Name);
        }
    }
#endif
}
