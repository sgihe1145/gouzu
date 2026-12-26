# 狗族 · 工附晨曦

Godot 4.3 横屏试玩版。主线取材自本机《狗族：工附晨曦》第一至三章，结束在地下中转大厅的青铜门前。对白经过压缩和改写。原著中由多人同时完成的任务，在游戏里由三人小队切换操作。机枪和死侍的数量服务于关卡节奏。

## 开始游戏

- Windows x64 直接打开 [Gouzu.exe](outputs/Gouzu.exe)。工程内的 [project.godot](project.godot) 可用 Godot 4.3 打开并按 F5。
- Android 使用 [Gouzu.apk](outputs/Gouzu.apk)，独立包名为 `org.gouzu.gongfu.demo`，测试签名。支持 ARM64、ARMv7 和 x86_64。没有网络或共享存储权限。
- 两端分别保存在各自的 `user://progress.cfg`。Windows 下位于 `%APPDATA%\GouzuDemo\progress.cfg`。保留章节完成状态、已领奖记录和加点，不保留战斗中途的位置与血量。

| 操作 | Windows | Android |
|---|---|---|
| 推进对白 | Enter 或单击 | 点击画面 |
| 移动 | WASD 或方向键 | 左侧拖动 |
| 普攻 | 按住 J 或鼠标左键 | 按住普攻 |
| 言灵 | U 或鼠标右键 | 点击言灵 |
| 闪避 | 空格或 Shift | 点击闪避 |
| 换人 | Q 或数字键 1、2、3 | 点击换人 |
| 养成 | G，方向键调整，空格继续 | 标题页或首胜后点加减号 |
| 暂停 | Esc | 右上角暂停或系统返回 |
| 重试 | 暂停后按 R | 暂停后点重试本波 |

三人共享生命，言灵单独冷却。才盛杰用刹那突进，李鹏宇的审判覆盖扇形区域，曲以达的镰鼬标记范围内的敌人并拖慢其动作。抓住敌人预警变金或弹道接近的时机闪避，可触发半秒慢放、恢复约 12% 生命并向周围反击。

每场首胜奖励 2 点。该场有过完美闪避并获胜，再得 1 点。两种奖励分别只领一次，重玩能补领遗漏的挑战奖励。四场最多 12 点，六个方向各有三级，随时可免费退点。养成数值和角色能力是本次试玩的玩法设计。

## 添加剧情

章节数据在 [story/chapters](story/chapters)，可参照 [第一篇](story/chapters/010_gongfu.json)。

1. 新建 UTF-8 编码的 JSON，使用唯一、稳定的 `id` 和整数 `order`。游戏按 `order` 从小到大读取，章节标题为 `title`。后续章节请从 20 开始排。
2. 把事件放进 `events` 数组。每场战斗的 `id` 在本章内唯一，发布后应当保留，以便旧存档识别。战斗胜利条件为本场全部敌人被击败。最后一个事件完成即结算，自动解锁下一篇。
3. Windows 用户也可把新增的 JSON 放在 EXE 同级的 `chapters` 目录，重启后生效。内置章已经打包，无需重复复制。Android 更新时把新增文件放入工程的 `story/chapters` 并重新导出。两端使用同一份数据。
4. 错误信息会显示文件名与出错的事件序号。重名、重复出生点以及未知事件会被拦截。新增场景画面和新敌人仍需在渲染及战斗脚本里实现。

| type | 其他字段 | 效果 |
|---|---|---|
| scene | place、caption | 切换背景及地点标题 |
| say | speaker、text | 逐字对白，长句自动分页 |
| battle | id、label、spawns | 进入战斗，结束后结算本场成长点 |
| heal | amount | 恢复指定正整数生命，不超过上限 |

可用场景有 `ruins`、`rhine`、`club`、`mill`、`valve`、`judgement`、`hall`。每个出生项使用 `kind` 和 `at`。敌人类型有 `guard`、`sniper`、`shade`、`turret`。位置有 `west`、`east`、`north`、`south`、`far_left`、`far_right`、`near_left`、`near_right`。单场最多 8 个不同位置。

```json
{
  "id": "example_02",
  "order": 20,
  "title": "测试章",
  "events": [
    {"type":"scene","place":"hall","caption":"测试区域"},
    {"type":"say","speaker":"旁白","text":"在此编写对白。"},
    {"type":"battle","id":"practice","label":"击退敌人","spawns":[{"kind":"shade","at":"east"}]},
    {"type":"heal","amount":20}
  ]
}
```

## 工程与验证

[章节读取](story/book.gd) · [流程与输入](game.gd) · [养成存档](progress.gd) · [战斗](combat.gd) · [界面](hud.gd) · [像素人物](art/cast.gd) · [场景](art/pier.gd) · [特效](art/stage.gd)

```powershell
& 'D:\Godot\Godot_v4.3-stable_win64_console.exe' --headless --path . --script res://tests/check.gd
```

测试使用临时章节与隔离存档，不改变玩家进度。重新导出时使用 Godot 4.3 的 Windows 和 Android 模板。Android 预设输出未签名包，需对齐并沿用本机 Demo 签名，才能覆盖安装。工程内 `build` 为本机工具、测试及签名数据，不应分发。

正文字体是 Noto Sans SC Medium，附带 [SIL OFL 许可](fonts/OFL.txt)。Windows 主标题优先调用系统楷体。像素图形由项目脚本生成，四段短音效来自本次生成的原创音效素材。
