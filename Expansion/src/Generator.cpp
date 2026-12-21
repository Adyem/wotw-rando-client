#define NOMINMAX
#include "Generator.h"
#include "EncounterLogic.h"
#include "Seeker.h"
#include "WorldSlot.h"
#include "Seed.h"
#include "WorldPreferences.h"
#include <Windows.h>
#include <fstream>
namespace genesis {
namespace fs=std::filesystem;
static fs::path installation(){
#ifdef GENESIS_WORLD_CLIENT
    if(steamRelease())return modloader::base_path();
#endif
    if(auto* bundled=_wgetenv(L"GENESIS_SEED_ROOT");bundled && *bundled)return fs::path(bundled);
    auto* local=_wgetenv(L"LOCALAPPDATA");
    if(!local)return {};
    return fs::path(local)/"Programs"/"Ori and the Will of the Wisps Randomizer"/"randomizer";
}
const std::vector<SpawnRegion>& spawnRegions(){
    static const auto regions=[]{
        std::vector<SpawnRegion> result{{"Quick picks",{std::begin(spawns),std::end(spawns)}}};
        auto root=installation();
        if(root.empty())return result;
        std::ifstream areas(root/"areas.wotw");
        std::string pending;
        auto flush=[&]{
            if(pending.empty())return;
            auto dot=pending.find('.');
            std::string region=dot==std::string::npos?"Other":pending.substr(0,dot);
            auto it=std::find_if(result.begin(),result.end(),[&](const auto& r){return r.name==region;});
            if(it==result.end()){result.push_back({region,{}});it=result.end()-1;}
            it->locations.push_back(pending);
            pending.clear();
        };
        for(std::string line;std::getline(areas,line);){
            auto comment=line.find('#');
            if(comment!=std::string::npos)line.resize(comment);
            std::istringstream words(line);
            std::string key,name,at;
            words>>key;
            if(key=="anchor"){
                flush();
                if(words>>name>>at && at=="at")pending=name;
            }else if(key=="nospawn")pending.clear();
        }
        flush();
        return result;
    }();
    return regions;
}
// Resolve installed presets into editable settings before sending CLI options.
// The CLI otherwise overrides preset difficulty and spawn with the menu defaults.
bool Campaign::applyPreset(int index){
    if(index==int(std::size(presets))){
        header[0]=header[40]=header[41]=true; // better_random_spawn, teleporters, tp_refill
        return true;
    }
    if(index<0 || index>int(std::size(presets)))return false;
    auto root=installation();
    if(root.empty())return false;
    auto updated=*this;
    auto find=[](const auto& names,const std::string& key){
        auto it=std::find(std::begin(names),std::end(names),key);
        if(it==std::end(names))throw std::runtime_error("Unknown preset option");
        return int(it-std::begin(names));
    };
    try{
        std::set<int> loaded;
        auto merge=[&](auto& self,int i)->void{
            if(!loaded.insert(i).second)return;
            auto data=nlohmann::json::parse(std::ifstream(root/"world_presets"/(std::string(presets[i])+".json")));
            for(auto& child:data["includes"])self(self,find(presets,child.get<std::string>()));
            if(data.contains("difficulty"))updated.logic=find(logicNames,data.at("difficulty").get<std::string>());
            if(data.contains("spawn"))updated.selectSpawn(spawns[find(spawns,data.at("spawn").get<std::string>())]);
            for(auto& name:data["tricks"])updated.trick[find(tricks,name.get<std::string>())]=true;
            for(auto& name:data["headers"])updated.header[find(headers,name.get<std::string>())]=true;
            for(auto& config:data["headerConfig"]){
                int h=find(headers,config.at("headerName").get<std::string>());
                auto key=config.at("configName").get<std::string>();
                auto p=std::find_if(std::begin(parameters),std::end(parameters),[&](auto& param){return param.header==h && param.key==key;});
                if(p==std::end(parameters) || p->kind!=Kind::Number)throw std::runtime_error("Unknown preset parameter");
                updated.values[p-std::begin(parameters)]=std::stoi(config.at("configValue").get<std::string>());
            }
        };
        merge(merge,index);
        *this=updated;
        return true;
    }catch(const std::exception&){return false;}
}
static void store(const fs::path& path,const std::string& data){
    auto temp=path;temp+=".tmp";
    std::ofstream file(temp,std::ios::binary);
    file<<data;file.close();
    if(!file)throw std::runtime_error("Can't save generated seed");
    // A short-lived reader can prevent Windows from replacing a seed file.
    // Keep the previous file intact and retry only sharing violations.
    for(unsigned attempt=0;;++attempt){
        std::error_code error;
        fs::rename(temp,path,error);
        if(!error)return;
        if(error.value()!=ERROR_SHARING_VIOLATION || attempt==5)
            throw fs::filesystem_error("Saving generated file",temp,path,error);
        Sleep(5u<<attempt);
    }
}
std::vector<FieldPickup> readFieldPickups(const fs::path& session){
    std::ifstream input(session/"loc_data.csv");
    if(!input)input.open(installation()/"loc_data.csv");
    return parseFieldPickups(input);
}
void readShopOffers(void (*emitOffer)(const char*,const char*,int)){
    auto module=GetModuleHandleW(L"Randomizer.dll");
    if(!module)return;
    using Read=void(*)(decltype(emitOffer));
    if(auto read=reinterpret_cast<Read>(GetProcAddress(module,"GenesisReadOffers")))read(emitOffer);
}
SeedLoad loadLocalSeed(const fs::path& path){
    auto module=GetModuleHandleW(L"Randomizer.dll");
    if(!module)return SeedLoad::Failed;
    auto load=reinterpret_cast<bool(*)(const char*,size_t)>(GetProcAddress(module,"GenesisLoadLocalSeed"));
    if(!load)return SeedLoad::Legacy;
    std::ifstream input(path);
    const std::string expected{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
    return !expected.empty() && load(expected.data(),expected.size())?SeedLoad::Verified:SeedLoad::Failed;
}
bool applyWorldSettings(const fs::path& session,const fs::path& world){
    try{
        auto module=GetModuleHandleW(L"Core.dll");
        if(!module)return false;
        auto reload=reinterpret_cast<void(*)()>(GetProcAddress(module,"GenesisReloadWorldSettings"));
#ifndef GENESIS_WORLD_CLIENT
        if(!reload)reload=reinterpret_cast<void(*)()>(GetProcAddress(module,"?reload@settings@core@@YAXXZ"));
#endif
        if(!reload)return false;
        auto settings=nlohmann::json::object();
        if(fs::exists(world/"campaign.json")){
            auto meta=nlohmann::json::parse(std::ifstream(world/"campaign.json"));
            settings=readWorldPreferences(world,meta).settings;
        }else if(fs::exists(world/"settings.json")){
            settings=nlohmann::json::parse(std::ifstream(world/"settings.json"));
        }
        if(!settings.is_object())return false;
        store(session/"settings.json",settings.dump(2));
        reload();
        return true;
    }catch(...){return false;}
}
bool Generator::start(const Campaign& c,const fs::path& out){
    if(process)return false;
    auto root=installation();
    if(root.empty())return false;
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
    encounter::Rules rules{c.skulls,c.logic,c.difficulty==2};
    if(rules.enabled()){
        try{
            std::ifstream source(root/"areas.wotw");
            if(!source)return false;
            auto path=fs::absolute(out/"genesis-areas.wotw");
            store(path,encounter::compile(std::string(std::istreambuf_iterator<char>(source),{}),rules));
            cmd+=L" --areas \""+path.wstring()+L"\"";
        }catch(const std::exception& e){
            std::ofstream(out/"generator.log")<<e.what();
            return false;
        }
    }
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
    if(exitCode!=0){
        std::ifstream log(directory/"generator.log");
        for(std::string line;std::getline(log,line);){
            if(line.find("Failed to reach all locations")!=std::string::npos){
                if(encounter::Rules{settings.skulls,settings.logic,settings.difficulty==2}.enabled())
                    return "No route. Try lighter skulls or another logic difficulty.";
                if(!settings.spawnSupport())return "No route. Try Presets > Spawn support.";
                return "No route. Change spawn or logic difficulty.";
            }
        }
        return "Generation failed. Check generator.log";
    }
    try{
        auto data=nlohmann::json::parse(std::ifstream(directory/"generator.json"));
        auto seed=adaptSeed(settings,data.at("seedFiles").at(0).get<std::string>());
        store(directory/"settings.json",clientPreferences(settings).dump(2));
        store(directory/"rewards.json",seed.rewards.dump(2));
        encounter::Rules rules{settings.skulls,settings.logic,settings.difficulty==2};
        if(rules.enabled())seed.text.insert(seed.text.rfind("\n// Config: "),encounter::tag(rules));
        store(directory/"world.wotwr",seed.text);
        return "ready";
    }catch(const std::exception& e){
        std::ofstream(directory/"generator.log",std::ios::app)<<"\n"<<e.what();
        return "Seed validation failed. See generator.log";
    }
}
}
