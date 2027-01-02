# 《狗族》4.0 开发检查点 2 / 4 · 三场联机讨伐

包含第一阶段像素数字和本阶段全部源码。仍处于开发版，未替换公开版。

- 复用任禹翰四阶段、张子牧溶洞与冰川、林力因陀罗与雷海。镜瞳读招、冰雾绝缘与断线、替代阵容解法写在 raid/README.md。保留六位号，新增左上切首领、左下切天赋路线。保留剧情战斗 HUD。
- 玩家各自携带饰品、天赋与角色天赋球，胜利后本机保存参战英雄奖励，倒地仍有奖励。额外验证了回房补发、重复快照去重、落败无奖励及读档。结算前彻底退出房间没有云端补发。
- Linux UI 178/178，剧情自测通过。tests/growth/stage2-*.txt 包含 336 场 2–5 人模拟。按任禹翰、张子牧、林力顺序，各 28 组。基础胜 28/24/17，中期 28/26/23，高成长 28/28/24，高成长禁闪避和连携 18/19/9。林力双人基础胜率从首轮 1/7 改到 3/7。峰值快照 1156 字节，输入仍是 22 字节。模拟使用固定策略，不能代表真人。
- 尚需完善单机与联机成长联动、小兵动作和敌人组合、后期无需闪避也能取胜的情况。之后再测双端、打包和发布。目前没有真机或公网验证。
- 本机 TLS/WSS 五端张子牧战验证 3P 和 1P 断线后恢复，五端第 9220 帧一致战败，未误发奖励。

## 从本阶段继续

源码以本文件和同目录的源文件为准。中间检查点沿用 v3.9.5 的安装标识，正式构建才更新版本。无需替换北京服务，房间仍使用六位数字。ZIP 包含所有工程源代码、原著资料、构建脚本和安卓构建需用的旧运行库 APK，不包含历史发行包合集、个人存档、账号、私钥或第三方开发工具。

- Linux 在安装 Makefile 列出的开发包后执行 make -j4，再执行 ./gouzu --uitest、./gouzu --selftest、make raid-story-test。网络回归使用 node --test tests/network/*.mjs。检查原有 .build 目录中的头文件依赖，切换阶段建议重新构建。
- 安卓 ARM64 依照 apk/CROSS_BUILD.md 准备 NDK r27c、SDK 34、JDK、Termux 头文件，在外部构建目录中把 builds/gouzu-v3.2/狗族-安卓.apk 解压到 old。将 BUILD_DIR 指向该目录并运行 bash apk/build_cross_linux.sh，用原授权 keystore 给 aligned.apk 签名，再用 apksigner verify 验证。自行签名无法覆盖原版。
- Windows x64 依照 windows/README.md 和 windows/build_windows.sh 准备 UCRT64 GTK、MinGW、SDL2、NSIS 和原版运行库模板。使用 windows/audio_windows.cpp 保留声音。准备好六个路径参数后执行 bash windows/build_windows.sh，检查 runtime 下没有存档，再用 makensis 编译 windows/setup.nsi。发布流程见 UPDATE.md。
