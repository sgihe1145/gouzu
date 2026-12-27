# Windows 有声版构建

使用 `audio_windows.cpp` 代替 Linux 的 `src/audio.cpp` 或原无声 Windows 占位后端；仅更换为 WinMM waveOut 输出，原音效/配乐合成器不变。主程序与 Android 使用同一套游戏和 HUD 源码。

构建工具：LLVM-MinGW UCRT 20261215 (Ubuntu 22.04 x86-64 交叉工具链，https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215)，MSYS2 UCRT64 GTK3 等开发包（https://repo.msys2.org/mingw/ucrt64/），NSIS 3.11（https://nsis.sourceforge.io/）。依赖包精确 SHA256 记录于 `toolchain-sha256.txt`，运行库模板为用户仓库旧 Windows 包 https://github.com/sgihe1145/gouzu/releases/download/v3.1/gouzu-windows-x64.zip。本源包不包含第三方 SDK、字体或编译器二进制。

Linux 下将 MSYS2 开发包解压到共同 UCRT64 路径后：
```sh
windows/build_windows.sh /path/to/build /path/to/llvm-mingw /path/to/ucrt64 /path/to/old.zip /path/to/makensis
```
NSIS 未系统安装时须设置 `NSISDIR` 为其 share/nsis。生成便携 ZIP、安装器 EXE，均保留原 Windows 启动方式。安装器沿用上一版安装/存档目录，卸载不会主动删除存档。
