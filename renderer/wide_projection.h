#pragma once
#include "aspect_layout.h"
#include <cstring>
#include "guest_camera.h"

// The replay uses row vectors. Preserve each original pixel by converting
// clip X from the centered HUD viewport into full-backbuffer clip space.
// Scale the entire X column, including lens shift. Leave Z and W unchanged.
template<class Matrix>
inline bool xml1_expand_camera(long width,long height,long aw,long ah,
                               Matrix& projection,bool programmed,
                               unsigned char *vertices,unsigned count,unsigned stride,unsigned mode=1) {
    if(!xml1_wide_output(width,height,aw,ah))return false;
    const auto ui=xml1_fit_content(width,height,aw,ah);
    float scale=float(ui.width)/width;
    // A guest projection carrying the expanded aspect already includes
    // horizontal expansion. Remove only the optional extra guard band.
    if(mode>=2 && projection.m[3][3]==0 && projection.m[2][3]!=0 && projection.m[0][0]!=0) {
        float ratio=std::fabs(projection.m[1][1]/projection.m[0][0]);
        if(std::fabs(ratio-xml1_camera_ratio(width,height,mode))<.001f)
            scale=ratio*height/width;
    }
    const float offset=float(2*ui.x+ui.width-width)/width;
    if(programmed) {
        // NV2A programs bypass D3DTS_PROJECTION. The packet already contains
        // homogeneous positions. Unit-W screen quads stay clipped to the UI.
        bool unit=true;
        for(unsigned i=0;i<count && unit;++i) {
            float w;
            std::memcpy(&w,vertices+i*stride+12,4);
            unit=w==1.0f;
        }
        if(unit)return false;
        for(unsigned i=0;i<count;++i) {
            auto v=vertices+i*stride;
            float x,w;
            std::memcpy(&x,v,4);
            std::memcpy(&w,v+12,4);
            x=x*scale+w*offset;
            std::memcpy(v,&x,4);
        }
    } else {
        if(projection.m[2][3]==0 || projection.m[3][3]!=0)return false;
        for(unsigned row=0;row<4;++row)
            projection.m[row][0]=projection.m[row][0]*scale+projection.m[row][3]*offset;
    }
    return true;
}
