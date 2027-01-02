# 狗族 v4.1 开发版 2/5 · 招式与破绽

包含阶段一。首领新增九种预备动作与攻击序列，火息、横扫、回扫、镜像交叉、雷轨、二拍追踪、二连斩、锁向突进、留空扇面。预警、判定、网络重绘共用方向数据。收招时青色标记给出短暂反击窗口，保留原破招逻辑。原有阶段主招继续使用，部分多环叠射改成固定四向、斜向扇面与错列火雨。
- 炮台固定方向往返扫射，雇佣兵锁向，重装双次格挡后盾击，狙击兵单线射击。多人预警扩展需要全员同版，未改变服务器。
- Linux 197 项 UI 通过，包括八种首领锁向与收招断言。正常伤害、35 章、8 种子、3 套配装，840 次中首次过关 838，基础档第 11 号关卡两次落败均重试通过。无寻路超时。联机 84 场固定策略模拟按任禹翰、张子牧、林力顺序各胜 28、22、19 场，每位 28 场。快照最大 1156 字节。
- 下一步给有资格接招的人专属提示，完善自身标记、回血和血包。阶段演出及高成长多人难度尚未调整，未打包。

## 测试记录

本阶段的原始 Linux 界面、剧情自测与基础 84 场模拟记录保存在 tests/combat/stage2-*。每场使用实际角色、Boss 判定和快照编解码，包含失败结果。没有进行实体设备或真实跨网验证。

## 从本阶段继续

源码以本文件和同目录的源文件为准。中间检查点沿用 v3.9.5 的安装标识，正式构建才更新版本。无需替换北京服务，房间仍使用六位数字。ZIP 包含所有工程源代码、原著资料、构建脚本和安卓构建需用的旧运行库 APK，不包含历史发行包合集、个人存档、账号、私钥或第三方开发工具。

- Linux 在安装 Makefile 列出的开发包后执行 make -j4，再执行 ./gouzu --uitest、./gouzu --selftest、make raid-story-test。网络回归使用 node --test tests/network/*.mjs。检查原有 .build 目录中的头文件依赖，切换阶段建议重新构建。
- 安卓 ARM64 依照 apk/CROSS_BUILD.md 准备 NDK r27c、SDK 34、JDK、Termux 头文件，在外部构建目录中把 builds/gouzu-v3.2/狗族-安卓.apk 解压到 old。将 BUILD_DIR 指向该目录并运行 bash apk/build_cross_linux.sh，用原授权 keystore 给 aligned.apk 签名，再用 apksigner verify 验证。自行签名无法覆盖原版。
- Windows x64 依照 windows/README.md 和 windows/build_windows.sh 准备 UCRT64 GTK、MinGW、SDL2、NSIS 和原版运行库模板。使用 windows/audio_windows.cpp 保留声音。准备好六个路径参数后执行 bash windows/build_windows.sh，检查 runtime 下没有存档，再用 makensis 编译 windows/setup.nsi。发布流程见 UPDATE.md。
