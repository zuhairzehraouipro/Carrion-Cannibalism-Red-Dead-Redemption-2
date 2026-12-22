using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
namespace Carrion{
class Checks{
 static void Require(bool value){if(!value)throw new Exception("Test failed");}
 static void Main(string[] args){
  EventReader r=new EventReader();
  string sample="{\"a\":{\"Name\":\"Dale North\",\"Model\":\"a_m_m_armtownfolk_01\",\"AcqId\":\"abc\",\"Handle\":832}}";r.Index(sample);
  int positive=0,named=0,harm=0,dead=0,help=0;
  r.Send=delegate(int t,Person p,int d){
   if(t==1)named++;
   if(t==2)positive++;
   if(t==3)help++;
   if(t==4)harm++;
   if(t==5)dead++;
   if(p.Name=="Dale North")Require(p.Handle==716&&p.Id!=0&&p.Model==EventReader.Jo("a_m_m_armtownfolk_01"));
  };
  string path=Path.GetTempFileName();
  try{
   File.WriteAllText(path,"[11:00:00] LIKE Dale North: 1 -> 5 (Greet)\n");r.Tail(path,true);
   Require(positive==0);
   File.AppendAllText(path,"[11:00:10] NAMING met Dale North (ped 716)\n[11:00:11] LIKE Dale North: 5 -> 10 (Greet)");
   r.Tail(path,true);Require(named==1&&positive==0);File.AppendAllText(path,"\n[11:00:12] LIKE Dale North: 10 -> 27 (favour: saved)\n");
   r.Tail(path,true);r.Tail(path,true);Require(positive==1&&help==1);
   File.AppendAllText(path,"[11:02:01] LIKE Dale North: 27 -> 5 (Punch)\n[11:05:00] PEOPLE Dale North: killed by you near Valentine\n");
   r.Tail(path,true);Require(harm==1&&dead==1);
   File.WriteAllText(path,"[11:06:00] LIKE Dale North: 0 -> 9 (Greet)\n");r.Tail(path,true);Require(positive==1);
  }finally{File.Delete(path);}
  Console.WriteLine("OK bridge tail, no old rewards, joined record, greet, favour, insult, death, rotation");
  if(args.Length>0&&!String.IsNullOrEmpty(args[0])){
    r=new EventReader();r.Index(File.ReadAllText(Path.Combine(args[0],"fingerprints2.json")));
    Require(r.people.Count>10);int[] totals=new int[7];
    r.Send=delegate(int t,Person p,int d){totals[t]++;};
    foreach(string row in File.ReadLines(Path.Combine(args[0],"grudges.log")))r.Parse(row);
    Console.WriteLine("Read only: names {0}, contacts {1}, positive {2}, favours {3}, negative {4}, kills {5}",r.people.Count,totals[1],totals[2],totals[3],totals[4],totals[5]);
  }
 }
}
}
