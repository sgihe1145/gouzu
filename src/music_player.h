#pragma once
#include "music_score.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace score {
constexpr int rate=44100;
constexpr float tau=6.28318530718f;
struct Stereo { float l=0,r=0; };
struct Mix { Cue cue; int heat=0; bool duck=false; };
inline float limit(float x){return x/(1+.65f*std::abs(x));}

// Curated harmonic spectra. Odd partials for the reed, softer even partials
// for felt keys, two slightly detuned voices for the bowed and brass parts.
struct Patch { float attack,decay,release,detune,vibrato,send; };
inline constexpr Patch patch[]={
    {.006f,1.48f,.44f,1.001f,0,.43f}, {.042f,.21f,.19f,1.002f,.003f,.36f},
    {.003f,1.92f,.66f,2.013f,0,.66f}, {.002f,5.10f,.19f,1.003f,0,.28f},
    {.130f,.125f,.40f,1.004f,.0027f,.46f},{.008f,.74f,.10f,.997f,.002f,.23f},
    {.023f,.43f,.16f,.996f,.0018f,.31f},{.008f,1.17f,.39f,.999f,.34e-3f,.45f},
    {.005f,.63f,.052f,1,0,0},{.003f,3.5f,.078f,.997f,0,.08f},
    {.001f,13,.04f,1,0,.015f},{.001f,17,.03f,1,0,.14f},
    {.0005f,54,.02f,1,0,.09f},{.002f,9,.08f,1,0,.28f},
    {.001f,10,.16f,1.49f,0,.5f},{.06f,3.9f,.2f,1,0,.48f}
};
struct Bank{
    static constexpr int N=2048;
    float waves[Kick+1][N+1]{};
    float pitch[128]{};
    Bank(){
        constexpr float coeff[Kick][10]={
            {1,.33f,.17f,.06f,.035f,.02f,.015f},
            {1,.12f,.48f,.1f,.12f,0,.06f},
            {1,.12f,.025f,0,.05f},
            {1,.53f,.25f,-.11f,-.07f,.09f,.08f,.03f},
            {1,.46f,.31f,.17f,.13f,.09f,.05f,.04f,.016f},
            {.84f,.44f,-.24f,-.23f,.16f,.08f,-.09f,0,.06f},
            {.94f,.64f,.39f,.25f,.12f,.12f,.07f,.03f},
            {1,.18f,.085f,.02f,.018f},
            {1,.43f,.19f,.03f,.045f},
            {.84f,.43f,.42f,.1f,.24f,.11f,.15f,.09f,.08f,.06f}
        };
        for(int n=0;n<128;n++)pitch[n]=440*std::exp2((n-69)/12.f)/rate;
        for(int i=0;i<N;i++){
            float a=tau*i/N;
            waves[Kick][i]=std::sin(a);
            for(int tone=0;tone<Kick;tone++){
                float v=0;
                for(int h=0;h<10;h++)v+=coeff[tone][h]*std::sin((h+1)*a);
                waves[tone][i]=tone==Chug?std::tanh(1.65f*v):v;
            }
        }
    }
    float at(Tone t,float p)const{
        float u=p*N;int i=int(u);
        return waves[t][i]+(u-i)*(waves[t][i+1]-waves[t][i]);
    }
};
inline const Bank& bank(){static const Bank b;return b;}
inline float wrap(float p){return p-std::floor(p);}

