# 狗族 · 剧情版 1.0

Godot 4.3 横屏剧情动作版，完整覆盖四卷 54 章主线与 42 场战斗：

1. **卷 01 · 工附晨曦**（9 章）：工附庄园雨夜旧梦、红星第七炼钢厂突围、大狗与哮之王、千刃反噬。
2. **卷 02 · 神犬之渊**（6 章）：地下深渊、风火试炼与神犬旧案。
3. **卷 03 · 光与尘之歌**（18 章）：卢布尔雅那龙桥重逢、喀斯特黑市与止水铺村雨、雨巷离垢净土、林氏光之塔与尘之塔分队突入。
4. **卷 04 · 悼亡的野心家**（21 章）：黑松庄园与法拉第铁牢、绝境夺翼 H145、冰川铁门与雷海拉锯、终战白光。

内置 54 个像素场景、48 种动态氛围特效、18 名立绘与出场角色、19 种敌方单位，按剧情自动编组战斗队伍（含单人独战与多线分队）。

## 开始游戏与离线通读本

- **Windows x64**：直接打开 [Gouzu.exe](outputs/Gouzu.exe)。工程内的 [project.godot](project.godot) 也可用 Godot 4.3 打开并按 F5 运行。
- **Android**：安装 [Gouzu.apk](outputs/Gouzu.apk)（版本 `1.0.0 / versionCode 3`，独立包名 `org.gouzu.gongfu.demo`，测试签名，支持 ARM64 / ARMv7 / x86_64，无网络或共享存储权限，与原版 C++ APK 共存）。
- **离线剧情通读本**：浏览器直接打开 [Gouzu-Story.html](outputs/Gouzu-Story.html) 即可按卷检索、通读全部 54 章对白与战斗梗概（由 [tools/export_story.py](tools/export_story.py) 生成）。
- **存档与迁移**：两端保存在各自的 `user://progress.cfg`（Windows 下位于 `%APPDATA%\GouzuDemo\progress.cfg`）。支持逐句书签、战斗起点续战与重温已通关章节不覆盖主线进度；旧 0.2 试玩版存档（`gongfu_01`）会自动迁移至正式版对应章节与成长点。

| 操作 | Windows | Android |
|---|---|---|
| 推进对白 | Enter / 空格 / 单击 | 点击画面 |
| 回看 / 自动 / 跳场 | H / V / Tab（滚轮可回看） | 对白右上角按钮 |
| 移动 | WASD 或方向键 | 左侧拖动 |
| 普攻 | 按住 J 或鼠标左键 | 按住普攻 |
| 言灵 | U / K 或鼠标右键 | 点击言灵 |
| 连携 / 追击 | I（独战时改为本人追击） | 点击连携 / 追击 |
| 绝技 | O | 点击绝技 |
| 闪避 | 空格或 Shift | 点击闪避 |
| 换人 | Q / Tab 或数字键 1、2、3 | 点击换人 |
| 养成 | G，方向键调整，空格继续 | 主菜单或首胜后点加减号 |
| 屏幕按键 / 静音 / 全屏 | B / M / F11 | — |
| 暂停 / 重试 | Esc / P，暂停后按 R 重试 | 右上角暂停或系统返回 |

每场首胜奖励 2 点，该场有过完美闪避并获胜再得 1 点，两种奖励均按稳定战斗 ID 只领一次。六项养成各有 8 级（消耗 `1/1/1/2/3/3/4/6` 点），随时可全额免费退点。

## 添加剧情

章节数据在 [story/chapters](story/chapters)，可参照 [010_gongfu.json](story/chapters/010_gongfu.json)。

1. 新建 UTF-8 编码的 JSON，提供唯一稳定的 `id`、整数 `order`、卷名 `volume`、章号 `number`、标题 `title` 与 `events` 数组。
2. Windows 用户也可把新增 JSON 放在 EXE 同级的 `chapters` 目录，重启生效；Android 放入 `story/chapters` 后重新导出。
3. 运行 `python tools/export_story.py` 可同步重新生成 [outputs/Gouzu-Story.html](outputs/Gouzu-Story.html)。

| type | 主要字段 | 效果 |
|---|---|---|
| scene | place、caption、cast（最多 4 人）、effect | 切换 54 种场景、出场立绘与 48 种氛围特效 |
| say | speaker、text | 逐字对白，自动分页并写入回看记录 |
| battle | id、label、squad、lead、spawns、boss、boost、purified | 按剧情队伍进入战斗，结算成长点 |
| heal | amount | 恢复指定正整数生命，不超过上限 |

## 工程与验证

[章节解析](story/book.gd) · [角色与敌人](story/actors.gd) · [流程与输入](game.gd) · [养成与存档迁移](progress.gd) · [战斗](combat.gd) · [界面](hud.gd) · [像素角色](art/cast.gd) · [基础场景](art/pier.gd) · [全卷场景](art/locations.gd) · [舞台与特效](art/stage.gd)

```powershell
& 'D:\Godot\Godot_v4.3-stable_win64_console.exe' --headless --path . --script res://tests/check.gd
```

测试使用临时章节与隔离存档，不改变玩家进度。工程内 `build` 为本机工具、测试及签名缓存，不随源码包分发。

正文字体为 Noto Sans SC Medium，附带 [SIL OFL 许可](fonts/OFL.txt)。Windows 主标题优先调用系统楷体。像素图形与短音效均为项目内程序化或原创素材。
