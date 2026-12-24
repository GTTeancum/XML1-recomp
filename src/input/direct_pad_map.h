#pragma once
#include "pc_gamepad.h"
#include <algorithm>
#include <cstdlib>
struct DirectSample {
    int x=32768,y=32768,z=32768,rx=32768,ry=32768,rz=32768;
    unsigned pov=0xffff,buttons=0;
    bool rotationPair=false;
};
inline Xml1PcGamepad xml1_direct_map(const DirectSample &s,bool sony) {
    Xml1PcGamepad p{};
    auto axis=[](int v) {
        int centered=std::clamp(v-32768,-32767,32767);
        return std::abs(centered)<2400?0:centered;
    };
    auto button=[&](int i){return (s.buttons>>i)&1u;};
    p.lx=int16_t(axis(s.x));p.ly=int16_t(-axis(s.y));
    bool rightZ=sony || !s.rotationPair;
    p.rx=int16_t(axis(rightZ?s.z:s.rx));p.ry=int16_t(-axis(rightZ?s.rz:s.ry));
    const int face[]={sony?1:0,sony?2:1,sony?0:2,3,5,4};
    for(int i=0;i<6;++i)p.analog[i]=button(face[i])?255:0;
    p.analog[6]=sony && s.rotationPair?uint8_t(s.rx>>8):(button(6)?255:0);
    p.analog[7]=sony && s.rotationPair?uint8_t(s.ry>>8):(button(7)?255:0);
    if(s.pov<36000) {
        const unsigned hat[]={1,9,8,10,2,6,4,5};
        p.buttons=uint16_t(hat[((s.pov+2250)/4500)%8]);
    }
    p.buttons|=uint16_t(button(9)*16+button(8)*32+button(10)*64+button(11)*128);
    return p;
}
