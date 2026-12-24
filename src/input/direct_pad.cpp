#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <cstdio>
#include <cwchar>
#include "direct_pad_map.h"

// All calls are serialized by physical_poll_lock. Keep existing assignments
// across scans; native Xbox slots take priority if a new pad is connected.
namespace {
struct Pad {
    IDirectInputDevice8W *device=nullptr;
    GUID guid{};
    bool sony=false,rot=false,seen=false;
    void close() {
        if(device){device->Unacquire();device->Release();device=nullptr;}
    }
};
struct Manager {
    IDirectInput8W *api=nullptr;
    HWND window=nullptr;
    Pad pads[4]{};
    unsigned reserved=0;
    ULONGLONG next=0,refresh=0;
    UINT rawCount=0;
    ~Manager(){
        for(auto &p:pads)p.close();
        if(api)api->Release();
        if(window)DestroyWindow(window);
    }
};
Manager di;
BOOL CALLBACK add_pad(const DIDEVICEINSTANCEW *info,void*) {
    unsigned kind=GET_DIDEVICE_TYPE(info->dwDevType);
    if(kind!=DI8DEVTYPE_GAMEPAD && kind!=DI8DEVTYPE_JOYSTICK)return DIENUM_CONTINUE;
    Pad *freeSlot=nullptr;
    for(unsigned i=0;i<4;i++) {
        auto &p=di.pads[i];
        if(p.device && IsEqualGUID(info->guidInstance,p.guid)){p.seen=true;return DIENUM_CONTINUE;}
        if(!p.device && !(di.reserved&(1u<<i)) && !freeSlot)freeSlot=&p;
    }
    if(!freeSlot)return DIENUM_CONTINUE;
    IDirectInputDevice8W *d=nullptr;
    if(FAILED(di.api->CreateDevice(info->guidInstance,&d,nullptr)))return DIENUM_CONTINUE;
    DIPROPGUIDANDPATH path{};
    path.diph.dwSize=sizeof(path);path.diph.dwHeaderSize=sizeof(DIPROPHEADER);
    bool ig=SUCCEEDED(d->GetProperty(DIPROP_GUIDANDPATH,&path.diph)) &&
        (std::wcsstr(path.wszPath,L"IG_") || std::wcsstr(path.wszPath,L"ig_"));
    // Xbox devices have their own XInput path. Avoid a duplicate player.
    if(ig || FAILED(d->SetDataFormat(&c_dfDIJoystick2)) ||
       FAILED(d->SetCooperativeLevel(di.window,DISCL_BACKGROUND|DISCL_NONEXCLUSIVE))) {
        d->Release();return DIENUM_CONTINUE;
    }
    auto range=[&](DWORD offset) {
        DIPROPRANGE r={{sizeof(DIPROPRANGE),sizeof(DIPROPHEADER),offset,DIPH_BYOFFSET},0,65535};
        return SUCCEEDED(d->SetProperty(DIPROP_RANGE,&r.diph));
    };
    range(DIJOFS_X);range(DIJOFS_Y);range(DIJOFS_Z);range(DIJOFS_RZ);
    bool rx=range(DIJOFS_RX),ry=range(DIJOFS_RY);
    freeSlot->rot=rx && ry;
    freeSlot->sony=LOWORD(info->guidProduct.Data1)==0x054c;
    freeSlot->device=d;freeSlot->guid=info->guidInstance;freeSlot->seen=true;
    d->Acquire();
    std::fprintf(stderr,"[DIRECTINPUT] slot %d product %08lx Sony=%d\n",
        int(freeSlot-di.pads),info->guidProduct.Data1,int(freeSlot->sony));
    return DIENUM_CONTINUE;
}
}
extern "C" int xml1_direct_read(unsigned slot,unsigned reserved,Xml1PcGamepad *out) {
    if(slot>=4)return 0;
    ULONGLONG now=GetTickCount64();
    if(di.reserved!=reserved || now>=di.next) {
        // Avoid repeatedly opening the device list during gameplay.
        UINT count=0;
        bool changed=reserved!=di.reserved || !di.next || now>=di.refresh;
        if(GetRawInputDeviceList(nullptr,&count,sizeof(RAWINPUTDEVICELIST))!=UINT(-1)) {
            changed=changed || count!=di.rawCount;
            di.rawCount=count;
        }
        di.next=now+1000;di.reserved=reserved;
        if(changed) {
            di.refresh=now+15000;
            if(!di.api && FAILED(DirectInput8Create(GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,
                    IID_IDirectInput8W,reinterpret_cast<void**>(&di.api),nullptr)))return 0;
            if(!di.window)di.window=CreateWindowExW(0,L"STATIC",L"XML1 controller input",
                WS_POPUP,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
            if(!di.window)return 0;
            for(unsigned i=0;i<4;++i){
                if(reserved&(1u<<i))di.pads[i].close();
                di.pads[i].seen=false;
            }
            if(SUCCEEDED(di.api->EnumDevices(DI8DEVCLASS_GAMECTRL,add_pad,nullptr,DIEDFL_ATTACHEDONLY)))
                for(auto &p:di.pads)if(!p.seen)p.close();
        }
    }
    auto &p=di.pads[slot];
    if(!p.device)return 0;
    DIJOYSTATE2 js{};
    auto read=[&](){
        p.device->Poll();
        return p.device->GetDeviceState(sizeof(js),&js);
    };
    if(FAILED(read()) && (FAILED(p.device->Acquire()) || FAILED(read()))) {
        p.close();di.next=0;return 0;
    }
    DirectSample sample;
    sample.x=js.lX;sample.y=js.lY;sample.z=js.lZ;sample.rz=js.lRz;
    sample.rx=js.lRx;sample.ry=js.lRy;sample.rotationPair=p.rot;
    sample.pov=js.rgdwPOV[0];
    for(int i=0;i<12;++i)if(js.rgbButtons[i]&128)sample.buttons|=1u<<i;
    *out=xml1_direct_map(sample,p.sony);
    return 1;
}
