#pragma once
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
#include <memory>
namespace raid {
// A session owns its queues even if the player backs out during the TLS handshake.
struct Stream {
    std::atomic<bool> closed{false},failed{false};
    std::atomic<unsigned> error{0};
    std::atomic<bool> upgraded{false};
    bool autoProxyFirst=false;
    std::mutex lock;
    std::deque<coop::Bytes> rx,tx;
    using Packet=coop::Bytes;
    void receive(Packet data){
        std::lock_guard<std::mutex> guard(lock);
        if(data.empty()||data.size()>1200||rx.size()>=128){failed=true;return;}
        rx.emplace_back(std::move(data));
    }
    void send(Packet data){
        std::lock_guard<std::mutex> guard(lock);
        if(!running())return;
        if(tx.size()>=48){failed=true;return;}
        tx.emplace_back(std::move(data));
    }
    void command(const std::string& text){send(Packet(text.begin(),text.end()));}
    Packet take(bool incoming){
        std::lock_guard<std::mutex> guard(lock);
        auto& q=incoming?rx:tx;
        if(q.empty())return {};
        Packet b=std::move(q.front());q.pop_front();return b;
    }
    bool running()const{return !closed&&!failed;}
};
using Channel=std::shared_ptr<Stream>;
inline void (*openChannel)(Channel,const std::string&)=nullptr;
}
