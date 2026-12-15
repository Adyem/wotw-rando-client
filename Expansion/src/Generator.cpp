#define NOMINMAX
#include "Generator.h"
#include "Seed.h"
#include <Windows.h>
#include <fstream>
namespace genesis {
namespace fs=std::filesystem;
static void store(const fs::path& path,const std::string& data){
    auto temp=path;temp+=".tmp";
    std::ofstream file(temp,std::ios::binary);
    file<<data;file.close();
    if(!file)throw std::runtime_error("Can't save generated seed");
    fs::rename(temp,path);
}
bool Generator::start(const Campaign& c,const fs::path& out){
    if(process)return false;
    const auto* local=_wgetenv(L"LOCALAPPDATA");
    if(!local)return false;
    fs::path root=fs::path(local)/"Programs"/"Ori and the Will of the Wisps Randomizer"/"randomizer";
    std::string revision;
    std::ifstream(root/"seedgen.revision")>>revision;
    if(revision!="d94ecfc999eb0e16ffcbafac071ca13f6f0ee6b8")return false;
    settings=c;directory=out;
    auto exe=root/"seedgen.exe";
    std::wstring cmd=L"\""+exe.wstring()+L"\"";
    auto args=arguments(c);
    for(const auto& arg:args){
        if(arg.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.+:=% !|\n")!=std::string::npos)return false;
        cmd+=L" \""+std::wstring(arg.begin(),arg.end())+L"\"";
    }
    fs::create_directories(directory);
    store(out/"arguments.json",nlohmann::json(args).dump(2));
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
    auto output=[&](const char* name){return CreateFileW((out/name).c_str(),GENERIC_WRITE,FILE_SHARE_READ,&security,
        CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);};
    STARTUPINFOEXW si{};auto& info=si.StartupInfo;
    info.cb=sizeof(si);info.dwFlags=STARTF_USESTDHANDLES;
    info.hStdOutput=output("generator.json");info.hStdError=output("generator.log");
    info.hStdInput=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,0,nullptr);
    HANDLE handles[]={info.hStdOutput,info.hStdError,info.hStdInput};
    SIZE_T size=0;
    InitializeProcThreadAttributeList(nullptr,1,0,&size);
    std::vector<char> storage(size);
    si.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    PROCESS_INFORMATION pi{};
    if(InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&size)){
        if(UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,handles,sizeof(handles),nullptr,nullptr)
           && CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,
                             nullptr,root.c_str(),&info,&pi)){
            process=pi.hProcess;CloseHandle(pi.hThread);
        }
        DeleteProcThreadAttributeList(si.lpAttributeList);
    }
    for(auto h:handles)if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
    return process!=nullptr;
}
std::string Generator::poll(){
    if(!process)return "Generator not running";
    if(WaitForSingleObject(process,0)==WAIT_TIMEOUT)return {};
    DWORD exitCode=1;GetExitCodeProcess(process,&exitCode);CloseHandle(process);process=nullptr;
    if(exitCode!=0)return "Generation failed. Check generator.log";
    try{
        auto data=nlohmann::json::parse(std::ifstream(directory/"generator.json"));
        auto seed=adaptSeed(settings,data.at("seedFiles").at(0).get<std::string>());
        store(directory/"rewards.json",seed.rewards.dump(2));
        store(directory/"world.wotwr",seed.text);
        return "ready";
    }catch(const std::exception& e){
        std::ofstream(directory/"generator.log",std::ios::app)<<"\n"<<e.what();
        return "Reward check failed. See generator.log";
    }
}
}
