// Offline production tool. Windows OneCore TTS, mono 16 kHz, packed IMA ADPCM.
// Build separately. No dependency on speech services while playing.
using System;
using System.IO;
using System.Text;
using System.Runtime.InteropServices;
using System.Collections.Generic;
internal static class RenderLines {
 static readonly int[] steps={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
 static readonly int[] shift={-1,-1,-1,-1,2,4,6,8};
 static byte[] Pack(byte[] samples){
    int n=samples.Length/2,peak=0;var pcm=new short[n];Buffer.BlockCopy(samples,0,pcm,0,n*2);
    int end=0,start=n;
    for(int i=0;i<n;++i){int v=Math.Abs((int)pcm[i]);peak=Math.Max(peak,v);if(v>110){start=Math.Min(start,i);end=i;}}
    if(peak<500||n<12000||n>250000)throw new InvalidDataException("samples "+n+" peak "+peak);
    start=Math.Max(0,start-850);end=Math.Min(n,end+2600);int count=(end-start)&~1;
    var output=new byte[count/2];int index=0,predict=0;
    for(int i=0;i<count;++i){
      int d=pcm[i+start]*27200/peak-predict;int s=steps[index],code=0,value=s>>3;
      if(d<0){d=-d;code=8;}
      if(d>=s){code|=4;d-=s;value+=s;}s>>=1;
      if(d>=s){code|=2;d-=s;value+=s;}s>>=1;
      if(d>=s){code|=1;value+=s;}
      predict=Math.Max(-32768,Math.Min(32767,predict+((code&8)==0?value:-value)));
      index=Math.Max(0,Math.Min(88,index+shift[code&7]));
      output[i/2]|=(byte)(code<<((i&1)*4));
    }
    return output;
 }
 static object New(string name){return Activator.CreateInstance(Type.GetTypeFromProgID("SAPI."+name,true));}
 [STAThread] static void Main(string[] args){
    int voice=int.Parse(args[0]);string db=args[1];string dir=Path.GetDirectoryName(db);
    dynamic speaker=New("SpVoice"),token=New("SpObjectToken");
    bool english=Path.GetFileName(db).StartsWith("en.",StringComparison.OrdinalIgnoreCase);
    string id=english?new[]{"David","Zira","Mark"}[voice]:new[]{"Paul","Julie","Hortense"}[voice];
    if(english)dir=Path.Combine(dir,"en");
    token.SetId(@"HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech_OneCore\Voices\Tokens\MSTTS_V110_"+(english?"enUS_":"frFR_")+id+"M");
    speaker.Voice=token;Console.WriteLine(speaker.Voice.GetDescription());
    int num=0;
    foreach(var row in File.ReadAllLines(db,Encoding.UTF8)){
       if(row.Length==0)continue;
       var pair=row.Split('\t');int key=int.Parse(pair[0]);
       if(pair.Length!=2||pair[1].Length>151)throw new InvalidDataException(row);
       if(args.Length>2&&key/64<int.Parse(args[2]))continue;
       if(args.Length>3&&key/64>=int.Parse(args[3]))continue;
       string folder=Path.Combine(dir,"v"+voice);Directory.CreateDirectory(folder);
       var file=Path.Combine(folder,key+".ima");
       if(File.Exists(file)&&new FileInfo(file).Length>4000)continue;
       dynamic audio=New("SpMemoryStream");audio.Format.Type=18;speaker.AudioOutputStream=audio;
       int group=key/64;int rate=(group==14||group==28||group==31)?1:(group==8||group==16||group==26||group==29)?-1:0;
       speaker.Rate=rate;speaker.Speak(pair[1],16);
       byte[] result=Pack((byte[])audio.GetData());
       File.WriteAllBytes(file,result);num++;
       Marshal.FinalReleaseComObject(audio);
       if(num%256==0)Console.WriteLine(id+" "+num);
    }
    Console.WriteLine(id+" done "+num);
 }
}
