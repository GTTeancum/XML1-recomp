// Third page of the existing seven-row Advanced Options selector.
// Preserve the user's custom size until a size is explicitly selected.
static const char *wide_names[]={"World view","HUD position","Wide size","Gamepad API",
                                 "Window mode","Pad sharing","Keyboard"};
static constexpr unsigned wide_sizes[][2]={{2560,1080},{3440,1440},{3840,1600},{3840,1080},
                                           {5120,1440},{5120,2160},{2560,1440},{1920,1080}};
static std::string wide_label(const Xml1PcSettings &s,unsigned row) {
    static const char *modes[]={"16:9","Renderer","Camera","Extra"};
    static const char *hud[]={"Center","Edges","Corners"};
    static const char *pads[]={"Auto","XInput","DirectInput"};
    switch(row) {
    case 0:return modes[s.wide_mode];
    case 1:return hud[s.corner_hud];
    case 2:return std::to_string(s.width)+"x"+std::to_string(s.height);
    case 3:return pads[s.pad_driver];
    case 4:return s.fullscreen?"Fullscreen":"Windowed";
    case 5:return s.separate_controllers?"Separate":"Shared";
    default:return s.keyboard_enabled?"On":"Off";
    }
}
static void wide_cycle(Xml1PcSettings &s,unsigned row,unsigned slot) {
    auto next=[slot](unsigned v,unsigned n){return (v+(slot?1:n-1))%n;};
    switch(row) {
    case 0:s.wide_mode=next(s.wide_mode,4);break;
    case 1:s.corner_hud=next(s.corner_hud,3);break;
    case 2:{
        constexpr unsigned n=sizeof(wide_sizes)/sizeof(wide_sizes[0]);
        unsigned i=0;
        while(i<n && (s.width!=wide_sizes[i][0] || s.height!=wide_sizes[i][1]))++i;
        i=i==n?1:next(i,n);
        s.width=wide_sizes[i][0];s.height=wide_sizes[i][1];break;
    }
    case 3:s.pad_driver=next(s.pad_driver,3);break;
    case 4:s.fullscreen^=1;break;
    case 5:s.separate_controllers^=1;break;
    case 6:s.keyboard_enabled^=1;break;
    }
}
