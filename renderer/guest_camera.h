#pragma once
#include <cmath>
#include "aspect_layout.h"
// The guest perspective matrix is built before scene visibility tests.
// Keep the vertical field of view; Extra adds invisible side guard space.
inline float xml1_camera_ratio(unsigned w,unsigned h,unsigned mode) {
    return (float(w)/float(h))*(mode==3?1.125f:1.f);
}
inline bool xml1_camera_adjust(float *p,unsigned w,unsigned h,unsigned mode) {
    if(mode<2 || !xml1_wide_output(w,h,1280,720) || p[11]!=-1 || p[15]!=0 ||
       p[0]==0 || !(std::fabs(std::fabs(p[5]/p[0])-16.f/9)<.002f))return false;
    p[0]=std::copysign(std::fabs(p[5])/xml1_camera_ratio(w,h,mode),p[0]);
    return true;
}
