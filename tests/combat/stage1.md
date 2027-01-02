# 狗族 v4.1 开发版 1/5 · 接触与反馈

基于 v4.0.0（4020414）。保留主线、操作、配装、北京六位号和原有音乐。

- 实际命中区分普通、战技重击、暴击、终结技和连携破防。飞弹、领域带出施法等级。短时间连击优先表现较重的一次。
- 曲以达风切、才盛杰三爪、李佳铮双向刀痕、李鹏宇球压、刘浩翔重震、王鸣谦火刃、黄梓轩气流、樊宗希数据框、李昀泽火星。受击姿势在局部短暂停留，模拟与操控持续运转。
- 新增四种合成命中音。单机战斗暂停菜单可选标准、轻微或关闭震屏，跨模式沿用。联机每位玩家只为自己的命中触发镜头和新音效。全员新版协商后才读取扩展字段。
- Linux 界面 189 项、剧情自测通过。84 场基础模拟包含快照上限、断言、结算和装备隔离检查。
- 下一阶段替换通用圆弹幕，给不同首领与小兵设置可预测的锁向、追击和反击节奏。之后处理联机提示、续航、阶段过场、测试和打包。尚未发布或打包。

## 测试记录

本阶段的原始 Linux 界面、剧情自测与基础 84 场模拟记录保存在 tests/combat/stage1-*。每场使用实际角色、Boss 判定和快照编解码，包含失败结果。没有进行实体设备或真实跨网验证。

## 从本阶段继续

源码以本文件和同目录的源文件为准。中间检查点沿用 v4.0.0 的安装标识，正式构建才更新版本。无需替换北京服务，房间仍使用六位数字。ZIP 包含所有工程源代码、原著资料、构建脚本和安卓构建需用的旧运行库 APK，不包含历史发行包合集、个人存档、账号、私钥或第三方开发工具。

- Linux 在安装 Makefile 列出的开发包后执行 make -j4，再执行 ./gouzu --uitest、./gouzu --selftest、make raid-story-test。网络回归使用 node --test tests/network/*.mjs。检查原有 .build 目录中的头文件依赖，切换阶段建议重新构建。
- 安卓 ARM64 依照 apk/CROSS_BUILD.md 准备 NDK r27c、SDK 34、JDK、Termux 头文件，在外部构建目录中把 builds/gouzu-v3.2/狗族-安卓.apk 解压到 old。将 BUILD_DIR 指向该目录并运行 bash apk/build_cross_linux.sh，用原授权 keystore 给 aligned.apk 签名，再用 apksigner verify 验证。自行签名无法覆盖原版。
- Windows x64 依照 windows/README.md 和 windows/build_windows.sh 准备 UCRT64 GTK、MinGW、SDL2、NSIS 和原版运行库模板。使用 windows/audio_windows.cpp 保留声音。准备好六个路径参数后执行 bash windows/build_windows.sh，检查 runtime 下没有存档，再用 makensis 编译 windows/setup.nsi。发布流程见 UPDATE.md。
