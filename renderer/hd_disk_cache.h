#pragma once
// Included inside texture_pack. Store only generated levels, tightly packed.
// Never persist device pitch, pointers, or original game data.
struct DiskLevels {
    struct Header {
        uint64_t identity, checksum;
        uint32_t scale, version;
    } header{};
    std::wstring file;
    std::vector<unsigned char> data;
    size_t position=0;

    void identify(const std::wstring &dir,const std::wstring &path,uint64_t key,
                  unsigned widthLimit,unsigned heightLimit,unsigned gpuFormat) {
        if(dir.empty())return;
        WIN32_FILE_ATTRIBUTE_DATA info{};
        if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info))return;
        const uint32_t meta[]={info.nFileSizeLow,info.nFileSizeHigh,
            info.ftLastWriteTime.dwLowDateTime,info.ftLastWriteTime.dwHighDateTime,
            widthLimit,heightLimit,gpuFormat};
        Md5 id;
        id.update(&key,sizeof(key));
        id.update(path.data(),path.size()*sizeof(wchar_t));
        id.update(meta,sizeof(meta));
        header.identity=id.key();
        header.version=1;
        file=dir+L"\\"+std::to_wstring(key)+L".bin";
    }

    // Bound transient storage even for malformed files on the 32-bit worker.
    bool prepare(unsigned w,unsigned h,unsigned packed,unsigned scale) {
        if(file.empty())return false;
        unsigned count=0;
        for(unsigned n=scale;n>1;n/=2)++count;
        if(!count)count=xml1_texture_levels(packed);
        const size_t size=chain_bytes(w,h,count,packed&255);
        if(!size || size>64u*1024*1024)return false;
        try {data.resize(size);} catch(...) {return false;}
        header.scale=scale;
        return true;
    }

    uint64_t checksum() const {
        uint64_t sum=header.identity^header.scale;
        for(size_t i=0;i<data.size();i+=8) {
            uint64_t word=0;
            std::memcpy(&word,data.data()+i,std::min(size_t(8),data.size()-i));
            sum=(sum^word)*1099511628211ULL;
        }
        return sum;
    }

    bool read(unsigned w,unsigned h,unsigned packed,unsigned maxW,unsigned maxH,size_t budget) {
        if(file.empty())return false;
        FILE *in=_wfopen(file.c_str(),L"rb");
        if(!in)return false;
        Header saved{};
        bool ok=std::fread(&saved,sizeof(saved),1,in)==1 &&
            saved.version==header.version && saved.identity==header.identity;
        unsigned n=saved.scale;
        ok=ok && n && !(n&(n-1)) && n<=std::min(16384u,maxW)/w &&
            n<=std::min(16384u,maxH)/h;
        unsigned levels=xml1_texture_levels(packed);
        for(unsigned scale=n;scale>1;scale/=2)++levels;
        ok=ok && chain_bytes(w*n,h*n,levels,packed&255)<=budget && prepare(w*n,h*n,packed,n) &&
            std::fread(data.data(),1,data.size(),in)==data.size() &&
            std::fgetc(in)==EOF && !std::ferror(in) && checksum()==saved.checksum;
        std::fclose(in);
        if(!ok)data.clear();
        return ok;
    }

    void transfer(const D3DLOCKED_RECT &lock,unsigned w,unsigned h,unsigned format,bool hit) {
        const unsigned rows=(format==12||format==14)?(h+3)/4:h;
        const size_t stride=chain_bytes(w,h,1,format)/rows;
        if(lock.Pitch<=0 || size_t(lock.Pitch)<stride || rows*stride>data.size()-position)
            throw std::runtime_error("Invalid HD cache row layout");
        for(unsigned y=0;y<rows;++y) {
            auto row=static_cast<unsigned char*>(lock.pBits)+size_t(y)*lock.Pitch;
            if(hit)std::memcpy(row,data.data()+position,stride);
            else std::memcpy(data.data()+position,row,stride);
            position+=stride;
        }
    }

    bool save() {
        if(data.empty() || position!=data.size())return false;
        const auto tmp=file+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        FILE *out=_wfopen(tmp.c_str(),L"wb");
        if(!out)return false;
        header.checksum=checksum();
        bool ok=std::fwrite(&header,sizeof(header),1,out)==1 &&
            std::fwrite(data.data(),1,data.size(),out)==data.size();
        ok=std::fclose(out)==0 && ok;
        if(ok && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING))return true;
        DeleteFileW(tmp.c_str());
        return false;
    }
};
