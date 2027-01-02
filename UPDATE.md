# 发布与存档兼容

v3.4 没有更新器，需要手动覆盖安装新版。Android 保持 com.gouzu.chenxi.story，使用同一私钥，严格递增 versionCode，保留 files/save.cfg。换手机、卸载或清除应用数据后，此方式无法找回存档。Windows 在原目录覆盖安装，保留 gouzu_save.cfg。打包时禁止将测试用的存档装入运行库模板。

## v4.1.0 客户端（沿用 v3.9.5 更新流程）

- 双端先请求 GitHub 最新正式 Release。检查失败后，依次尝试北京固定 HTTPS 的 /updates/latest、GitHub 发布页的正式标签地址和原 Cloudflare 入口。Windows 还会重试系统自动代理。GitHub 页面只解析本仓库的 302 或 307 Location 标签，不跟随跳转下载。收到无效版本信息时继续换源。
- 获取清单和安装包时依次使用 GitHub Raw、北京 /updates 和 Cloudflare。第一次取得合法校验值后，后续来源的文件也必须匹配。Windows 仍需信任更新源，SHA-256 不等同于作者签名。安卓仍检查包名、版本、版本码与签名。
- 标题右下分别提示连接、版本信息、下载、校验、存储异常。原有下载后确认安装的流程保持不变。正式版比本机测试版低时不会降级。
- 北京入口需要服主单独执行[更新服务安装脚本](rooms/relay/ubuntu/updates.sh)。已有中继只提供房间和健康检查，未安装时客户端将继续尝试其他来源。旧客户端若无法连接原有更新源，需要从发布页手动下载并覆盖安装一次。

## 早期客户端

1. Windows 与 Android 正常启动后，后台读取 https://api.github.com/repos/sgihe1145/gouzu/releases/latest ，使用最新正式版的 tag_name。接受 v主版本.次版本 或 v主版本.次版本.修订号，按整数比较。
2. 对 vX.Y，从 https://raw.githubusercontent.com/sgihe1145/gouzu/packages-vX.Y/builds/vX.Y/ 读取 gouzu-vX.Y-SHA256SUMS.txt 和对应的 gouzu-vX.Y-arm64.apk 或 gouzu-vX.Y-setup.exe，大小上限 100 MiB。连接失败时可改走固定的 Cloudflare 更新入口。所有下载均要求 HTTPS，拒绝重定向。校验文件与安装包可能经同一入口获取，校验和不能代替独立的发布者签名。
3. Android 另外检查包名、签名、版本和版本码。应用内只向系统授予已验证 APK 的临时只读访问。系统可能要求允许此来源安装，取消后仍可玩当前版本。Windows 在确认后退出并用当前游戏目录启动安装器，便携版也会进入安装流程。两端仅在标题页提示，失败则离线继续，下一次启动重查。

## v3.9.2 源码的更新提示

标题页右下展示检测、下载、验证和错误状态，点击可再次检查。Android 还可再次打开已下载的安装确认框。镜像位于 rooms/gateway，使用 /latest 及 /packages-vX.Y/builds/vX.Y/ 下的固定版本文件，转发到同一个 GitHub 仓库。公开发布前需确认新版本的清单及安装文件均已上线。

旧版客户端没有这套提示或镜像逻辑。若原更新源不可达，需先手动覆盖安装一次已发布的新版，保留原存档。

## 下次发布

- 同步 apk/AndroidManifest.xml、src/render.cpp、raid/desktop_stream.h 和 windows/update.h 的版本与数字比较基准。使用已授权的原签名私钥，密钥与口令不要提交。检查新旧证书摘要一致，保存 Windows 运行库模板与存档分离。
- 以实际正式版本替换 X.Y。将两个安装包放到 packages-vX.Y 分支的 builds/vX.Y 目录。从该目录执行 `sha256sum gouzu-vX.Y-arm64.apk gouzu-vX.Y-setup.exe >gouzu-vX.Y-SHA256SUMS.txt`，如需便携、预览和精简源码也加入同一文件。保持分支路径稳定，避免覆盖旧发布文件。
- 先推送、验证包和校验文件，再创建指向主线源代码提交的 GitHub 正式 Release。客户端依赖正文之外的正式标签，不会追踪 main 或测试预发布。
- 按 README 跑两组回归。在 JDK 环境可用 `javac -d /tmp/gouzu-check apk/java/Release.java tests/ReleaseTest.java` 和 `java -cp /tmp/gouzu-check com.gouzu.chenxi.story.ReleaseTest 校验文件 APK路径` 检查版本选择和校验。
- 真机验收时检查旧存档、断网、取消更新、拒绝权限、安装成功以及重启后不再提醒。新版本下载完成时如果玩家正在战斗，应等返回标题再提示。
