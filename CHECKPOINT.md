# 狗族 v4.1 开发检查点 3 / 5

- 房主以实际动作判定完美闪避。红判成功按队伍人数回复，普通弹道精准闪避另有受限的小额恢复。新增单个限时血包，依次筛选敌人、攻击路径、障碍和可达路径，短暂落地后才可拾取。同帧优先给残血队员，满血和倒地不消耗。下一次刷新有间隔。
- 队友发起连携时显示起手人，有资格的接招玩家才看到绑定键、剩余时间并听到短音。自身有脚环、头标及席号，原有特效和按键保留。
- Linux 界面 197 项通过，剧情自测通过。基础队伍 84 场同步模拟胜 81，分 Boss 为 28、27、26。覆盖拾取、重复与过期快照、旧协议和胜利奖励。修复一处剩余时间量化到零时丢失快照的问题。此前文档中间安装标识应为 v4.0.0，已更正。
- 下一步为队伍难度、转场、回血去重和五客户端重连，再构建正式包。建议所有人使用相同版本以获得完整新功能。

## 测试记录

本阶段的原始 Linux 界面、剧情自测与基础 84 场模拟记录保存在 tests/combat/stage3-*。每场使用实际角色、Boss 判定和快照编解码，包含失败结果。没有进行实体设备或真实跨网验证。

## 从本阶段继续

源码以本文件和同目录的源文件为准。中间检查点沿用 v4.0.0 的安装标识，正式构建才更新版本。无需替换北京服务，房间仍使用六位数字。ZIP 包含所有工程源代码、原著资料、构建脚本和安卓构建需用的旧运行库 APK，不包含历史发行包合集、个人存档、账号、私钥或第三方开发工具。

- Linux 在安装 Makefile 列出的开发包后执行 make -j4，再执行 ./gouzu --uitest、./gouzu --selftest、make raid-story-test。网络回归使用 node --test tests/network/*.mjs。检查原有 .build 目录中的头文件依赖，切换阶段建议重新构建。
- 安卓 ARM64 依照 apk/CROSS_BUILD.md 准备 NDK r27c、SDK 34、JDK、Termux 头文件，在外部构建目录中把 builds/gouzu-v3.2/狗族-安卓.apk 解压到 old。将 BUILD_DIR 指向该目录并运行 bash apk/build_cross_linux.sh，用原授权 keystore 给 aligned.apk 签名，再用 apksigner verify 验证。自行签名无法覆盖原版。
- Windows x64 依照 windows/README.md 和 windows/build_windows.sh 准备 UCRT64 GTK、MinGW、SDL2、NSIS 和原版运行库模板。使用 windows/audio_windows.cpp 保留声音。准备好六个路径参数后执行 bash windows/build_windows.sh，检查 runtime 下没有存档，再用 makensis 编译 windows/setup.nsi。发布流程见 UPDATE.md。
