#pragma once
#include <winhttp.h>
#include <wincrypt.h>
#include <shellapi.h>
#include <sstream>
#include <memory>
#include <array>
#include <vector>

namespace update35 {
struct Internet {
    HINTERNET h;
    ~Internet(){if(h)WinHttpCloseHandle(h);}
};
static constexpr auto beijing=L"39.106.220.73";
static constexpr auto gateway=L"gouzu-gate.gouzu-room-worker.workers.dev";
static std::string redirectedTag(const std::wstring& location){
    const std::wstring prefix=L"https://github.com/sgihe1145/gouzu/releases/tag/";
    if(location.compare(0,prefix.size(),prefix)!=0)return {};
    auto tag=location.substr(prefix.size());
    if(tag.size()>15||tag.find_first_not_of(L"v.0123456789")!=std::wstring::npos)return {};
    return std::string(tag.begin(),tag.end());
}
static bool fetchFile(const wchar_t* host,const std::wstring& path,std::string& out,size_t limit,DWORD proxy,bool page=false){
    out.clear();
    Internet session{WinHttpOpen(L"GouzuWindows/4.1.0",proxy,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h)return false;
    WinHttpSetTimeouts(session.h,3000,3500,4500,limit<=262144?5000:18000);
    Internet conn{WinHttpConnect(session.h,host,INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!conn.h)return false;
    Internet req{WinHttpOpenRequest(conn.h,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
    DWORD redirect=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!req.h||!WinHttpSetOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&redirect,sizeof(redirect))||
        !WinHttpSendRequest(req.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,nullptr,0,0,0)||
        !WinHttpReceiveResponse(req.h,nullptr))return false;
    DWORD status=0,len=sizeof(status);
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&status,&len,WINHTTP_NO_HEADER_INDEX))return false;
    if(page){
        if(status!=302&&status!=307)return false;
        wchar_t location[256]={};len=sizeof location;
        if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_LOCATION,WINHTTP_HEADER_NAME_BY_INDEX,
                                location,&len,WINHTTP_NO_HEADER_INDEX))return false;
        auto tag=redirectedTag(location);
        if(tag.empty())return false;
        out="{\"tag_name\":\""+tag+"\",\"draft\":false,\"prerelease\":false}";
        return true;
    }
    if(status!=200)return false;
    char buf[32768];DWORD n=0;
    while(WinHttpReadData(req.h,buf,sizeof buf,&n)){
        if(!n)return !out.empty();
        if(n>limit-out.size())return false;
        out.append(buf,n);
    }
    return false;
}
static std::string checksum(const std::string& bytes){
    HCRYPTPROV prov=0;
    HCRYPTHASH hash=0;
    BYTE value[32];DWORD count=sizeof value;
    if(!CryptAcquireContextW(&prov,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))return "";
    bool ok=CryptCreateHash(prov,CALG_SHA_256,0,0,&hash)&&
        CryptHashData(hash,reinterpret_cast<const BYTE*>(bytes.data()),DWORD(bytes.size()),0)&&
        CryptGetHashParam(hash,HP_HASHVAL,value,&count,0)&&count==32;
    if(hash)CryptDestroyHash(hash);
    CryptReleaseContext(prov,0);
    if(!ok)return "";
    std::string s;
    for(auto v:value){char token[3];snprintf(token,3,"%02x",v);s+=token;}
    return s;
}
static std::string release(const std::string& json,bool& valid){
    valid=false;
    auto p=json.find("\"tag_name\"");
    if(p==std::string::npos)return "";
    p=json.find(':',p+10);
    if(p==std::string::npos)return "";
    p=json.find('"',p+1);
    if(p==std::string::npos)return "";
    auto end=json.find('"',++p);
    if(end==std::string::npos||end-p>15)return "";
    auto tag=json.substr(p,end-p);
    if(tag.size()<4||tag[0]!='v')return "";
    std::array<int,3> numbers={};
    int part=0,digits=0;
    for(size_t i=1;i<tag.size();i++){
        char c=tag[i];
        if(c=='.'&&digits&&part<2){++part;digits=0;continue;}
        if(c<'0'||c>'9'||++digits>4)return "";
        numbers[part]=10*numbers[part]+c-'0';
    }
    valid=digits&&part;
    return valid&&numbers>std::array<int,3>{4,1,0}?tag:"";
}
static bool published(const std::string& meta){
    auto flag=[&](const std::string& key){
        auto i=meta.find(key);
        if(i==std::string::npos)return false;
        i=meta.find(':',i+key.size());
        if(i==std::string::npos)return false;
        i=meta.find_first_not_of(" \r\n\t",i+1);
        if(i==std::string::npos||meta.compare(i,5,"false")!=0)return false;
        i=meta.find_first_not_of(" \r\n\t",i+5);
        return i!=std::string::npos&&(meta[i]==','||meta[i]=='}');
    };
    return flag("\"draft\"")&&flag("\"prerelease\"");
}
struct Download {std::wstring file,version;std::string hash;};
static std::wstring installPath;
static std::string installHash;
static gboolean offer(gpointer data){
    auto& d=*static_cast<Download*>(data);
    if(g.state!=GS_TITLE || g.editMode || !gtk_widget_get_visible(g_window))return TRUE;
    // Render via the same Pango/fontconfig setup as the game, including on
    // systems where the native message-box font has no Chinese glyphs.
    std::string version(d.version.begin(),d.version.end());
    auto* dialog=gtk_dialog_new_with_buttons(("Gouzu "+version).c_str(),GTK_WINDOW(g_window),
        GTK_DIALOG_MODAL,"稍后再说",GTK_RESPONSE_CANCEL,"安装更新",GTK_RESPONSE_ACCEPT,nullptr);
    gtk_widget_set_name(dialog,"update");
    auto* style=gtk_css_provider_new();
    gtk_css_provider_load_from_data(style,
        "#update, #update box {background-color:#101c2e;}"
        "#update label {font-family:HarmonyOSHans;font-size:17px;color:#f4e7cc;}"
        "#update button {background-image:none;background-color:#20354e;padding:7px 17px;}"
        "#update button:hover {background-color:#386276;}",-1,nullptr);
    auto* screen=gtk_widget_get_screen(dialog);
    gtk_style_context_add_provider_for_screen(screen,GTK_STYLE_PROVIDER(style),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    std::string msg="狗族 "+version+" 已下载并校验。\n现在退出游戏，打开安装程序吗？\n在原目录更新会保留存档。";
    auto* text=gtk_label_new(msg.c_str());
    auto* box=gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(box),22);
    gtk_box_pack_start(GTK_BOX(box),text,TRUE,TRUE,14);
    gtk_widget_show_all(dialog);
    int response=gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    gtk_style_context_remove_provider_for_screen(screen,GTK_STYLE_PROVIDER(style));
    g_object_unref(style);
    if(response==GTK_RESPONSE_ACCEPT){
        installPath=d.file;installHash=d.hash;
        g.quitRequested=true;
    }else {DeleteFileW(d.file.c_str());appUpdate::status=appUpdate::Later;}
    return FALSE;
}
static gpointer check(gpointer){
    struct Result{
        int value=appUpdate::LookupError;
        ~Result(){appUpdate::status=value;}
    } result;
    try{
        struct Source {const wchar_t* host;const wchar_t* path;DWORD proxy;bool page=false;};
        const Source feeds[]={
            {L"api.github.com",L"/repos/sgihe1145/gouzu/releases/latest",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY},
            {beijing,L"/updates/latest",WINHTTP_ACCESS_TYPE_NO_PROXY},
            {L"github.com",L"/sgihe1145/gouzu/releases/latest",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,true},
            {gateway,L"/latest",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY},
            {L"api.github.com",L"/repos/sgihe1145/gouzu/releases/latest",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY}
        };
        std::string meta,tag,sums,exe;
        for(auto& src:feeds){
            if(&src!=feeds)appUpdate::status=appUpdate::Mirror;
            if(!fetchFile(src.host,src.path,meta,262144,src.proxy,src.page))continue;
            result.value=appUpdate::InvalidFeed;
            bool valid=false;
            tag=release(meta,valid);
            if(!valid)continue;
            if(!published(meta)){tag.clear();continue;}
            if(tag.empty()){result.value=appUpdate::Current;return nullptr;}
            break;
        }
        if(tag.empty())return nullptr;
        result.value=appUpdate::DownloadError;
        std::wstring ver(tag.begin(),tag.end());
        auto suffix=L"/packages-"+ver+L"/builds/"+ver+L"/gouzu-"+ver+L"-";
        const Source files[]={
            {L"raw.githubusercontent.com",L"/sgihe1145/gouzu",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY},
            {beijing,L"/updates",WINHTTP_ACCESS_TYPE_NO_PROXY},
            {gateway,L"",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY},
            {L"raw.githubusercontent.com",L"/sgihe1145/gouzu",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY}
        };
        std::string expected,line;
        bool verified=false;
        for(auto& src:files){
            appUpdate::status=appUpdate::Downloading;
            auto prefix=src.path+suffix;
            if(expected.empty()){
                if(!fetchFile(src.host,prefix+L"SHA256SUMS.txt",sums,16384,src.proxy))continue;
                std::istringstream list(sums);
                while(std::getline(list,line)){
                    if(!line.empty()&&line.back()=='\r')line.pop_back();
                    if(line.size()>66&&line.substr(64)=="  gouzu-"+tag+"-setup.exe"&&
                       line.substr(0,64).find_first_not_of("0123456789abcdef")==std::string::npos)
                        expected=line.substr(0,64);
                }
                if(expected.empty()){result.value=appUpdate::VerifyError;continue;}
            }
            if(!fetchFile(src.host,prefix+L"setup.exe",exe,100*1024*1024,src.proxy))continue;
            appUpdate::status=appUpdate::Verifying;
            if(checksum(exe)==expected){verified=true;break;}
            result.value=appUpdate::VerifyError;
        }
        if(!verified)return nullptr;
        result.value=appUpdate::StorageError;
        wchar_t dir[MAX_PATH]={},tmp[MAX_PATH]={};
        DWORD len=GetTempPathW(MAX_PATH,dir);
        if(!len||len>=MAX_PATH||!GetTempFileNameW(dir,L"gzu",0,tmp))return nullptr;
        std::wstring file=std::wstring(tmp)+L".exe";
        DeleteFileW(tmp);
        HANDLE h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE)return nullptr;
        DWORD written=0;
        bool success=WriteFile(h,exe.data(),DWORD(exe.size()),&written,nullptr)&&written==exe.size();
        CloseHandle(h);
        if(!success){DeleteFileW(file.c_str());return nullptr;}
        result.value=appUpdate::Ready;
        g_timeout_add_seconds_full(G_PRIORITY_DEFAULT,1,offer,new Download{file,ver,expected},
            [](gpointer p){delete static_cast<Download*>(p);});
    }catch(...){/* Offline play never depends on the update server. */}
    return nullptr;
}
static void begin(){
    int stage=appUpdate::status.load();
    if(appUpdate::busy(stage)||stage==appUpdate::Ready)return;
    appUpdate::status=appUpdate::Checking;
    g_thread_unref(g_thread_new("release-check",check,nullptr));
}
static void launch(){
    if(installPath.empty())return;
    wchar_t current[MAX_PATH];
    DWORD n=GetModuleFileNameW(nullptr,current,MAX_PATH);
    if(!n||n>=MAX_PATH)return;
    std::wstring dir=current;
    dir.resize(dir.find_last_of(L"\\/"));
    // Revalidate the file after the user prompt and deny writes until launch.
    HANDLE lock=CreateFileW(installPath.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(lock==INVALID_HANDLE_VALUE)return;
    DWORD len=GetFileSize(lock,nullptr),read=0;
    if(!len||len>100*1024*1024){CloseHandle(lock);return;}
    std::string bytes(len,0);
    if(!ReadFile(lock,bytes.data(),len,&read,nullptr)||read!=len||checksum(bytes)!=installHash){
        CloseHandle(lock);return;
    }
    std::wstring arg=L"/D="+dir;
    if(INT_PTR(ShellExecuteW(nullptr,L"open",installPath.c_str(),arg.c_str(),nullptr,SW_SHOWNORMAL))<=32)
        MessageBoxW(nullptr,L"请从 GitHub 发布页手动安装最新版。",L"无法启动安装程序",MB_ICONWARNING);
    CloseHandle(lock);
}
}
