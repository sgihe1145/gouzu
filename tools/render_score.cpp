// Uses exactly the game's synthesizer and output curve. Write stereo S16LE.
#include "music_player.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace score;
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"Usage: render-score existing-output-directory\n");return 2;}
    for(int i=0;i<Count;i++){
        auto id=static_cast<Cue>(i);
        Player engine;
        auto& s=songs[i];
        int heat=(s.feel==Siege||s.feel==March||s.feel==Procession)?2:
                 (s.feel==Dash||s.feel==Broken||s.feel==Drive||s.feel==Forge||s.feel==House||s.feel==Half)?1:0;
        engine.select({id,heat});
        int frames=int(std::round(Player::seconds(id)*rate));
        double peak=0,energy=0,delta=0;float prev=0;
        char file[30];std::snprintf(file,sizeof file,"/%02d.pcm",i+1);
        FILE* f=std::fopen((std::string(argv[1])+file).c_str(),"wb");
        if(!f)return 2;
        int16_t block[2048];
        for(int base=0;base<frames+3*rate;base+=1024){
            int size=std::min(1024,frames+3*rate-base);
            for(int k=0;k<size;k++){
                auto v=engine.sample(heat);
                float l=limit(v.l),r=limit(v.r);
                if(!std::isfinite(l)||!std::isfinite(r))return 3;
                peak=std::max(peak,double(std::max(std::abs(l),std::abs(r))));
                energy+=l*l+r*r;delta=std::max(delta,double(std::abs(l-prev)));prev=l;
                block[2*k]=int16_t(std::clamp(l,-1.f,1.f)*32767);
                block[2*k+1]=int16_t(std::clamp(r,-1.f,1.f)*32767);
            }
            if(std::fwrite(block,4,size,f)!=size_t(size))return 2;
        }
        if(std::fclose(f))return 2;
        std::printf("%02d\t%s\t%d\t%d\t%.3f\t%.5f\t%.5f\t%.5f\t%d\t%d\n",i+1,s.title,s.bpm,s.eighths,
            Player::seconds(id),peak,std::sqrt(energy/(2*(frames+3*rate))),delta,engine.peakParts,engine.overflow);
        std::fflush(stdout);
        if(peak>=.99||energy<100||engine.overflow)return 4;
    }
}
