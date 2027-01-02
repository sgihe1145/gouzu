# 《狗族》4.0 开发检查点 1 / 4 · 伤害反馈

从 5cbdd0f 的正式版 v3.9.5 接续。本阶段为独立开发源码，未发布。

- 自绘切角像素数字。普通象牙白、重击橙色、暴击金色闪标、破防青色裂标、受击负号与治疗绿十字。数字先弹出再上移消失。按目标和伤害类别合并 165 毫秒内多段打击，战场最多 8 组，弹幕最后绘制。
- 修复治疗提示被文本过滤器吞掉、过量伤害显示，新增联机数字快照。新协议队员协商后开启，老版保留原包格式。密集战斗下优先危险区域，数字最多同步 6 组。
- Linux UI 177/177，剧情自测通过。原任禹翰 2–5 人 28 组战斗模拟通过，最大快照 1149 字节。尚未做本轮双端打包与实机测试。
- 下一步加入张子牧、林力战与联机天赋球，随后完善成长和小兵，最后执行双端构建与发布。

## 从本阶段继续

源码以本文件和同目录的源文件为准。中间检查点沿用 v3.9.5 的安装标识，正式构建才更新版本。无需替换北京服务，房间仍使用六位数字。ZIP 包含所有工程源代码、原著资料、构建脚本和安卓构建需用的旧运行库 APK，不包含历史发行包合集、个人存档、账号、私钥或第三方开发工具。

- Linux 在安装 Makefile 列出的开发包后执行 make -j4，再执行 ./gouzu --uitest、./gouzu --selftest、make raid-story-test。网络回归使用 node --test tests/network/*.mjs。检查原有 .build 目录中的头文件依赖，切换阶段建议重新构建。
- 安卓 ARM64 依照 apk/CROSS_BUILD.md 准备 NDK r27c、SDK 34、JDK、Termux 头文件，在外部构建目录中把 builds/gouzu-v3.2/狗族-安卓.apk 解压到 old。将 BUILD_DIR 指向该目录并运行 bash apk/build_cross_linux.sh，用原授权 keystore 给 aligned.apk 签名，再用 apksigner verify 验证。自行签名无法覆盖原版。
- Windows x64 依照 windows/README.md 和 windows/build_windows.sh 准备 UCRT64 GTK、MinGW、SDL2、NSIS 和原版运行库模板。使用 windows/audio_windows.cpp 保留声音。准备好六个路径参数后执行 bash windows/build_windows.sh，检查 runtime 下没有存档，再用 makensis 编译 windows/setup.nsi。发布流程见 UPDATE.md。
