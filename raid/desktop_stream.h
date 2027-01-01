#pragma once
// WinHTTP and libcurl keep certificate and host verification enabled.
namespace raid {
#ifdef _WIN32
inline void winChannel(Channel s,const std::string& origin,DWORD mode){
    struct Handle{HINTERNET p;~Handle(){if(p)WinHttpCloseHandle(p);}};
    auto fail=[&]{s->error=GetLastError();};
    std::wstring url(origin.begin(),origin.end());
    URL_COMPONENTS parts{};parts.dwStructSize=sizeof(parts);parts.dwHostNameLength=DWORD(-1);
    if(!WinHttpCrackUrl(url.c_str(),0,0,&parts)||parts.nScheme!=INTERNET_SCHEME_HTTPS)return;
    std::wstring host(parts.lpszHostName,parts.dwHostNameLength);
    Handle session{WinHttpOpen(L"GouzuRaid/3.9.2",mode,nullptr,nullptr,0)};
    if(!session.p)return fail();
    WinHttpSetTimeouts(session.p,3500,3500,4000,5000);
    Handle conn{WinHttpConnect(session.p,host.c_str(),parts.nPort,0)};
    if(!conn.p)return fail();
    Handle req{WinHttpOpenRequest(conn.p,L"GET",L"/v39/party",nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!req.p||!WinHttpSetOption(req.p,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy)||
       !WinHttpSetOption(req.p,WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET,nullptr,0)||
       !WinHttpSendRequest(req.p,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.p,nullptr))return fail();
    DWORD status=0,len=sizeof status;
    if(!WinHttpQueryHeaders(req.p,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
            nullptr,&status,&len,nullptr))return fail();
    if(status!=101){s->error=status;return;}
    Handle socket{WinHttpWebSocketCompleteUpgrade(req.p,0)};
    if(!socket.p)return fail();
    if(!s->running())return;
    s->upgraded=true;s->error=0;
    WinHttpCloseHandle(req.p);req.p=nullptr;
    std::thread rx([s,ws=socket.p]{
        unsigned char buf[1200];DWORD used=0;
        while(s->running()){
            DWORD n=0;WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
            if(WinHttpWebSocketReceive(ws,buf+used,sizeof(buf)-used,&n,&type)||type==WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE)break;
            used+=n;
            if(type==WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE||type==WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE){
                s->receive(Bytes(buf,buf+used));used=0;
            }else if(used==sizeof(buf))break;
        }
        s->failed=true;
    });
    while(!s->failed){
        auto b=s->take(false);
        if(b.empty()){
            if(s->closed)break;
            std::this_thread::sleep_for(std::chrono::milliseconds(3));continue;
        }
        auto type=b[0]=='S'||b[0]=='I'?WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE:WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE;
        if(WinHttpWebSocketSend(socket.p,type,b.data(),DWORD(b.size())))break;
    }
    s->failed=true;
    WinHttpWebSocketShutdown(socket.p,1000,nullptr,0);
    rx.join();
}
#else
inline void curlChannel(Channel s,const std::string& origin){
    static const auto init=curl_global_init(CURL_GLOBAL_DEFAULT);
    if(init!=CURLE_OK)return;
    std::unique_ptr<CURL,decltype(&curl_easy_cleanup)> handle(curl_easy_init(),curl_easy_cleanup);
    auto h=handle.get();if(!h)return;
    auto url="ws"+origin.substr(4)+"/v39/party";
    curl_easy_setopt(h,CURLOPT_URL,url.c_str());
    if(auto* ca=std::getenv("CURL_CA_BUNDLE"))curl_easy_setopt(h,CURLOPT_CAINFO,ca);
    curl_easy_setopt(h,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(h,CURLOPT_CONNECTTIMEOUT_MS,4500L);
    curl_easy_setopt(h,CURLOPT_CONNECT_ONLY,2L);
    if(curl_easy_perform(h)!=CURLE_OK)return;
    Bytes current;
    while(!s->failed){
        auto b=s->take(false);
        if(!b.empty()){
            size_t n=0;
            auto mode=b[0]=='S'||b[0]=='I'?CURLWS_BINARY:CURLWS_TEXT;
            if(curl_ws_send(h,b.data(),b.size(),&n,0,mode)!=CURLE_OK||n!=b.size())return;
        }else if(s->closed)return;
        unsigned char buf[1200];size_t n=0;
        const curl_ws_frame* meta=nullptr;
        auto rc=curl_ws_recv(h,buf,sizeof(buf),&n,&meta);
        if(rc==CURLE_AGAIN){std::this_thread::sleep_for(std::chrono::milliseconds(3));continue;}
        if(rc!=CURLE_OK||!meta||(meta->flags&CURLWS_CLOSE)||current.size()+n>sizeof(buf))return;
        if(meta->flags&CURLWS_PONG)continue;
        current.insert(current.end(),buf,buf+n);
        if(!meta->bytesleft&&!(meta->flags&CURLWS_CONT)){
            s->receive(std::move(current));current.clear();
        }
    }
}
#endif
inline void desktopChannel(Channel s,const std::string& origin){
    std::thread([s,origin]{
        try{
#ifdef _WIN32
            DWORD first=WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,second=WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY;
            if(s->autoProxyFirst)std::swap(first,second);
            winChannel(s,origin,first);
            if(s->running()&&!s->upgraded)winChannel(s,origin,second);
#else
            curlChannel(s,origin);
#endif
        }catch(...){}
        s->failed=true;
    }).detach();
}
}
