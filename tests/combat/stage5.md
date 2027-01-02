# 狗族 v4.1.0 · 锋刃回响 / 发布检查点 5

从 v4.0.0 (4020414) 继续开发，剧情、按键布局、主机模拟、三大首领、原有技能、配装和乐谱保留。建议全队使用 v4.1.0。北京中继地址及六位房间号未改，无需升级服务器。

## 本轮交付

1. [命中反馈](tests/combat/stage1.md)　九位角色的接触效果，攻击、暴击、战技、终结和连携有不同力度。只停受击动作，输入继续采样。单机战斗暂停菜单可切换标准、轻微和关闭震屏，联机沿用。联机的命中镜头跟随本人。
2. [攻击与反击](tests/combat/stage2.md)　共用的锁向、分段追击、交叉、横扫和往返弹道。重装格挡后反击，炮台扫射，狙击锁线。收招短时间开放追击。
3. [战场识别与救援](tests/combat/stage3.md)　金色头标、方向环、连携接招资格提示与倒计时。完美闪避恢复增加，血包限一个，规避危险和阻挡，房主判定拾取。血包刷新时检查危险，之后仍可能受攻击。
4. [动态难度与过场](tests/combat/stage4.md)　双人到五人按阵容和培养进度调整。任禹翰三段转换、张子牧和林力各一段。引擎实时演出以房主帧数为准，断线暂停。102 帧后按阶段恢复一次，倒地角色仍要队友救援。
5. 安卓 ARM64 包沿用原包名与签名，版本码 37。保留应用直接更新，不要卸载。Windows x64 用完整 NSIS 安装程序覆盖原目录，建议先备份 gouzu_save.cfg。未做 Windows 代码签名。附便携包，使用不同目录时需复制存档。旧客户端无法拉取更新时，可手动覆盖安装。

## 验收与复现

- Linux 界面 197 项通过。剧情自测通过。剧情另用 tools/balance_sweep.cpp 的 --retry 及 --skill 或 --guard，在正常倍率下用八个种子跑 35 关。840 次中 838 次首过，基础路线关卡索引 11 两次落败均重试通过，见 stage5-*.csv 及 stage5-retry.txt。
- make raid-story-test 生成 .build/check-story。参数 base、mid、high、high-passive 各 84 场。完整操作分别胜 74、83、84 场，满配禁用闪避和连携胜 1 场。rosters 轮换 112 种不同队伍，三位首领共 335 胜 1 负。duo-seeds 针对这次落败的王鸣谦与樊宗希，用 1–32 的种子对林力复试，胜 31 场。见 stage4-*.txt 和 stage5-duos.txt。这些是固定策略测试，无法推算玩家胜率。high 为各数值取上限的压力测试。
- stage5-loopback.txt 记录同一台 Linux 机器上五个客户端实例、独立 TLS 连接和本地中继。三位首领各测基础与成长阵容。GOUZU_TEST_HUNT 取 0、1、2，GOUZU_CUT_TEST=1，第二轮加 GOUZU_LOADOUT=1。转场时中断 3P，接回后再断开房主，保留进程与房间号。六次均接回，最终帧和奖励一致，其中一场团灭、五场获胜。房主退出进程、离开房间或超过断线宽限期无法迁移主机。
- 11 项网络回归、2 项更新缓存测试通过。JVM 使用安卓侧 WebSocket 库与本地证书握手并收到 PONG。音乐回归覆盖 35 关、191 个剧情节点、28 段音乐和 17 种音效，检查了三段首领配乐的转场音量与恢复。未改写原曲。
- Android APK 的 zipalign、归档、v2/v3 签名、历史签名一致性和更新校验测试通过。Windows 完整安装包在 Wine 静默覆盖安装，旧存档逐字节一致，安装后的游戏通过 200 项界面测试、剧情自测及平衡自测。便携版 105 个文件，解压校验通过。

## 下一步与限制

尚未在实体 Android 或原生 Windows 上试玩。未做手机蜂窝网络与 PC 实际跨网、北京线上中继、不同延迟下的帧率与音画感受、设备系统更新弹窗与真实覆盖安装回归。下一步建议两端安装本版，互换房主验证六位号进房，重点观察五人同时大招时的辨识度、掉帧、血包路径、过场断网接回和旧档读取。更新缓存沿用原有配置，本轮未对远程服务器执行任何操作。

## 测试记录

本阶段的原始 Linux 界面、剧情自测与基础 84 场模拟记录保存在 tests/combat/stage5-*。每场使用实际角色、Boss 判定和快照编解码，包含失败结果。没有进行实体设备或真实跨网验证。

## 从本阶段继续

源码以本文件和同目录的源文件为准。正式安装标识为 v4.1.0，Android 版本号为 37。无需替换北京服务，房间仍使用六位数字。ZIP 包含所有工程源代码、原著资料、构建脚本和安卓构建需用的旧运行库 APK，不包含历史发行包合集、个人存档、账号、私钥或第三方开发工具。

- Linux 在安装 Makefile 列出的开发包后执行 make -j4，再执行 ./gouzu --uitest、./gouzu --selftest、make raid-story-test。网络回归使用 node --test tests/network/*.mjs。检查原有 .build 目录中的头文件依赖，切换阶段建议重新构建。
- 安卓 ARM64 依照 apk/CROSS_BUILD.md 准备 NDK r27c、SDK 34、JDK、Termux 头文件，在外部构建目录中把 builds/gouzu-v3.2/狗族-安卓.apk 解压到 old。将 BUILD_DIR 指向该目录并运行 bash apk/build_cross_linux.sh，用原授权 keystore 给 aligned.apk 签名，再用 apksigner verify 验证。自行签名无法覆盖原版。
- Windows x64 依照 windows/README.md 和 windows/build_windows.sh 准备 UCRT64 GTK、MinGW、SDL2、NSIS 和原版运行库模板。使用 windows/audio_windows.cpp 保留声音。准备好六个路径参数后执行 bash windows/build_windows.sh，检查 runtime 下没有存档，再用 makensis 编译 windows/setup.nsi。发布流程见 UPDATE.md。