struct Part{
    Tone sound;
    int age,gate,tail;
    float p,q,inc,attack,drop,env,bright,dull,left,right;
    void init(Tone t,int key,float duration,float power,float pan){
        const auto& a=patch[t];
        sound=t;age=0;gate=int(rate*duration);tail=int(rate*a.release);
        p=q=0;inc=bank().pitch[std::clamp(key,0,127)];
        attack=1/(rate*a.attack);drop=std::exp(-a.decay/rate);env=1;
        bright=1;dull=std::exp(-(t==Kick?53.f:t==Tom?34.f:t==Snare?27.f:t==Keys?6.f:10.f)/rate);
        left=power*std::sqrt(1-pan);right=power*std::sqrt(1+pan);
    }
    bool render(const Bank& b,float vibrato,float noise,float hiss,Stereo& mix,Stereo& room){
        const auto& a=patch[sound];
        float shape=std::min(1.f,age*attack);
        if(age>gate)shape*=1.f-float(age-gate)/tail;
        float v=0;
        float f=inc*(1+a.vibrato*vibrato*std::min(1.f,age*.00012f));
        if(sound<Kick){
            v=b.at(sound,p);
            switch(sound){
                case Glass:v+=.32f*b.at(Kick,q)+bright*.43f*b.at(Kick,wrap(p*4.0f));break;
                case Felt:v+=.16f*b.at(Felt,q)+bright*.31f*b.at(Kick,wrap(q*3));break;
                case Keys:v=b.at(Keys,wrap(p+.073f*bright*b.at(Kick,wrap(q*2))));break;
                case Bow:case Brass:case Pulse:v=.6f*v+.4f*b.at(sound,q);break;
                case Pluck:v=v*(.7f+bright*.3f)+hiss*.044f*bright;break;
                case Chug:v=.74f*v+.26f*b.at(Chug,q);break;
                default:break;
            }
        }else{
            switch(sound){
                case Kick:f+=.0038f*bright;v=b.at(Kick,p)+.25f*b.at(Kick,wrap(p*2))+.10f*bright*noise;break;
                case Tom:f+=.0015f*bright;v=b.at(Kick,p)+.35f*b.at(Kick,q)+.14f*bright*noise;break;
                case Snare:f+=.002f*bright;v=.65f*noise+.18f*hiss+.73f*bright*b.at(Kick,p);break;
                case Hat:v=hiss*.74f+noise*.12f;break;
                case Wash:v=hiss*.54f+noise*.25f;break;
                case Iron:v=.58f*b.at(Kick,p)+.38f*b.at(Kick,q)+.32f*hiss*bright;break;
                default:break;
            }
        }
        p=wrap(p+f);q=wrap(q+f*a.detune);
        float s=v*shape*env;
        mix.l+=s*left;mix.r+=s*right;
        room.l+=s*left*a.send;room.r+=s*right*a.send;
        env*=drop;bright*=dull;
        return ++age<gate+tail&&env>.00015f;
    }
};

// Four short, damped reflection paths and a dotted-eighth stereo echo.
// Keep delay storage off the mobile audio thread's stack.
struct Space{
    static constexpr int size=32768;
    std::vector<Stereo> echo=std::vector<Stereo>(size);
    std::vector<float> taps=std::vector<float>(4*4096);
    int head=0,prior=0,active=0;
    float low[4]{},blend=1;
    Stereo process(Stereo input,int delay){
        int h=head++&(size-1);head&=size-1;
        if(active!=delay){
            prior=active;active=delay;
            blend=prior?0.f:1.f;
        }
        auto e=echo[(h+size-delay)&(size-1)];
        if(blend<1){
            auto old=echo[(h+size-prior)&(size-1)];
            e.l=old.l+(e.l-old.l)*blend;e.r=old.r+(e.r-old.r)*blend;
            blend+=1.f/4096;
        }
        echo[h]={input.l+.27f*e.r,input.r+.27f*e.l};
        const int lengths[]={1429,1873,2137,2657};
        float sum=0;
        for(int i=0;i<4;i++){
            float v=taps[i*4096+((h+4096-lengths[i])&4095)];
            low[i]+=.32f*(v-low[i]);sum+=low[i];
        }
        for(int i=0;i<4;i++)
            taps[i*4096+(h&4095)]=(i&1?input.l:input.r)+.73f*(sum*.5f-low[i]);
        return {.29f*e.r+.20f*(low[0]+low[2]-low[1]),.29f*e.l+.20f*(low[1]+low[3]-low[2])};
    }
};

