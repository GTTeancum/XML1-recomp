#include "input/direct_pad_map.h"
#include <string>
#include "ui/wide_options.inc"
static int wide_features() {
    static_assert(sizeof(Xml1PcSettings)==1980);
    static_assert(sizeof(Xml1PcInputSnapshot)==2388);
    for(unsigned width:{3440u,5120u})for(unsigned mode:{1u,2u,3u}) {
        Matrix p={};
        p.m[0][0]=.9f;p.m[1][1]=1.6f;p.m[2][3]=-1;
        CHECK(xml1_camera_adjust(&p.m[0][0],width,1440,mode)==(mode>=2));
        if(mode>=2)CHECK(std::abs(p.m[0][0]-1.6f*1440/width/(mode==3?1.125f:1.f))<.0001f);
        CHECK(xml1_expand_camera(width,1440,1280,720,p,false,nullptr,0,0,mode));
        CHECK(std::abs(p.m[0][0]-1.6f*1440/width)<.0001f);
        CHECK(p.m[1][1]==1.6f);
    }
    float ortho[16]={};ortho[15]=1;
    CHECK(!xml1_camera_adjust(ortho,3440,1440,2));
    Matrix m[3]={};
    for(auto &a:m)for(unsigned j=0;j<4;++j)a.m[j][j]=1;
    // Gold row, potion row and centered XP in one triangle list.
    float triangles[9][4]={};
    for(unsigned i=0;i<9;i++) {
        float x=(i<3?.10f:i<6?.09f:.49f)+(i%3==1?(i<3?.15f:.02f):0);
        float y=(i<3?.43f:i<6?.48f:.72f)+(i%3==2?.035f:0);
        triangles[i][0]=2*x-1;triangles[i][1]=1-2*y;triangles[i][3]=1;
    }
    HudBatch batch;
    CHECK(batch.split(m,false,(unsigned char*)triangles,16,5,9,nullptr));
    CHECK(batch.runs.size()==2 && batch.runs[0].count==6 && batch.runs[0].place.group==HudGroup::items);
    CHECK(!batch.runs[1].place.side);
    Xml1PcSettings settings{};
    for(unsigned i=0;i<7;++i) {
        CHECK(wide_names[i][0]);
        settings.width=3440;settings.height=1440;
        auto before=wide_label(settings,i);
        wide_cycle(settings,i,1);CHECK(before!=wide_label(settings,i));
        wide_cycle(settings,i,0);CHECK(before==wide_label(settings,i));
    }
    DirectSample sample;sample.rotationPair=true;
    sample.buttons=(1u<<1)|(1u<<9)|(1u<<4);
    sample.rx=65535;sample.ry=0;sample.rz=0;sample.z=65535;sample.pov=4500;
    auto pad=xml1_direct_map(sample,true);
    CHECK(pad.analog[0]==255 && pad.analog[1]==0 && pad.analog[5]==255);
    CHECK(pad.analog[6]==255 && pad.analog[7]==0 && pad.buttons==25);
    CHECK(pad.rx==32767 && pad.ry==32767 && !pad.lx && !pad.ly);
    sample.buttons=1;sample.pov=0xffffffff;
    pad=xml1_direct_map(sample,false);
    CHECK(!pad.buttons && pad.analog[0]==255 && pad.rx==32767 && pad.ry==32767);
    puts("PASS camera, gold / potions / XP, Advanced page and gamepad mapping");
    return 0;
}
