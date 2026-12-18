#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <zmq.hpp>
#include <zmq_addon.hpp>
#include <nlohmann/json.hpp>

namespace fs=std::filesystem;
using Json=nlohmann::json;

struct Refresh {
    std::string peer;
    int pending=0,finished=0;
    void receive(const std::string& sender,const std::string& raw,const fs::path& folder){
        if(peer.empty())peer=sender;
        if(!pending || peer!=sender)return;
        auto message=Json::parse(raw,nullptr,false);
        if(!message.is_object() || !message.contains("payload") || message["payload"]!=Json::array() ||
            message["type"]!="response" || message["id"]!=pending)return;
        auto temp=folder/L"source-ready.tmp";
        std::ofstream output(temp);
        output<<pending;output.close();
        if(!output)throw std::runtime_error("Unable to acknowledge seed refresh");
        fs::rename(temp,folder/L"source-ready.txt");
        finished=pending;pending=0;
    }
    template<class Send> void request(const fs::path& folder,Send send){
        if(peer.empty())return;
        int token=0;
        if(!(std::ifstream(folder/L"source-request.txt")>>token) || token<=0 || token==INT_MAX ||
           token==pending || token==finished)return;
        send(peer,Json{{"type","request"},{"method","load_new_game_source"}});
        send(peer,Json{{"type","request"},{"method","get_uberstates"},{"payload",Json::array()},{"id",token}});
        pending=token;
    }
};

int wmain(int argc,wchar_t** argv){
    if(argc==3 && std::wstring_view(argv[1])==L"--self-test"){
        fs::path test=fs::path(argv[2])/("receiver-"+std::to_string(GetCurrentProcessId()));
        fs::create_directory(test);
        Refresh r;
        std::ofstream(test/"source-request.txt")<<"127";
        std::vector<Json> messages;
        auto send=[&](auto,Json j){messages.push_back(j);};
        r.request(test,send);
        if(!messages.empty())return 5;
        r.receive("game","{}",test);
        r.request(test,send);r.request(test,send);
        if(messages.size()!=2 || messages[0]["method"]!="load_new_game_source" ||
           messages[1]["method"]!="get_uberstates" || messages[1]["id"]!=127 || messages[1]["payload"]!=Json::array())return 6;
        auto ack=Json{{"id",127},{"payload",Json::array()},{"type","response"}};
        r.receive("other",ack.dump(),test);
        r.receive("game","bad",test);
        if(fs::exists(test/"source-ready.txt"))return 7;
        r.receive("game",ack.dump(),test);
        int ready=0;
        if(!(std::ifstream(test/"source-ready.txt")>>ready) || ready!=127)return 8;
        std::ofstream(test/"source-request.txt")<<"128";
        r.request(test,send);r.receive("game",ack.dump(),test);
        if(messages.size()!=4 || r.pending!=128 || r.finished!=127)return 9;
        ack["id"]=128;r.receive("game",ack.dump(),test);
        if(!(std::ifstream(test/"source-ready.txt")>>ready) || ready!=128)return 10;
        fs::remove(test/"source-ready.txt");fs::remove(test/"source-request.txt");fs::remove(test);
        return 0;
    }
    if(argc!=3)return 2;
    HANDLE game=OpenProcess(SYNCHRONIZE,FALSE,wcstoul(argv[1],nullptr,10));
    if(!game)return 3;
    int result=0;
    try{
        fs::path folder=argv[2];
        Refresh refresh;
        zmq::context_t context;
        zmq::socket_t receiver(context,zmq::socket_type::router);
        receiver.set(zmq::sockopt::linger,0);
        receiver.set(zmq::sockopt::rcvtimeo,250);
        receiver.set(zmq::sockopt::maxmsgsize,int64_t(1024*1024));
        receiver.bind("tcp://127.0.0.1:31414");
        while(WaitForSingleObject(game,0)==WAIT_TIMEOUT){
            std::vector<zmq::message_t> frames;
            auto got=zmq::recv_multipart(receiver,std::back_inserter(frames));
            if(folder.filename()!=L"WorldSession")continue;
            if(got && frames.size()==2)refresh.receive(frames[0].to_string(),frames[1].to_string(),folder);
            refresh.request(folder,[&](const std::string& peer,const Json& message){
                auto data=message.dump();
                receiver.send(zmq::buffer(peer),zmq::send_flags::sndmore);
                receiver.send(zmq::buffer(data));
            });
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';result=4;}
    CloseHandle(game);
    return result;
}
