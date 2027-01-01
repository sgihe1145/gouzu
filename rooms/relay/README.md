# 狗族 v3.9 联机中继

在线组队沿用六位数字房号。服务器在一个 WebSocket 上处理组队与战斗，默认入口为 raid/endpoint.h 中的 Cloudflare Worker。建房不需要玩家安装代理，不需要账号或额外口令。Windows 用 WinHTTP，安卓用 nv-websocket-client，Linux 调试需要支持 WSS 的 libcurl。客户端始终校验证书。

## 线路与隐私

每人向同一个服务建立 WSS 连接，房主进行战斗判定，队员发输入，房主发各席位的快照。TLS 终止于服务器。服务可以看到输入和快照，没有把玩家的公网地址转给队友。服务没有落盘房间数据，重启或重新部署可能清空房间。房号只给熟人，陌生人猜中房号也可以在开战前加入。房主可移除队员。

房间与连接密钥分离。客户端断开后用内存中的 24 字节随机密钥短暂重连，服务端清理 18 秒无活动的席位。房主端在队员断流约 850 毫秒后暂停，约 12 秒未恢复则回房。退出游戏后密钥失效，暂不支持房主迁移。不同版本的快照格式不混用。手动直连使用原有加密 UDP，可能向对方提供网络地址。

## 排障

- 在「联机讨伐 → 网络自测」测试 CHECK/PONG。它检查真实 WSS 握手和响应，不创建房间。若失败，可在同一网络打开默认域名下的 /health，正常应为 gouzu-39。网页可达而自测失败时请检查代理、证书、WebSocket 升级支持及服务额度。
- 默认 workers.dev 域名有可能在部分国内网络不可达。可为 Worker 绑定玩家能访问的自有域名，或使用靠近玩家的主机运行同协议服务。所有人复制同一 HTTPS 地址，在「自定义服务」导入一次，地址不带路径、密钥或查询参数。只有手动连接或使用旧的带口令服务才走原有 P2P 逻辑。
- 若全员能进房但延迟高，观察席位毫秒数、房主帧率和客户端换网时间。WSS 基于 TCP，网络丢包时仍可能卡顿。

## 运维

在仓库根目录运行 node --test tests/network/relay39.mjs。Cloudflare 使用本目录 wrangler.toml 和 cloud.mjs，部署前核对目标账号和 Worker。保留 v3.8 的独立配对服务。中继只转发限定大小的本游戏输入与快照，限制每房五人、最多 32 房，带握手和消息速率限制。并发上限是保护值，未经 32 房并发压测。观察 Workers 与 Durable Objects 的请求、消息和时长用量。这里没有使用 Realtime TURN，不能套用 TURN 每月 1000 GB 的额度。计费见 https://developers.cloudflare.com/durable-objects/platform/pricing/ 。

可选自建版本使用 Node.js 22 以上，在本目录运行 npm ci --ignore-scripts 和 npm start。server.mjs 只监听 127.0.0.1:8789。前置 HTTPS 反代只需开放 /v39/party 的 WebSocket 升级，确保覆盖 X-Real-IP，限制握手频率并设置合适的空闲超时。所有房间需指向同一个进程。该服务可独立使用，当前默认走 Cloudflare。
