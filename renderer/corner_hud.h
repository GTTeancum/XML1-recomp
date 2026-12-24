#pragma once
#include <cstring>
#include <cmath>
#include <vector>
#include <cstdint>

// Bounds in the original 16:9 picture. Move whole draws so that a texture,
// its shadow and its lettering retain their size. Mixed batches are handled separately below.
enum class HudGroup { none, panel, items, powers };
struct HudPlacement { int side=0; HudGroup group=HudGroup::none; };

// Test overlap with the visible map, allowing for transparent borders and
// rotated tiles. Keep the outer guard away from center labels and panels.
inline bool xml1_map_bounds(float left,float top,float right,float bottom) {
    return left>=.73f && right<=1.01f && top>=.275f && bottom<=.725f &&
           right>=.785f && left<=.95f && bottom>=.365f && top<=.635f;
}

// A clipped viewport already has its own origin. Apply the same delta as
// full-frame map geometry without resizing it or re-anchoring its left edge.
inline unsigned xml1_map_view_x(unsigned x,unsigned width,unsigned screen,
                               unsigned centered,unsigned content,int mode) {
    if(!mode || screen<=content || centered>screen-content)return x;
    unsigned shift=screen-content-centered;
    if(mode==2)shift+=unsigned(.04f*content+.5f);
    return uint64_t(x)+width+shift<=screen?x+shift:x;
}

template<class Matrix>
inline HudPlacement xml1_hud_draw(const Matrix *m, bool program,
                                  const unsigned char *data,unsigned count,unsigned stride,bool mixed=false) {
    if(!count || count>4096)return {};
    if(!program && (m[2].m[2][3]!=0 || m[2].m[3][3]!=1))return {};
    float left=1,right=0,top=1,bottom=0;
    for(unsigned i=0;i<count;++i) {
        float p[4]={0,0,0,1};
        std::memcpy(p,data+i*stride,program?16:12);
        if(!program) {
            for(unsigned k=0;k<3;++k) {
                float q[4]={};
                for(int r=0;r<4;++r)for(int c=0;c<4;++c)q[c]+=p[r]*m[k].m[r][c];
                std::memcpy(p,q,sizeof(p));
            }
        }
        if(!(p[3]>0))return {};
        const float x=.5f+.5f*p[0]/p[3],y=.5f-.5f*p[1]/p[3];
        if(!(x>=-.01f && x<=1.01f && y>=.035f && y<=1.01f))return {};
        if(x<left)left=x;
        if(x>right)right=x;
        if(y<top)top=y;
        if(y>bottom)bottom=y;
    }
    int side=right<=.36f?-1:left>=.64f?1:0;
    if(!side)return {};
    const float inner=side<0?right:1-left;
    // Right minimap covers roughly [0.803,0.923] x [0.382,0.596].
    // Classify before the wheel and counter bands, even for individual
    // triangles. Share the counters' horizontal-only edge translation.
    if(side==1 && xml1_map_bounds(left,top,right,bottom))
        return {side,HudGroup::items};
    // The gold total and signed pickup amount sit above the potions.
    // In a font batch each glyph (including the plus sign) is independent.
    const float outside=side<0?left:1-right;
    if(outside>=.04f && inner<=.31f && top>=.405f && bottom<=.48f)
        return {side,HudGroup::items};
    if(mixed) {
        // The minimap, counter column, level box and power wheel can be extracted
        // from a shared batch. Leave other text and scenery in the center.
        const float outer=side<0?left:1-right;
        if(outer>=.245f && inner<=.345f && top>=.795f && bottom<=.94f)
            return {side,HudGroup::panel};
        if(outer>=.04f && inner<=.18f && top>=.41f && bottom<=.605f)
            return {side,HudGroup::items};
        if(outer>=.035f && inner<=.235f && top>=.05f && bottom<=.395f)
            return {side,HudGroup::powers};
        return {};
    }
    if(top>=.635f && bottom<=.975f && right-left<=.345f)
        return {side,HudGroup::panel};
    if(inner<=.235f && top>=.05f && bottom<=.395f)return {side,HudGroup::powers};
    if(inner<=.18f && top>=.41f && bottom<=.63f)return {side,HudGroup::items};
    return {};
}

// Position the unscaled viewport at the chosen edge. Tight mode also trims
// some of the original Xbox safe-area inset via a constant clip translation.
template<class Matrix>
inline void xml1_place_hud(HudPlacement place,int mode,unsigned screen,unsigned &x,
                            unsigned width,Matrix& projection,bool program,
                            unsigned char *data,unsigned count,unsigned stride) {
    if(!mode || !place.side || width>=screen)return;
    x=place.side<0?0:screen-width;
    if(mode!=2)return;
    bool panel=place.group==HudGroup::panel;
    const float dx=place.side*(panel?.15f:.08f),dy=panel?-.11f:(place.group==HudGroup::powers?.09f:0.f);
    if(program) {
        for(unsigned i=0;i<count;++i) {
            float p[4];
            std::memcpy(p,data+i*stride,16);
            p[0]+=dx*p[3];p[1]+=dy*p[3];
            std::memcpy(data+i*stride,p,8);
        }
    } else {
        for(int r=0;r<4;++r) {
            projection.m[r][0]+=dx*projection.m[r][3];
            projection.m[r][1]+=dy*projection.m[r][3];
        }
    }
}

// Font geometry can combine counters, level digits and unrelated text in a
// single submission. Expand only matched batches into ordered triangle runs.
// Copy vertices before moving them so shared indices never get shifted twice.
struct HudRun {HudPlacement place; unsigned first,count;};
struct HudBatch {
    std::vector<unsigned char> bytes;
    std::vector<HudRun> runs;
    template<class Matrix>
    bool split(const Matrix *m,bool program,const unsigned char *vb,unsigned stride,
               unsigned topology,unsigned n,const uint16_t *indices) {
        runs.clear();
        if(n<6 || n>32768 || (!program && (m[2].m[2][3]!=0 || m[2].m[3][3]!=1)))return false;
        const unsigned triangles=topology==5?n/3:n-2;
        bytes.resize(size_t(triangles)*3*stride);
        bool moved=false;
        for(unsigned t=0;t<triangles;++t) {
            unsigned a=t,b=t+1,c=t+2;
            if(topology==5){a=3*t;b=a+1;c=a+2;}
            else if(topology==6 && (t&1)){a=t+1;b=t;}
            else if(topology==7)a=0;
            auto tri=bytes.data()+size_t(t)*3*stride;
            for(unsigned j:{a,b,c}) {
                unsigned index=indices?indices[j]:j;
                std::memcpy(tri,vb+size_t(index)*stride,stride);
                tri+=stride;
            }
            auto place=xml1_hud_draw(m,program,tri-3*stride,3,stride,true);
            if(place.side)moved=true;
            if(runs.empty() || runs.back().place.group!=place.group || runs.back().place.side!=place.side)
                runs.push_back({place,t*3,0});
            runs.back().count+=3;
        }
        return moved;
    }
};
