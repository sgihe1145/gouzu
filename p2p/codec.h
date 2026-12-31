#pragma once
#include "link.h"
#include <cmath>
#include <algorithm>
namespace coop {
// No ABI-dependent structs, pointers or strings on the wire. Coordinates use
// quarter pixels, timers use milliseconds. Every image is independently usable.
struct Writer{
    Bytes b;
    void byte(unsigned n){b.push_back(n&255);}
    void half(unsigned n){byte(n>>8);byte(n);}
    void word(unsigned n){half(n>>16);half(n);}
    void pos(float x){half(unsigned(std::clamp(int(std::round(x*4))+32768,0,65535)));}
    void timer(float t){half(unsigned(std::clamp(int(std::round(t*1000)),0,65535)));}
};
struct Reader{
    const Bytes& b;
    size_t i=0;
    unsigned byte(unsigned max=255){
        if(i==b.size()||b[i]>max)throw std::invalid_argument("invalid packet");
        return b[i++];
    }
    unsigned half(){unsigned n=byte();return (n<<8)|byte();}
    unsigned word(){unsigned n=half();return (n<<16)|half();}
    float pos(){return (int(half())-32768)*.25f;}
    float timer(){return half()*.001f;}
};
}
