#pragma once
#include <cstdint>
#include <cstddef>

// 狗族原声 · 雨停以前
// Each cell is an eighth note. "-" sustains, "." rests. Lowercase starts
// at middle C, uppercase one octave above. i j k l m = C# Eb F# Ab Bb.
// u v w x are G3 A3 B3 Bb3. The score is independent of gameplay RNG.
namespace score {
enum Cue { Rain,Club,Stairs,Foundry,Chase,Dragon,King,Erase,Bell,Highway,Hunt,
    Reverse,Mist,Light,Dust,Twin,Lost,Rescue,Pine,Mirror,Snow,Thunder,Cocoon,
    Credits,Lobby,Raid,Clear,Defeat,Count };
enum Tone { Felt,Reed,Glass,Pluck,Bow,Pulse,Brass,Keys,Sub,Chug,
            Kick,Snare,Hat,Tom,Iron,Wash,ToneCount };
enum Feel { Ballad,Lounge,Steps,Forge,Dash,Siege,Procession,Lament,Waltz,
            Clock,Broken,Air,House,Half,March,Drive };
enum Harmony { dm,bb,gm,cc,am,ff,a7,eb,gg,em,bm,b7,dd,fsm,e7,cm,ab,f7,
               g7,ds,ed,cs,fc,bflat,dim,HarmonyCount };
struct Chord { int bass, notes[4]; };
// Explicit inversions keep the inner lines in a compact register.
inline constexpr Chord voicings[]={
    {38,{53,57,60,64}}, {34,{53,58,62,69}}, {31,{53,58,62,67}},
    {36,{52,55,62,67}}, {33,{52,57,60,67}}, {29,{53,57,60,64}},
    {33,{52,55,61,69}}, {39,{55,58,62,65}}, {31,{50,55,59,69}},
    {40,{55,59,62,66}}, {35,{54,57,62,66}}, {35,{51,57,63,66}},
    {38,{54,57,62,64}}, {30,{52,57,61,66}}, {40,{52,56,62,71}},
    {36,{51,55,58,62}}, {32,{51,55,60,63}}, {29,{53,57,63,67}},
    {31,{53,55,59,62}}, {38,{50,57,62,67}}, {40,{52,55,60,64}},
    {36,{53,55,60,67}}, {36,{53,57,60,65}}, {38,{53,58,62,65}},
    {37,{52,55,58,64}}
};
static_assert(sizeof(voicings)/sizeof(Chord)==HarmonyCount);
struct Song {
    const char* title;
    int bpm,eighths;
    Tone first,answer;
    Feel feel;
    int transpose;
    Harmony chord[16];
    const char* phrase[16];
};
constexpr int note(char c){
    if(c>='A'&&c<='M')return note(char(c+32))+12;
    switch(c){
        case 'c':return 60;case 'i':return 61;case 'd':return 62;case 'j':return 63;
        case 'e':return 64;case 'f':return 65;case 'k':return 66;case 'g':return 67;
        case 'l':return 68;case 'a':return 69;case 'm':return 70;case 'b':return 71;
        case 'u':return 55;case 'v':return 57;case 'w':return 59;case 'x':return 58;
        default:return 0;
    }
}
inline constexpr Song songs[]={
// The interval D–A, then E–F, comes back as E–F# after the rain.
{"雨停以前",84,8,Felt,Reed,Ballad,0,
 {dm,bb,ff,cc,gm,dm,bb,a7, ff,ed,dm,am,bb,gm,a7,dm},
 {"d--a.ef-","d--.c-df","a---g-fe","g--.e-c.","d--m.a-g","f-a.D---","C--am-fd","e---.i-e",
  "a--C.E-F","E--.DC-g","a---D-Ca","g-e.c---","f--a.m-C","D--.md-g","e---i-ev","d-----.."}},
{"放学后两站",96,8,Keys,Pluck,Lounge,2,
 {ff,am,bb,cc,ff,dm,gm,cc,am,dm,bb,cc,gm,am,bb,fc},
 {".a-g.fa-","C--a.g-e","f-.d.f-a","g---.c-e","f--.ac-C","a--f.e-d",".d-g.am-","g-e-c-..",
  "e.a-C--E","D--.a-fe","d.f-m--a","g---..eg","m--g.d-f","e-.a.C--","a--mf-.d","f-----.."}},
{"楼梯间的回声",78,6,Pluck,Glass,Steps,-2,
 {dm,dm,eb,bb,gm,ds,eb,a7,dm,bb,gm,cm,eb,dim,a7,ds},
 {"d-.v.d","e--.f-","j--.g-","f---..",".d-x.d","a--.g-",".j.f-m","e-----",
  "a-d.D-","m---a-","g..d-g","j-g.C-","m--.gf","e-.i.g","a---.i","d---.."}},
{"炉心三百米",116,8,Chug,Brass,Forge,0,
 {dm,dm,eb,ds,bb,gm,eb,a7,dm,ff,gm,eb,bb,gm,dim,a7},
 {"d.d--.vf",".d-a.d-.","j-j..gm-","a--g.d-.","f..m-a-f","d-g..d-x","j--.j-gf","e-i.ev..",
  "D-.a.D-F","C--.a-gf","g.m-D--d","j--m.g-j","f.d-f..m","g--d-.xg","i.g-m..g","e----.iv"}},
{"沿墙奔跑",142,8,Pulse,Pluck,Dash,0,
 {em,cc,gg,dd,em,cc,am,b7,cc,dd,bm,em,am,cc,b7,em},
 {"e.b-g.ke","c.e-.g-b","a-g.d-b-","a---.kd-","e-g.b-ED","C-.ge-c.","a..g-a-C","b--.k-jw",
  "g--E.D-C","a-d.k-a-","b.D-K--D","E--.bg-e","a-C.E--C","g--e.d-c","j.k-b.ak","e---..wk"}},
{"青铜喉管",151,8,Brass,Chug,Siege,-2,
 {dm,eb,dm,cm,bb,gm,eb,a7,dm,bb,cm,ab,gm,eb,dim,a7},
 {"d--a.a-d","j.d-g--f","d.a.D-fa","g--.j-c.","x.f-m--f","g.d.g-.m","j-g.m-C-","a-----i.",
  "D-D..aFD","m--a.f-d","j.C-.mg-","l---.Cjl","g--m.D-d","j-m-.g-f","e-g.m-ig","a---.e-i"}},
{"哮之王",110,6,Brass,Bow,Procession,0,
 {dm,dm,eb,ds,bb,gm,a7,a7,dm,ff,bb,eb,gm,dm,dim,a7},
 {"d--.va","d--f-e","j--m-g","a----.","f--.mf","d-g.m-","a--g-e","i----v",
  "D--a-D","C--a-f","m.f-d-","j--g-m","D--m-g","a--f-d","e-g.mi","e---.."}},
{"空白处的名字",65,8,Felt,Bow,Lament,-2,
 {dm,am,bb,ff,gm,dm,bb,a7,dm,cc,bb,am,gm,bflat,a7,dm},
 {"..d-a---","e--.c---","d---.fd-","c----...","x--.d-g-","f---e-d-","f--d..x-","v-------",
  ".a-D---E","g-----e-","f--.a-md","e---..c-","d-x.g---","f--d--..","i---e--v","d-------"}},
{"松枝上的天光",83,6,Glass,Felt,Waltz,0,
 {dd,gg,bm,fsm,gg,dd,em,a7,dd,bm,gg,dd,em,gg,a7,dd},
 {"d--a.e","k---g-","b-a.k-","e---i-","d--.gb","a--k-d",".e-g-b","a---..",
  "k-a.D-","b--a-k","g--b-a","D---I-","b-g.e-","d--.gd","e--i-v","d-----"}},
{"红星路三公里",91,7,Keys,Glass,Clock,0,
 {em,em,cc,b7,em,dd,cc,b7,am,em,cc,dd,am,cc,b7,em},
 {"e-.w..k","g--.b-g","e..c.de","j----.w","e-.w..k","a--k.d-","g.e..cd","b--.a-k",
  "a--e.C-","b..g.e-","c--g.bC","a----.k","e-a.C-E","g--e.d-","j..k.w-","e---..."}},
{"猎场倒悬",147,7,Pulse,Reed,Broken,-3,
 {em,gg,cc,dd,em,am,cc,b7,em,dd,cc,am,gg,dd,b7,em},
 {"b-g.e.e","g.d-b-g","C--g.e-","d-a.k--","b-.g.ke","c.a-e.a","g--.ed-","j.k-b..",
  "E-b.gba","D--.a-k","g.e-g.C","a--e.-c","b.D-g.b","a--kd-k","j-b.k-a","e----.."}},
{"逆转的指针",128,6,Pluck,Pulse,Clock,3,
 {dm,bb,eb,a7,dm,bb,gm,a7,bb,cc,dm,gm,eb,bb,a7,dm},
 {"a-.d-f","m-.f-d","j.m-g-","i-e.a-","D.a-f-","d.f-m-","g-d.x-","e---i-",
  "f-m.D-","g-e.C-","a.f-d-","g--m-D","j.m.g-","f--d-m","i-a-e-","d----."}},
{"冷雾渡桥",77,8,Keys,Reed,Lounge,-3,
 {am,dm,gm,cc,ff,bb,gm,e7,am,cc,ff,dm,bb,gm,e7,am},
 {"e--.a-C-","a-.f.d--","m--g.d-f","e---.c-g","a-.g.fa-","d---x--d",".f-d-g-m","l----.eb",
  "C---E-.a","g--e.d-c","f--.a-gf","d-.a.D--","m--.a-fd","g---.d-x","w--l.e-d","c----.v-"}},
{"折光二十五层",128,8,Pluck,Pulse,House,2,
 {cc,gg,am,ff,cc,em,ff,gg,am,gg,ff,cc,dm,em,ff,gg},
 {".e.g.C-g","d--b.ag-","e.a-.C-E","f--e.c-a",".g.C.E-D","b-g.e--b","a.f-.C-a","g---d-b.",
  "a-CE.a-C","D--.bg-d","c-f.a-CE","g--.e-c-","f.a.D-.f","g.e-b-E-","a--g-fe-","d----.ub"}},
{"肺里的沙",101,8,Keys,Chug,Half,-4,
 {cm,ab,gm,cm,ab,eb,dm,g7,cm,eb,ab,gm,dm,ab,g7,cm},
 {"c..g-jd-","c---.u-c","d-.m.g-d","j---..c.","l..g.j-c","x--j.g-m","a-d.f-e-","d-----w.",
  "C--g.m-g","j-.g-m-D","C---l-.g","d--.g-x.","a-.f.d-e","j---c--l","g.d.w-.d","c-------"}},
{"离垢净土",156,8,Reed,Brass,Dash,-1,
 {em,dd,cc,am,em,gg,am,b7,cc,dd,em,bm,am,cc,b7,em},
 {"e-g.b--a","k-d.ka-D","C--.eg-b","a-g.ce-a","b-e..E-b","g-D.b-gd","a.C-e--a","k---j--.",
  "E-.g.C-b","a-k.D--a","g-b.E-KG","K---D-b-","a.e.C--E","g--C.e-c","j-k.b-ak","e---.w-e"}},
{"十四天",71,6,Felt,Keys,Lament,5,
 {am,ff,dm,am,bb,ff,gm,e7,am,cc,dm,gm,ff,bb,e7,am},
 {"v-.e-c","a----.","f--d-e","c---v-","x--.df","c----.","d-.g-m","l---e-",
  "a--.CE","g--e-c","d--f-a","m--.gd","a--g-f","d---.x","w--e-l","v-----"}},
{"十八秒之暗",136,8,Pulse,Chug,Drive,-2,
 {am,am,ff,gg,am,cc,dm,e7,ff,gg,am,em,dm,ff,e7,am},
 {"v.v-e-.a","c--a.ge-","f.c.a-gf","d-.b.g-d","v-e.a.C-","g--.e-gC","a-f.d-f-","e----.vl",
  "a-f.C-a-","b-g.D-bg","E-a.C--E","b-g.e-ge","a.D-f-a-","C--a.g-f","e-b.l-.e","a---..ev"}},
{"黑松来客",90,6,Bow,Pluck,Steps,-1,
 {dm,dim,dm,eb,gm,dm,bb,a7,dm,bb,eb,gm,dm,dim,a7,dm},
 {"d--.fa","i-g.e-","d--.f-","j----.","g-d.x-","a--f-d","m-f..d","e---i-",
  "a--.DF","m--f-D","j--g-m","g----d","f-a.D-","i--m-g","e--i-e","d---.."}},
{"镜中握刀人",154,7,Chug,Pulse,Broken,2,
 {dm,eb,bb,a7,dm,cc,gm,a7,dm,bflat,eb,gm,bb,dim,a7,dm},
 {"d.a-.fd","j--.g-m","f.m-D-a","e-i.v--","a.d-.af","g--.e-C","m.g-d-g","a--e.i-",
  "D.a.F-D","m--.f-d","j.m.g-j","d-g.m-D","f-.d.ma","g-e.i-g","a.e-vi-","d--.d.."}},
{"冰面下的风",80,8,Reed,Glass,Air,0,
 {bm,gg,dd,a7,em,bm,gg,a7,dd,gg,bm,fsm,em,gg,a7,dd},
 {"w---.k-a","g---d--e","k--a..D-","e----...","g-b..e-g","k-----d-","w--.d-g-","a-------",
  "D--.a-kd","g---b--a","k--D.b-k","i---e---","e--g.b-E","D----.wg","a-e.i---","d-----.."}},
{"因陀罗之域",162,8,Brass,Pulse,Siege,2,
 {em,cc,dd,b7,em,cc,am,b7,em,gg,cc,dd,am,cc,b7,em},
 {"e.e-b-.g","C-C..g-e","a.d.k-aD","b--k.j-w","e-g.b-ED","C-e.g-.C","a-a..C-E","b----.jk",
  "E-.b.g-b","D-g.b-DG","E-C.g-e-","a.k.D-a-","c.a.C--E","g--e.d-c","j-b.k-aj","e--.e..."}},
{"源茧里的白光",62,6,Glass,Bow,Air,-1,
 {dm,bb,gm,ds,eb,bb,gm,a7,dm,am,bb,ff,gm,dm,a7,ds},
 {".d--a-","f---.d","g--.x-","v-----","j--g-.","f--d-f","d---.x","e-----",
  "a---.D","C--a-e","f--m-a","c----.","d-g--m","a--f-d","i---.e","d-----"}},
{"等雨的人",88,8,Felt,Bow,Ballad,0,
 {dd,gg,bm,a7,em,dd,gg,a7,bm,gg,dd,fsm,gg,em,a7,dd},
 {"d--a.ek-","g--.d-gb","D---b-ak","a-e.i---","e--b.age","k-a.D---","b--ag-kd","e---.i-e",
  "k--a.D-E","g--.b-a-","D--a.k-e","i-e.a---","b--D.b-g","e--.gb-a","e---i-ev","d-------"}},
{"空位留给你",103,8,Pluck,Keys,Lounge,0,
 {ff,ed,dm,cc,gm,am,bb,cc,dm,am,bb,fc,gm,am,bb,cc},
 {"c-.f.a-g","e--g.c-e","d-f.a--D","g---..e-",".d-g.m-g","e-.a.C-.","f.d-m--a","g---c--.",
  "a-f.D-EF","C---.g-e","d.f-m--D","C-a.f--c","g-d.m-ga","e--a.C-e","f-.dm-a-","g---.e-c"}},
{"白焰合阵",144,8,Brass,Reed,March,-2,
 {dm,eb,bb,a7,dm,gm,eb,a7,dm,ff,bb,cc,gm,dm,dim,a7},
 {"d--.v-ad","j--g.m-g","f.d-m.a-","e--i.ev-","d.a-f.d-","g--m.D-g","j-g.m-.j","a---.i-e",
  "D--a.D-F","C--a.g-f","m-D.f-m-","g-e.C-g-","D-m.g-d-","a--f.d-a","i-e.g-mg","a----.ev"}},
{"晨光入袋",114,6,Glass,Keys,Waltz,0,
 {dd,gg,a7,dd,bm,gg,em,a7,dd,gg,dd,bm,em,gg,a7,dd},
 {"dk-a.D","b--g-a","e-i.a-","D-----","k--b-a","g-.d-g","b-g.e-","a---..",
  "a--D-K","g--b-D","a--k-d","b-----","g-e.b-","D--b-g","e-a-i-","d-----"}},
{"熄灯以后",63,6,Felt,Bow,Lament,0,
 {dm,bb,gm,a7,dm,cc,bb,a7,gm,dm,bb,ff,gm,dim,a7,dm},
 {"a--f-e","d----.","x---.d","i-----","d--.fa","g---e-","f--.d-","v-----",
  ".d--mg","a---f-","d--x-f","c---..","d--g-x","i--e-g","e----v","d-----"}}
};
static_assert(sizeof(songs)/sizeof(Song)==Count);
constexpr bool valid(){
    for(auto& s:songs)for(auto bar:s.phrase){
        int n=0;
        for(;bar[n];++n)if(bar[n]!='-'&&bar[n]!='.'&&!note(bar[n]))return false;
        if(n!=s.eighths)return false;
    }
    return true;
}
static_assert(valid(),"Check melodic bar lengths and pitch names");
}
