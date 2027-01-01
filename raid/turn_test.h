#pragma once
// Only for single-translation-unit Linux TURN test executables.
#include "net.h"
#include <stdexcept>
#include <atomic>
extern "C" {
#include "addr.h"
}

// The test binary alone simulates a network allowing only the TURN port.
// Dropping other ICE checks prevents peer-reflexive direct paths on localhost.
// Count received datagrams separately, including TURN framing and keepalives.
static uint16_t allowedPort=0;
static std::atomic<uint64_t> downlink{0};
extern "C" int __real_conn_send(juice_agent_t*,const addr_record_t*,const char*,size_t,int);
extern "C" int __wrap_conn_send(juice_agent_t* a,const addr_record_t* dst,const char* data,size_t size,int ds){
    if(allowedPort&&addr_get_port((const sockaddr*)&dst->addr)!=allowedPort)return int(size);
    return __real_conn_send(a,dst,data,size,ds);
}
extern "C" int __real_agent_conn_recv(juice_agent_t*,char*,size_t,const addr_record_t*);
extern "C" int __wrap_agent_conn_recv(juice_agent_t* a,char* data,size_t size,const addr_record_t* src){
    if(allowedPort&&addr_get_port((const sockaddr*)&src->addr)==allowedPort)downlink+=size;
    return __real_agent_conn_recv(a,data,size,src);
}

static std::string relayOnly(const std::string& code){
    constexpr int fmt=sodium_base64_VARIANT_URLSAFE_NO_PADDING;
    std::array<unsigned char,6000> raw{};
    size_t n=0;
    if(code.size()<6||sodium_base642bin(raw.data(),raw.size(),code.data()+5,code.size()-5,
                   nullptr,&n,nullptr,fmt)||n<=crypto_box_PUBLICKEYBYTES)
        throw std::runtime_error("bad local description");
    std::string filtered((char*)raw.data(),crypto_box_PUBLICKEYBYTES);
    std::istringstream lines(std::string((char*)raw.data()+filtered.size(),n-filtered.size()));
    std::string line;bool hasRelay=false;
    while(std::getline(lines,line)){
        if(line.rfind("a=candidate:",0)==0){
            if(line.find(" typ relay")==std::string::npos)continue;
            hasRelay=true;
        }
        filtered+=line+"\n";
    }
    if(!hasRelay)return {};
    char output[8200];
    return code.substr(0,5)+sodium_bin2base64(output,sizeof output,(const unsigned char*)filtered.data(),filtered.size(),fmt);
}
