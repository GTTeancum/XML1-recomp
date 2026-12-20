#include "../renderer/corner_hud.h"
static int test_corner_hud(){
    Matrix m[3]={};
    for(auto &matrix:m)for(int i=0;i<4;++i)matrix.m[i][i]=1;
    // Screenshot positions relative to the 1524-pixel wide guest frame.
    for(bool program:{false,true})for(int side:{-1,1})for(int mode:{0,1,2}) {
        for(bool panel:{false,true}) {
            float l=panel?.11f:.065f,r=panel?.32f:.115f;
            float top=panel?.71f:.48f,bottom=panel?.90f:.56f;
            float v[4][30]={};
            for(int i=0;i<4;++i) {
                v[i][0]=side*(1-2*(i%2?r:l));v[i][1]=1-2*(i<2?top:bottom);
                v[i][3]=1;v[i][4]=.625f;
            }
            auto data=(unsigned char*)v;
            auto group=xml1_hud_draw(m,program,data,4,sizeof(v[0]));
            CHECK(group.side==side && group.group==(panel?HudGroup::panel:HudGroup::items));
            Matrix projection=m[2];unsigned x=440;
            xml1_place_hud(group,mode,3440,x,2560,projection,program,data,4,sizeof(v[0]));
            CHECK(x==unsigned(mode?(side<0?0:880):440));
            for(int i=0;i<4;++i) {
                float px=x+1280*(1+v[i][0]+projection.m[3][0]);
                float py=720*(1-v[i][1]-projection.m[3][1]);
                float edge=side<0?px:3440-px;
                CHECK(std::abs(edge-((mode?0:440)+2560*((i%2?r:l)-(mode==2?(panel?.075f:.04f):0))))<.001f);
                CHECK(std::abs(py-1440*((i<2?top:bottom)+(mode==2&&panel?.055f:0)))<.001f);
                CHECK(v[i][4]==.625f && py<1440 && edge>0);
            }
        }
    }
    float v[3][4]={{-.3f,.95f,0,1},{.3f,.95f,0,1},{.3f,.8f,0,1}};
    auto data=(unsigned char*)v;
    CHECK(!xml1_hud_draw(m,false,data,3,16).side);
    for(auto &p:v)p[1]=-.5f;
    CHECK(!xml1_hud_draw(m,true,data,3,16).side);
    v[0][0]=-.8f;
    CHECK(!xml1_hud_draw(m,true,data,3,16).side);
    // Counter text, level, central label and power icon in one font batch.
    for(bool program:{false,true})for(int side:{-1,1})for(int mode:{1,2}) {
        float quads[5][4][4]={};
        const float positions[][4]={{.098f,.48f,.115f,.515f},{.098f,.53f,.115f,.565f},
            {.294f,.845f,.31f,.886f},{.46f,.35f,.54f,.39f},{.06f,.09f,.205f,.35f}};
        uint16_t ids[30];
        for(int q=0;q<5;++q) {
            for(int i=0;i<4;++i) {
                auto pt=quads[q][i];
                pt[0]=side*(1-2*positions[q][i%2?2:0]);
                pt[1]=1-2*positions[q][i<2?1:3];pt[3]=1;
            }
            unsigned j=0;
            for(int k:{0,1,2,2,1,3})ids[q*6+j++]=uint16_t(q*4+k);
        }
        auto src=(unsigned char*)quads;
        CHECK(!xml1_hud_draw(m,program,src,20,16).side);
        CHECK(xml1_hud_draw(m,program,src+16*16,4,16).group==HudGroup::powers);
        HudBatch batch;
        CHECK(batch.split(m,program,src,16,5,30,ids));
        CHECK(batch.runs.size()==4 && batch.runs[0].count==12);
        for(auto run:batch.runs) {
            unsigned x=440;
            Matrix proj=m[2];
            auto out=batch.bytes.data()+16*run.first;
            xml1_place_hud(run.place,mode,3440,x,2560,proj,program,out,run.count,16);
            for(unsigned j=0;j<run.count;++j) {
                unsigned i=run.first+j,q=i/6;
                float pt[4];std::memcpy(pt,out+16*j,16);
                const float *orig=quads[q][ids[i]%4];
                float dx=q==3?0:side*(440+(mode==2?(q==2?192.f:102.4f):0));
                float dy=mode==1?0:q==2?79.2f:q==4?-64.8f:0;
                CHECK(std::abs(x+1280*(1+pt[0]+proj.m[3][0])-(440+1280*(1+orig[0])+dx))<.001f);
                CHECK(std::abs(720*(1-pt[1]-proj.m[3][1])-(720*(1-orig[1])+dy))<.001f);
            }
        }
        CHECK(batch.split(m,program,src,16,6,8,nullptr));
        CHECK(batch.split(m,program,src,16,7,8,nullptr));
    }
    // The minimap spans x=1486..1669 and y=327..510 in a centered
    // 1524x857 frame. The top strip, left strip and arrow must stay together.
    for(bool program:{false,true})for(int mode:{0,1,2})for(unsigned screen:{3440u,5120u}) {
        float verts[9][4][4]={};
        const float rects[][4]={{.803f,.382f,.923f,.422f},{.803f,.422f,.825f,.596f},
            {.825f,.422f,.923f,.596f},{.85f,.49f,.87f,.52f},
            {.803f,.382f,.923f,.596f},
            // Padded edge tiles extending outside the visible map.
            {.77f,.326f,.884f,.422f},{.77f,.598f,.884f,.674f},
            {.751f,.322f,.971f,.678f},{.45f,.35f,.55f,.42f}};
        uint16_t ids[54];
        for(unsigned q=0;q<9;++q) {
            for(unsigned i=0;i<4;++i) {
                auto p=verts[q][i];
                p[0]=2*rects[q][i%2?2:0]-1;
                p[1]=1-2*rects[q][i<2?1:3];p[3]=1;
            }
            unsigned j=0;
            for(int k:{0,1,2,2,1,3})ids[q*6+j++]=uint16_t(q*4+k);
        }
        HudBatch map;
        CHECK(map.split(m,program,(unsigned char*)verts,16,5,54,ids));
        CHECK(map.runs.size()==2 && map.runs[0].count==48 && map.runs[0].place.side==1);
        CHECK(!map.runs[1].place.side);
        for(unsigned q=0;q<8;++q) {
            auto data=(unsigned char*)verts[q];
            auto place=xml1_hud_draw(m,program,data,4,16);
            CHECK(place.side==1);
            Matrix proj=m[2];unsigned x=(screen-2560)/2;
            xml1_place_hud(place,mode,screen,x,2560,proj,program,data,4,16);
            CHECK(x==(mode?screen-2560:(screen-2560)/2));
            for(unsigned i=0;i<4;++i) {
                auto p=verts[q][i];
                CHECK(std::abs(p[0]+proj.m[3][0]-(2*rects[q][i%2?2:0]-1+(mode==2?.08f:0)))<.00001f);
                CHECK(std::abs(p[1]+proj.m[3][1]-(1-2*rects[q][i<2?1:3]))<.00001f);
            }
        }
    }
    CHECK(xml1_map_bounds(.85f,.382f,.89f,.422f));
    CHECK(xml1_map_bounds(.85f,.598f,.89f,.627f));
    CHECK(!xml1_map_bounds(.46f,.38f,.54f,.60f));
    CHECK(!xml1_map_bounds(.76f,.70f,.91f,.91f));
    CHECK(!xml1_map_bounds(.78f,.09f,.92f,.35f));
    CHECK(xml1_map_view_x(2616,90,3440,440,2560,0)==2616);
    CHECK(xml1_map_view_x(2616,90,3440,440,2560,1)==3056);
    CHECK(xml1_map_view_x(2616,90,3440,440,2560,2)==3158);
    CHECK(xml1_map_view_x(1558,51,2048,262,1524,2)==1881);
    CHECK(xml1_map_view_x(2890,110,3440,440,2560,2)==2890);
    puts("PASS minimap tiles, border and marker, separate and mixed draws");
    puts("PASS batched potion digits, level, center text, ability wheel and mirrored placement");
    puts("PASS HUD modes, mirrored panels, counters, center and mixed draws");
    return 0;
}
