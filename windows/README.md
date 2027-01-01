# Windows 有声版构建

使用 `audio_windows.cpp` 代替 Linux 的 `src/audio.cpp` 或原无声 Windows 占位后端；仅更换为 WinMM waveOut 输出，原音效/配乐合成器不变。主程序与 Android 使用同一套游戏和 HUD 源码。

构建工具：LLVM-MinGW UCRT 20261215 (Ubuntu 22.04 x86-64 交叉工具链，https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215)，MSYS2 UCRT64 GTK3 等开发包（https://repo.msys2.org/mingw/ucrt64/），NSIS 3.11（https://nsis.sourceforge.io/）。依赖包精确 SHA256 记录于 `toolchain-sha256.txt`，运行库模板为用户仓库旧 Windows 包 https://github.com/sgihe1145/gouzu/releases/download/v3.1/gouzu-windows-x64.zip。本源包不包含第三方 SDK、字体或编译器二进制。

第六个参数使用 [SDL2 MinGW 开发包](https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.tar.gz) 解压后的根目录，含 LICENSE.txt 和 x86_64-w64-mingw32 子目录。

Linux 下将 MSYS2 开发包解压到共同 UCRT64 路径后：
```sh
windows/build_windows.sh /path/to/build /path/to/llvm-mingw /path/to/ucrt64 /path/to/old.zip /path/to/makensis /path/to/SDL2-2.32.10
```
NSIS 未系统安装时须设置 `NSISDIR` 为其 share/nsis。生成便携 ZIP、安装器 EXE，均保留原 Windows 启动方式。安装器沿用上一版安装/存档目录，卸载不会主动删除存档。

## v3.8 GNU MinGW-w64 构建补充

本次 Windows 发行包使用 x86_64-w64-mingw32-g++-posix。GNU 工具链静态链接 C++ 运行库时，需确保同一个程序内的互斥锁与条件变量由同一份 winpthread 实现。部分静态链接会在联机线程等待时崩溃。将下列参数放在目标文件和其他库之后，取代局部的 -Bstatic -lwinpthread -Bdynamic 组合。

```sh
-static-libgcc -static-libstdc++ -Wl,--whole-archive "$(x86_64-w64-mingw32-g++-posix -print-file-name=libwinpthread.a)" -Wl,--no-whole-archive
```

用 `x86_64-w64-mingw32-objdump -p gouzu.exe` 检查程序不再直接导入 libwinpthread-1.dll。保留 GTK 等第三方依赖所需的 DLL。上述参数只适用于 GNU POSIX 工具链。发布前从安装后的主菜单实际创建房间并检查进入集结页，单独运行 UI 测试无法覆盖这一步。
