#pragma once
#include <juice/juice.h>
#include <sodium.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <deque>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

namespace coop {
using Bytes=std::vector<unsigned char>;

// A fresh, one-opponent identity per link. Exchange both descriptions over
// a trusted channel. The public key in the invitation pins the other endpoint.
class Link {
    static constexpr size_t overhead=crypto_box_NONCEBYTES+crypto_box_MACBYTES;
    static constexpr int variant=sodium_base64_VARIANT_URLSAFE_NO_PADDING;
    unsigned char pk[crypto_box_PUBLICKEYBYTES],sk[crypto_box_SECRETKEYBYTES];
    unsigned char remote[crypto_box_PUBLICKEYBYTES]{};
    juice_agent_t* ice=nullptr;
    bool host;
    std::string prefix(bool owner)const{
#ifdef GOUZU_RAID
        return owner?"GZ5H-":"GZ5G-";
#else
        return owner?"GZ1H-":"GZ1G-";
#endif
    }
    const std::chrono::steady_clock::time_point since=std::chrono::steady_clock::now();
    std::mutex mutex;
    std::deque<Bytes> inbox;
    std::atomic<bool> ready{false},paired{false};
    static void received(juice_agent_t*,const char* data,size_t size,void* ptr){
        auto& link=*static_cast<Link*>(ptr);
        if(!link.paired||size<=overhead||size>1200)return;
        auto p=reinterpret_cast<const unsigned char*>(data);
        Bytes plain(size-overhead);
        if(crypto_box_open_easy(plain.data(),p+crypto_box_NONCEBYTES,size-crypto_box_NONCEBYTES,
                                p,link.remote,link.sk))return;
        std::lock_guard<std::mutex> lock(link.mutex);
        if(link.inbox.size()>=64)link.inbox.pop_front();
        link.inbox.emplace_back(std::move(plain));
    }
public:
    Link(bool isHost,const char* stun,uint16_t port,juice_turn_server_t* turn=nullptr,int count=1):host(isHost){
        if(sodium_init()<0||crypto_box_keypair(pk,sk))throw std::runtime_error("key initialization failed");
        juice_config_t config{};
        config.user_ptr=this;
        if(stun&&*stun){config.stun_server_host=stun;config.stun_server_port=port;}
        if(turn){config.turn_servers=turn;config.turn_servers_count=count;}
        config.cb_gathering_done=[](juice_agent_t*,void* ptr){static_cast<Link*>(ptr)->ready=true;};
        config.cb_recv=received;
        ice=juice_create(&config);
        if(!ice||juice_gather_candidates(ice)<0){
            if(ice)juice_destroy(ice);
            throw std::runtime_error("ICE initialization failed");
        }
    }
    ~Link(){juice_destroy(ice);sodium_memzero(sk,sizeof sk);}
    Link(const Link&)=delete;
    bool failed()const{return juice_get_state(ice)==JUICE_STATE_FAILED;}
    bool connected()const{
        auto s=juice_get_state(ice);
        return paired&&(s==JUICE_STATE_CONNECTED||s==JUICE_STATE_COMPLETED);
    }
    std::string invitation(bool& reflected){
        if(!ready&&std::chrono::steady_clock::now()-since<std::chrono::seconds(6))return {};
        char sdp[JUICE_MAX_SDP_STRING_LEN]{};
        if(juice_get_local_description(ice,sdp,sizeof sdp)<0||!strstr(sdp,"a=candidate:"))return {};
        reflected=strstr(sdp,"typ srflx")!=nullptr;
        Bytes b(pk,pk+sizeof pk);
        b.insert(b.end(),sdp,sdp+strlen(sdp));
        std::string code(sodium_base64_ENCODED_LEN(b.size(),variant),'\0');
        sodium_bin2base64(code.data(),code.size(),b.data(),b.size(),variant);
        code.resize(strlen(code.c_str()));
        return prefix(host)+code;
    }
    bool accept(const std::string& code){
        if(paired||code.size()<6||code.size()>6000||code.compare(0,5,prefix(!host)))return false;
        unsigned char raw[sizeof remote+JUICE_MAX_SDP_STRING_LEN]{};
        size_t n=0;
        if(sodium_base642bin(raw,sizeof raw-1,code.data()+5,code.size()-5,nullptr,&n,nullptr,variant)||
           n<=sizeof remote||!memcmp(raw,pk,sizeof pk))return false;
        auto sdp=reinterpret_cast<const char*>(raw+sizeof remote);
        if(strlen(sdp)!=n-sizeof remote||!strstr(sdp,"a=ice-ufrag:")||
           !strstr(sdp,"a=ice-pwd:")||!strstr(sdp,"a=candidate:"))return false;
        unsigned char check[crypto_box_BEFORENMBYTES];
        if(crypto_box_beforenm(check,raw,sk))return false;
        sodium_memzero(check,sizeof check);
        if(juice_set_remote_description(ice,sdp)<0)return false;
        memcpy(remote,raw,sizeof remote);
        paired=true;
        juice_set_remote_gathering_done(ice);
        return true;
    }
    bool relayed() const{
        char a[JUICE_MAX_CANDIDATE_SDP_STRING_LEN]{},b[sizeof a]{};
        return connected()&&!juice_get_selected_candidates(ice,a,sizeof a,b,sizeof b)&&
               (strstr(a,"typ relay")||strstr(b,"typ relay"));
    }
    bool send(const Bytes& data){
        if(!connected()||data.empty()||data.size()+overhead>1200)return false;
        unsigned char packet[1200];
        randombytes_buf(packet,crypto_box_NONCEBYTES);
        if(crypto_box_easy(packet+crypto_box_NONCEBYTES,data.data(),data.size(),packet,remote,sk))return false;
        return juice_send(ice,reinterpret_cast<char*>(packet),data.size()+overhead)==0;
    }
    std::deque<Bytes> drain(){
        std::deque<Bytes> result;
        std::lock_guard<std::mutex> lock(mutex);
        result.swap(inbox);
        return result;
    }
};
}
