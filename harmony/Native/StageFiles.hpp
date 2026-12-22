#pragma once
// A single sequential rawfile keeps ICU setup independent of HAP directory
// lookup cost. The OS verifies the signed package. No code is extracted.
#include <rawfile/raw_file_manager.h>
#include <rawfile/raw_file.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

namespace PPStorage {
struct Reader {
    RawFile* Handle = nullptr;
    int64_t Left = 0;
    std::vector<char> Cache;
    size_t Used=0, Filled=0;
    explicit Reader(NativeResourceManager* Manager) : Cache(1024*1024){
        Handle=OH_ResourceManager_OpenRawFile(Manager,"uefiles/Cabin.ppr");
        if(Handle) Left=OH_ResourceManager_GetRawFileSize(Handle);
    }
    ~Reader(){if(Handle)OH_ResourceManager_CloseRawFile(Handle);}
    bool Take(void* Data,size_t Size,FILE* Output=nullptr){
        if(Left<0 || Size>uint64_t(Left)+Filled-Used)return false;
        char* D=static_cast<char*>(Data);
        while(Size){
            if(Used==Filled){
                int Want=int(std::min<int64_t>(Left,int64_t(Cache.size())));
                if(Want<=0)return false;
                int N=OH_ResourceManager_ReadRawFile(Handle,Cache.data(),Want);
                if(N<=0||N>Want)return false;
                Filled=size_t(N);Used=0;Left-=N;
            }
            size_t Part=std::min(Size,Filled-Used);
            if(Output){
                if(std::fwrite(Cache.data()+Used,1,Part,Output)!=Part)return false;
            }else{
                std::memcpy(D,Cache.data()+Used,Part);D+=Part;
            }
            Size-=Part;Used+=Part;
        }
        return true;
    }
};
inline bool EnsureDir(const std::string& Name){
    return ::mkdir(Name.c_str(),0700)==0 || errno==EEXIST;
}
inline bool AssetExists(const std::string& File){
    struct stat S{};
    return ::stat(File.c_str(),&S)==0 && S_ISREG(S.st_mode) && S.st_size>0;
}
inline bool Install(NativeResourceManager* Manager,const std::string& Private){
    if(!Manager || Private.empty())return false;
    Reader R(Manager);
    char Magic[8],Id[32]={};uint32_t Count=0;
    if(!R.Handle || !R.Take(Magic,8) || std::memcmp(Magic,"PPCAB01\n",8)!=0 ||
       !R.Take(&Count,4) || Count==0 || Count>65535 || !R.Take(Id,sizeof(Id)))return false;
    const std::string Root=Private+"/ue/";
    if(!EnsureDir(Root))return false;
    const std::string Stamp=Root+".pp-ready";
    if(FILE* F=std::fopen(Stamp.c_str(),"rb")){
        char Old[sizeof(Id)]={};
        bool Same=std::fread(Old,1,sizeof(Old),F)==sizeof(Old)&&std::memcmp(Id,Old,sizeof(Id))==0;
        std::fclose(F);
        if(Same&&AssetExists(Root+"Engine/Content/EngineFonts/RobotoDistanceField.uasset")
               &&AssetExists(Root+"PastPerihelion/PastPerihelion.uproject")
               &&AssetExists(Root+"PastPerihelion/Content/Geometry/RelayBench.meshbin")
               &&AssetExists(Root+"PastPerihelion/Content/ShaderArchive-Global-SF_VULKAN_SM5-VULKAN_SM5.ushaderbytecode"))return true;
    }
    std::string Previous;
    for(uint32_t I=0;I<Count;++I){
        uint16_t Length=0;uint32_t Size=0;
        if(!R.Take(&Length,2)||!R.Take(&Size,4)||!Length||Length>1024||Size>512u*1024u*1024u)return false;
        std::string Rel(Length,'\0');
        if(!R.Take(&Rel[0],Length) || Rel.find('\0')!=std::string::npos ||
           Rel.find('\\')!=std::string::npos || Rel.find(':')!=std::string::npos ||
           Rel.find("..")!=std::string::npos || Rel.find("/Saved/")!=std::string::npos ||
           (Rel.rfind("Engine/",0)!=0&&Rel.rfind("PastPerihelion/",0)!=0))return false;
        const std::string Full=Root+Rel;
        const std::string Dir=Full.substr(0,Full.rfind('/'));
        if(Dir!=Previous){
            for(size_t Pos=Root.size();Pos<=Dir.size();++Pos)
                if(Pos==Dir.size()||Dir[Pos]=='/')if(!EnsureDir(Dir.substr(0,Pos)))return false;
            Previous=Dir;
        }
        const auto Tmp=Full+".pp-part";
        FILE* F=std::fopen(Tmp.c_str(),"wb");
        if(!F)return false;
        const bool Written=R.Take(nullptr,Size,F);
        const bool Closed=std::fclose(F)==0;
        if(!Written||!Closed||::rename(Tmp.c_str(),Full.c_str())!=0)return false;
    }
    if(R.Left!=0||R.Used!=R.Filled)return false;
    const std::string Part=Stamp+".pp-part";
    FILE* Mark=std::fopen(Part.c_str(),"wb");
    if(!Mark)return false;
    const bool Good=std::fwrite(Id,1,sizeof(Id),Mark)==sizeof(Id);
    return std::fclose(Mark)==0 && Good && ::rename(Part.c_str(),Stamp.c_str())==0;
}
}
