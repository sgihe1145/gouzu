# 狗族 v3.8 房间服务

v3.8 玩家从主菜单直接建房或输入房号。公共部署使用 wrangler.public.toml，PUBLIC_DIRECT 仅启用配对，不发放中继凭证，不要在该 Worker 上设置访问口令或 TURN 密钥。部署后用 Node.js 运行 `node check-public.mjs https://你的域名` 验证自己的服务。下文为自建私密服务说明。

## v3.7 私密服务

Android ARM64 和 Windows x64 共用同一地址。只有服主需要部署一次。服务负责六位房间号、分座、交换连接信息、锁房及离房。角色操作和战斗状态通过游戏加密数据通道传输。此包没有账号、密钥或已开通的公网地址。

## 使用 Cloudflare Workers

1. 准备 Cloudflare 账号，在 Workers & Pages 中确认已启用 workers.dev 子域名。使用 Workers Free 和 SQLite 类型的 Durable Objects 即可试运行，若提示升级或绑定付费服务，先停止。房间请求和中继分开计量。
2. Windows 电脑安装 Node.js 24 LTS，解压后双击 deploy.cmd。它会使用 npm 安装锁定版本的 Wrangler，检查构建并在需要时打开官方授权页面。确认使用自己的正确账号。仅在准备发布服务时运行。命令行可依次运行 npm ci --ignore-scripts、node setup.mjs --check、npx wrangler login --scopes account:read user:read workers_scripts:write、node setup.mjs --deploy。
3. 脚本为新服务生成随机名称和私密口令，发布并测试建房、关闭房间。验证成功后将地址和口令保存到 private/connect.txt。若失败，查看控制台中对应的 Worker。再次运行时保留 private 目录才能更新同一服务。不要上传 private 文件夹或带口令的压缩包。
4. 仅向可信队友分享 connect.txt 中的一整行。各自在游戏中复制这一行，进入「联机讨伐 → 在线组队 → 导入服务地址」。每次启动需导入一次。房主创建房间，队友输入六位数字即可。版本务必相同。地址被网络屏蔽时需要使用可达的自定义 HTTPS 域名。
5. 如要停止服务，在 Cloudflare 后台删除对应 Worker 并核对资源用量。若口令泄露，先关闭服务或更新 ROOM_ACCESS。部署脚本会使用 private/access.json 中的口令，轮换时同步更新该文件。

## 网络限制

默认仅有直连和 STUN 打洞。无需把 Cloudflare 账号交给玩家。仅在明确接受中继额度和超额费用后，才在 Worker 的 Settings → Variables and Secrets 中添加两个 Secret，CF_TURN_KEY_ID 和 CF_TURN_TOKEN，分别取自 Cloudflare Realtime TURN 的 Key ID 和对应的 TURN API Token。禁止放入安装包、玩家配置或聊天中。已有密钥时，每次新入房会申请有效期一小时的临时凭证，签发失败时尝试直连。长时间游戏请重建房间。不要公开发放内测口令。

服务仅用于小范围联机测试。每个实例上限 32 个房间，单 IP 每分钟限 8 次建房、24 次新入房及 1800 次请求。每个房间最多五人。每个成员失联约 45 秒后被清理。房间仅存在 Durable Object 内存里，重启或重新部署会清空房号。已建立的游戏连接不依赖服务器转发每一帧。访问控制不能代替账号系统或费用上限。

- https://developers.cloudflare.com/workers/platform/pricing/
- https://developers.cloudflare.com/durable-objects/platform/pricing/
- https://developers.cloudflare.com/realtime/turn/faq/

## v3.8 公共大厅

v3.8 已配置默认配对地址，玩家无需部署服务或导入口令。上文部署步骤仅适用于自建私密大厅。公共大厅使用独立的 wrangler.public.toml，PUBLIC_DIRECT 为 1，只支持直连，不使用 TURN 凭证。不要为公共服务添加任何私密房间或 TURN 密钥。发布私有大厅前请将游戏默认地址改为自己的服务地址。
