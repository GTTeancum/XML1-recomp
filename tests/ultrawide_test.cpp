#include "../renderer/wide_projection.h"
#include <cmath>
#include <cstdio>
#define CHECK(x) do { if(!(x)){std::printf("Failed line %d: %s\n",__LINE__,#x);return 1;} }while(0)
struct Matrix {float m[4][4];};
#include <initializer_list>
#include "corner_hud_test.h"
#include "wide_features.h"
int main(){
    CHECK(wide_features()==0);
    CHECK(test_corner_hud()==0);
    auto hud=xml1_menu_rect(3440,1440,3440,1440,1280,720);
    CHECK(hud.x==440 && hud.y==0 && hud.width==2560 && hud.height==1440);
    auto small=xml1_menu_rect(1920,1080,3440,1440,1280,720);
    CHECK(small.x==246 && small.y==138 && small.width==1428 && small.height==803);
    const int sizes[][2]={{2560,1080},{3440,1440},{3840,1600},{5120,1440},{3441,1440}};
    for(auto& s:sizes){
        int w=s[0],h=s[1];
        auto ui=xml1_fit_content(w,h,1280,720);
        auto scene=xml1_scene_rect(w,h,1280,720);
        CHECK(scene.width==w && scene.height==h && !scene.x && !scene.y);
        Matrix p={};p.m[0][0]=1;p.m[1][1]=1.5f;p.m[2][3]=1;p.m[2][2]=1;
        Matrix old=p;
        CHECK(xml1_expand_camera(w,h,1280,720,p,false,nullptr,0,0));
        CHECK(p.m[0][0]<1 && p.m[1][1]==1.5f && p.m[2][3]==1);
        float v[5][30]={};
        for(int i=0;i<5;++i){
            v[i][3]=float(i+1);v[i][0]=(i-2)*.6f*v[i][3];v[i][4]=.52f;
        }
        CHECK(xml1_expand_camera(w,h,1280,720,old,true,(unsigned char*)v,5,sizeof(v[0])));
        for(int i=0;i<5;++i){
            float x=(i-2)*.6f;
            float expected=ui.x+(1+x)*ui.width/2;
            float fixed=(1+x*p.m[0][0]+p.m[2][0])*w/2;
            float shader=(1+v[i][0]/v[i][3])*w/2;
            CHECK(std::abs(expected-fixed)<.001f && std::abs(expected-shader)<.001f);
            CHECK(shader>0 && shader<w && v[i][3]==i+1 && v[i][4]==.52f);
            v[i][3]=1;
        }
        CHECK(!xml1_expand_camera(w,h,1280,720,old,true,(unsigned char*)v,5,sizeof(v[0])));
        Matrix ortho={};ortho.m[3][3]=1;
        CHECK(!xml1_expand_camera(w,h,1280,720,ortho,false,nullptr,0,0));
    }
    CHECK(!xml1_wide_output(1920,1080,1280,720));
    CHECK(!xml1_wide_output(3440,1440,640,480));
    CHECK(!xml1_wide_output(1366,768,1280,720));
    puts("PASS wide projections, overlay coordinates, presentation, UI and legacy modes");
}