class Player{
    const Bank& samples=bank();
    Part parts[48]{};
    int used=0;
    Space space;
    int current=-1,tick=0,delay=0;
    int resume[Count]{};
    double remain=0,step=0;
    float gain=0,target=1,lfo=0,previous=0,lowL=0,lowR=0;
    uint32_t seed=0x291ae73;
    void play(Tone tone,int key,float beats,float amp,float pan=0){
        if(used==48){++overflow;return;}
        parts[used++].init(tone,key,float(beats*step/rate),amp,pan);
        peakParts=std::max(peakParts,used);
    }
    // 16th-note accent grids. Character values are also the stick velocity.
    void drums(Feel feel,int pos,int len,int bar,int heat,float level){
        struct Kit {const char* kicks;const char* snares;int swing;};
        static constexpr Kit kit[]={
            {"9.......6.......","............4...",0}, {"8......4..7.....","....6.......7...",1},
            {"7.....5.....6...","..........3.....",0}, {"9..6..8...9..5..","....8.......9...",0},
            {"9..5...89.6.....","....8......59...",0}, {"9.7..69.8..79.6.","....9.......9..5",0},
            {"9....6.8.5......","...7.....8......",0}, {"................","................",0},
            {"7.....6.........",".........4......",0}, {"8.....6...5.....","....4.....5.....",0},
            {"9...6.9..79..5..","....8...5...9...",0}, {"................","................",0},
            {"9...8...9...8...","....8.......8...",0}, {"9..5...6..8...4.","........9......5",1},
            {"9..6..8.9.6.8...","....9..4....9..6",0}, {"9...6.7.9..7....","....8.......9..4",0}
        };
        auto& k=kit[feel];
        bool metal=feel==Forge||feel==Broken||feel==March;
        float kick=k.kicks[pos]-'0',snare=k.snares[pos]-'0';
        if(kick>0)play(Kick,32,3,.0175f*kick*level);
        if(snare>0)play(Snare,53,2,.014f*snare*level);
        if(pos%2==0||((heat>=2||k.swing)&&pos%4==3)){
            float hat=(pos%4==2?.043f:pos%2?.016f:.025f)*level;
            play(Hat,80,.6f,hat,(pos/2)%2?.33f:-.26f);
        }
        if(metal&&(pos==3||pos==len-3))play(Iron,bar%2?80:73,1.1f,.033f*level,pos==3?.6f:-.58f);
        if((bar%4==3||heat==3)&&pos>=len-4&&pos%2==0)
            play(Tom,46-(pos-len+4)*3,3,.084f*level,pos==len-4?-.42f:.4f);
        if(pos==0&&bar%8==0)play(Wash,69,6,.058f*level,.28f);
    }
    void arrange(const Song& s,int heat){
        int len=s.eighths*2,bar=tick/len,n=bar%16,pos=tick%len;
        auto chord=voicings[s.chord[n]];
        int root=chord.bass+s.transpose;
        auto pitch=[&](int i){return chord.notes[i]+s.transpose;};
        bool second=bar>=16,chorus=n>=8,fill=n%4==3;
        bool thin=bar==16||bar==17||bar==31;
        bool urgent=s.feel==Dash||s.feel==Siege||s.feel==March||s.feel==Drive||
                    s.feel==Broken||s.feel==Procession||s.feel==House||s.feel==Forge||s.feel==Half;
        bool intimate=s.feel==Lament||s.feel==Air;
        bool swing=s.feel==Lounge;
        bool pulse=s.feel==Clock||s.feel==Steps;
        float intensity=urgent?.82f:heat?.52f:swing?.50f:pulse?.29f:.38f;
        if(heat>=2)intensity+=.15f;
        if(!intimate&&(!thin||heat>=2)&&(urgent||pulse||swing||chorus||heat))
            drums(s.feel,pos,len,bar,heat,intensity);
        // Sustain common tones across the downbeat, open up the top of the
        // chord only on the response. Leave room for the story's dialogue.
        if(pos==0){
            bool broad=chorus||s.feel==Air||s.feel==Procession;
            for(int j=0;j<(broad?4:3);j++)
                play(Bow,pitch(j),len-.18f,(urgent?.020f:.023f)*(thin?.6f:1.f),j%2?.53f:-.54f);
            if(!urgent||thin)play(Sub,root,len*.82f,intimate?.056f:.072f);
            if((chorus||second)&&n%2==0)play(Glass,pitch(3)+12,4,.026f,.48f);
        }
        if(urgent&&!thin){
            bool off=s.feel==House;
            bool chopped=s.feel==Broken||s.feel==Forge||s.feel==Siege;
            bool hit=off?pos%4==2:pos==0||pos==6||pos==len-4||pos==len-1||
                      (chopped&&(pos==3||pos==len-7));
            if(hit){
                int b=root+(pos==len-1?7:pos==6&&bar%2?12:0);
                play(Sub,b,off?1.95f:pos==0?2.8f:1.5f,.105f);
                if(chopped||heat>=2)play(Chug,b+12,1.36f,.047f,-.35f);
            }
            if(heat>=3&&pos%4==2)play(Brass,pitch(1),1.4f,.037f,.44f);
            if((s.feel==March||s.feel==Procession)&&pos==len-2)
                play(Tom,39,2,.10f,-.3f);
        }
        if(pos%2==0){
            int j=pos/2;
            static constexpr int patterns[][8]={
                {0,1,3,2,1,2,3,1},{1,2,0,3,2,3,1,2},{0,2,1,3,1,2,0,1},
                {2,1,3,0,2,3,1,0},{0,1,2,3,2,1,3,1},{1,3,0,2,3,1,2,3}
            };
            auto voice=patterns[(current+bar/4+int(second))%6][j];
            if(swing){
                if(j==0||j==3||j==6)for(int k=0;k<3;k++)
                    play(Keys,pitch(k),j==0?4:2,.034f,-.28f+.22f*k);
                if(j==5)play(Sub,root+7,2.5f,.061f);
            }else if(!thin&&(!intimate||j%3==0)&&(j%2==0||urgent||pulse||chorus||second)){
                auto tone=urgent?Pluck:pulse?Keys:s.feel==Air?Glass:Felt;
                int oct=(second&&chorus&&j%2==1)?12:0;
                play(tone,pitch(voice)+oct,urgent?1.55f:3.1f,urgent?.049f:.043f,j%2?.50f:-.45f);
            }
            if(pulse&&j%2==0)play(Iron,j%4?91:84,.7f,.016f,j%4?.5f:-.5f);
            const char* line=s.phrase[n];
            int key=note(line[j]);
            if(key){
                key+=s.transpose;
                int hold=1;
                while(j+hold<s.eighths&&line[j+hold]=='-')hold++;
                float duration=hold*2-(urgent?.42f:.13f);
                auto tone=chorus!=second?s.answer:s.first;
                float volume=(urgent?.108f:.100f)*(j%2?.92f:1.f)*(thin?.84f:1.f);
                if(tone==Glass)volume*=.83f;
                if(tone==Bow&&hold==1)tone=Reed;
                play(tone,key,duration,volume,.035f);
                if(chorus&&second&&hold>=2)play(s.answer,key-12,duration,.042f,-.26f);
                if(heat>=2&&j%2==0)play(Pluck,key+12,1.5f,.031f,.32f);
            }
            // Short answers in the gaps of the reprise.
            if(second&&j>=s.eighths-3&&(!key||fill)&&!thin&&j%2)
                play(pulse?Glass:Pluck,pitch(voice)+12,1.8f,.043f,.39f);
        }
    }
public:
    int overflow=0,peakParts=0;
    static double seconds(Cue c){return 32*songs[c].eighths*30./songs[c].bpm;}
    void select(Mix mix){
        target=mix.duck?.36f:1.f;
        if(current==mix.cue)return;
        // A new section releases existing voices, never truncating the delay
        // line. Return at the next bar after a brief cutaway.
        if(current>=0)resume[current]=(tick+2*songs[current].eighths-1)/(2*songs[current].eighths)%32;
        for(int i=0;i<used;i++)if(parts[i].gate>parts[i].age){
            parts[i].gate=parts[i].age;
            parts[i].tail=std::min(parts[i].tail,rate/4);
        }
        current=mix.cue;
        auto& s=songs[current];
        step=rate*15./s.bpm;remain=0;
        delay=std::min(Space::size-1,int(3*step));
        tick=(current==Clear||current==Defeat?0:resume[current])*s.eighths*2;
    }
    Stereo sample(int heat){
        auto& s=songs[current];
        if(remain<=0){
            arrange(s,heat);
            float swing=s.feel==Lounge?.12f:0;
            remain+=step*(tick%4<2?1+swing:1-swing);
            tick=(tick+1)%(64*s.eighths);
        }
        --remain;
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        float noise=float(int32_t(seed))/2147483648.f;
        float v=samples.at(Kick,lfo);lfo=wrap(lfo+5.12f/rate);
        Stereo dry,room;
        for(int i=0;i<used;){
            if(parts[i].render(samples,v,noise,noise-previous,dry,room))++i;
            else parts[i]=parts[--used];
        }
        previous=noise;
        auto wet=space.process(room,delay);
        gain+=(target-gain)*.00050f;
        lowL+=.62f*(dry.l+wet.l-lowL);lowR+=.62f*(dry.r+wet.r-lowR);
        return {lowL*gain,lowR*gain};
    }
};
}
