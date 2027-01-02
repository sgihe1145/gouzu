#pragma once
#include <atomic>
namespace appUpdate {
// Shared with StoryActivity on Android. Only main-menu actions start a manual check.
enum Status { Idle,Checking,Current,Downloading,Verifying,Ready,Later,LookupError,DownloadError,VerifyError,StorageError,Mirror,InvalidFeed };
inline std::atomic<int> status{Idle};
inline void (*manual)()=nullptr;
inline bool busy(int v){return v==Checking||v==Downloading||v==Verifying||v==Mirror;}
inline const char* label(int v){
    constexpr const char* text[]={"检查更新","正在检查更新…","已是最新版 · 再检查","发现新版 · 正在下载…",
        "正在校验安装包…","已下载 · 安装更新","稍后安装 · 再检查","更新源无法连接 · 重试",
        "新版下载失败 · 重试","安装包校验失败 · 重试","保存失败 · 点击重试","正在检查备用更新源…","版本信息异常 · 重试"};
    return v>=Idle&&v<=InvalidFeed?text[v]:text[0];
}
}
