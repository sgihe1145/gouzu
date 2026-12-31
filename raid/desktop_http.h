#pragma once
#ifdef _WIN32
#include <winhttp.h>
#else
#include <curl/curl.h>
#endif
namespace raid {
inline std::string desktopPost(const std::string& origin,const std::string& body){
    std::string out;
#ifdef _WIN32
    struct Handle{HINTERNET p;~Handle(){if(p)WinHttpCloseHandle(p);}};
    std::wstring url(origin.begin(),origin.end());
    URL_COMPONENTS parts{};parts.dwStructSize=sizeof(parts);parts.dwHostNameLength=DWORD(-1);
    if(!WinHttpCrackUrl(url.c_str(),0,0,&parts)||parts.nScheme!=INTERNET_SCHEME_HTTPS)return {};
    std::wstring host(parts.lpszHostName,parts.dwHostNameLength);
    Handle session{WinHttpOpen(L"GouzuRooms",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};
    if(!session.p)return {};
    WinHttpSetTimeouts(session.p,3500,3500,4000,5000);
    Handle connection{WinHttpConnect(session.p,host.c_str(),parts.nPort,0)};
    if(!connection.p)return {};
    Handle req{WinHttpOpenRequest(connection.p,L"POST",L"/v1/rooms",nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!req.p||!WinHttpSetOption(req.p,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy)||
       !WinHttpSendRequest(req.p,L"Content-Type: text/plain",DWORD(-1),(LPVOID)body.data(),body.size(),body.size(),0)||
       !WinHttpReceiveResponse(req.p,nullptr))return {};
    DWORD status=0,size=sizeof status;
    if(!WinHttpQueryHeaders(req.p,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr)||status!=200)return {};
    char buf[4096];DWORD n=0;
    while(WinHttpReadData(req.p,buf,sizeof buf,&n)){
        if(!n)return out;
        if(out.size()+n>30000)return {};
        out.append(buf,n);
    }
    return {};
#else
    static const auto init=curl_global_init(CURL_GLOBAL_DEFAULT);
    if(init!=CURLE_OK)return {};
    std::unique_ptr<CURL,decltype(&curl_easy_cleanup)> c(curl_easy_init(),curl_easy_cleanup);
    if(!c)return {};
    auto* h=c.get();
    auto url=origin+"/v1/rooms";
    curl_easy_setopt(h,CURLOPT_URL,url.c_str());
    if(auto* ca=std::getenv("CURL_CA_BUNDLE"))curl_easy_setopt(h,CURLOPT_CAINFO,ca);
    curl_easy_setopt(h,CURLOPT_POSTFIELDS,body.c_str());
    curl_easy_setopt(h,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(h,CURLOPT_TIMEOUT_MS,5500L);
    curl_easy_setopt(h,CURLOPT_CONNECTTIMEOUT_MS,3000L);
    curl_easy_setopt(h,CURLOPT_WRITEDATA,&out);
    curl_easy_setopt(h,CURLOPT_WRITEFUNCTION,+[](char* data,size_t n,size_t m,void* dst)->size_t{
        auto& s=*static_cast<std::string*>(dst);
        if(n*m+s.size()>30000)return 0;
        s.append(data,n*m);return n*m;
    });
    if(curl_easy_perform(h)!=CURLE_OK)return {};
    long status=0;curl_easy_getinfo(h,CURLINFO_RESPONSE_CODE,&status);
    return status==200?out:"";
#endif
}
}
