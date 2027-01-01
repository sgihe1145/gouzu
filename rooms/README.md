# v3.9 默认使用 [Cloudflare WSS 中继](relay/README.md)

下方内容适用于旧版房间服务和带访问口令的自建直连服务。

# 狗族 · 六位房间号服务

v3.8 已内置公共服务。公共 Worker 同时最多允许 32 个房间，下文的自建 Python 版本另有上限。房主分享一个六位房间号，其他人各输入一次。服务自动分配 2P 到 5P，交换网络地址和连接所需的公钥，战斗由房主判定。默认尝试 P2P 直连，可以在服务端开启临时 TURN 凭证。旧安装包无法使用这个入口。

## 先选方案

| 方案 | 游戏数据走哪里 | 适合场景 | 主要代价 |
|---|---|---|---|
| 局域网或手动直连 | 玩家之间 | 同一地点、开发测试 | 同一网络较方便，异地连接受限，手动方式需交换码 |
| 六位房号 + 直连 | 房间服务仅做配对，战斗直连房主 | 少量熟人先试用 | 需要可访问的 HTTPS 地址，部分 NAT 打洞失败 |
| 六位房号 + 直连优先 + TURN | 直连失败的链路经中继到房主 | 推荐的异地联机方案 | 按中继出站流量付费，仍依赖房主网络 |
| 全程经中继 | 全部战斗流量经过节点 | 希望统一线路或隐藏玩家地址 | 费用更高，距离远时延迟大。当前客户端没有强制中继开关 |
| 独立战斗服务器 | 服务器计算并同步战斗 | 公开匹配、反作弊、降低房主掉线影响 | 需要把战斗模拟移到服务器，重做同步和匹配，尚未实现 |

房间号只解决玩家怎么找到彼此。TURN 解决部分网络无法直连的问题。两者均不接管房主的战斗模拟。当前 TURN 走 UDP，完全禁用 UDP 的网络仍可能失败。加入房间会让房主和队员互相获知网络地址，六位房号仅发给可信好友。

## 建议的购买顺序

1. 有能运行 Docker 的 Linux 云主机和域名就先复用。没有时先按月买一台带公网 IPv4 的轻量 Linux 主机，1 核 1 GB 起步，2 GB 更宽裕。仅做房间服务可先按 30 至 60 元人民币一个月预留，域名、税、流量超额单算。该数字是试运行预算。选地区时以实际玩家网络为准。中国内地节点请确认当地备案和运营要求。
2. 暂时不买数据库、高配游戏服或多年套餐。服务器只要能跑 Docker Compose，入站允许 TCP 80 和 443。已有服务占用这两个端口时使用已有反代接入。先让不同宽带和手机流量各试几局，记录建房成功、进入战斗耗时、队员看到的直连或中继状态、卡顿和掉线。
3. 频繁出现有房号却进不去时启用 TURN。托管 TURN 省运维，自建 coturn 便于选地区。中继选址比房间服务选址更影响战斗延迟。先试能否稳定收发再买大带宽。只靠数据库或更贵的配对服务器无法改善战斗丢包。
4. 当前满员最大明文快照 373 字节，带加密约 413 字节。按每秒约 20 份快照、30 份输入、四条全中继链路粗估，游戏载荷约 0.15 GB/满房小时。协议头、双端中继、分配保活、重传和计量口径会改变结果。可先按 0.2 至 0.4 GB/满房小时估算，100 个满房小时约 20 至 40 GB。仅一位队友中继时，粗略按四分之一计算。实际以服务商出站账单为准。

### 价格来源

- [阿里云轻量应用服务器计费示例](https://help.aliyun.com/zh/simple-application-server/product-overview/billable-items)中的 34 元/月为示例，购买前看所选地区的实际套餐和续费价。
- [DigitalOcean 基础云主机](https://www.digitalocean.com/pricing/droplets)列出 1 vCPU、1 GiB 内存、1,000 GiB 传输的 6 美元/月档。仅作海外参考。
- [Cloudflare Realtime 价格](https://developers.cloudflare.com/realtime/pricing/)列出 SFU 和 TURN 每月合计前 1,000 GB 出站免费，超出部分 0.05 美元/GB。超出 100 GB 对应 5 美元。免费额度、可用区域、开户和账单以实际账号为准，不能据此保证特定运营商的延迟。

## 部署

需要 Docker Engine、Docker Compose v2 和解析到主机的域名。在服务目录操作。

```sh
cp .env.example .env
chmod 600 .env
# 编辑 .env 中的 ROOM_DOMAIN，例如 rooms.your-domain.cn，不带协议和路径
docker compose up -d --build
docker compose ps
curl -fsS https://rooms.your-domain.cn/health
```

健康检查预期返回 ok。Caddy 对真实域名自动申请 HTTPS 证书，Gunicorn 只在同一网络命名空间的回环地址监听。启动中出现短暂 502 时等到服务 healthy 再测。若服务器构建时访问 PyPI 不便，可提前在另一台电脑下载 requirements.txt 中指定的通用 wheel 并放在本目录，构建脚本会校验哈希并优先使用该文件。服务器无需安装整款游戏。

```sh
python3 -m pip download --only-binary=:all: --require-hashes -r requirements.txt -d .
```

- 内存房间必须运行一个 worker，8 个线程共享房间。不要直接增加 worker 或多实例。没有持久数据库，重启服务会丢失房号。已有 P2P 对局不依赖服务逐帧运行。服务没有房主迁移功能。
- 默认最多 200 个房间，这是保护上限，尚未做 200 房容量压测。单 IP 每分钟最多 24 次入房或建房尝试，其中建房最多 8 次。服务在请求时清理超过 45 秒没有心跳的成员。房主离开或超时会清房。
- 关闭服务用 `docker compose down`，保留证书卷。避免把 .env、请求正文、临时凭证、房间号或玩家地址写进日志或提交到仓库。
- 配置更改后执行 `docker compose up -d --build`。维护前通知玩家，原房号可能失效。

## 让玩家只输房间号

在游戏源码 raid/endpoint.h 的 GOUZU_ROOMS_DEFAULT 中填入正式 HTTPS 地址，例如 `https://rooms.your-domain.cn`，然后重新构建游戏。不要填 /v1/rooms，客户端会自动附加。发布后普通玩家只需要房号。当前源码没有预填任何外部服务地址。

内测期间无需重编译就能切换服务。用户复制 HTTPS 地址后，在「联机讨伐 → 导入服务地址」点一次即可，本次运行有效。桌面版也可用环境变量 GOUZU_ROOMS 指定地址。只有 Linux 开发环境允许 http://127.0.0.1:8765。上公网必须使用 HTTPS。

## 中继凭证

默认关闭。启用任一中继时，设置不少于 16 个字符的随机 ROOM_ACCESS，不能包含空格。仅发给可信的内测成员。玩家在每次启动后导入一次 `https://域名 内测口令`，之后只输房号。不要把口令硬编码进公开安装包。公开发行前应换成账户或设备鉴权，配合用量告警和费用限制。房间访问口令与中继主密钥是两种不同的凭证。

- Cloudflare 托管中继可按[官方凭证文档](https://developers.cloudflare.com/realtime/turn/generate-credentials/)创建 TURN Key，把 CF_TURN_KEY_ID 和 CF_TURN_TOKEN 只填入服务器的 .env。临时凭证服务不可用时本次退回直连。
- 已有 coturn 时，在服务器 .env 填 TURN_HOST、TURN_PORT、TURN_SECRET，对应启用 use-auth-secret 的服务。需要另行配置公网地址、UDP 监听和分配端口范围、防止访问内网、配额与限速。本套部署不包含 coturn 守护进程。
- 二选一。服务签发有效期一小时的临时凭证，长时间停留或多轮战斗后可能需要重建房间。多人商业中继、小时级续期和真实网络切换仍待实测。

## 验证

```sh
python3 -B test_service.py
python3 -B check.py https://rooms.your-domain.cn
```

第二条会在你部署的服务中创建一个短暂的测试房间并清理，若启用私密服务，应先在本地环境设置 ROOM_ACCESS，避免把口令写进命令历史。若启用计费中继，测试会申请临时凭证。使用私有测试证书时可将对应 CA 文件作为第二个参数。只做本机开发时，可用 `ROOM_STUN="" python3 -B service.py` 启动回环测试服务，勿将开发服务器直接暴露到公网。

## Cloudflare 线路实验

从源码根目录运行。以下三种测试的结论不同。

1. 无需密钥的网络检查。用 Python 3 在玩家网络运行 `python3 rooms/turn_check.py`。脚本只向官方地址发 IPv4 UDP 请求，不显示玩家 IP。STUN 返回映射说明服务器响应了请求。TURN 返回 401 质询说明该端口可达，尚未认证，也没有测试转发。三项全通过时退出码为 0。没有响应时还需检查网络和 DNS。Cloudflare 对大陆用户使用境外节点。
2. Linux 本地联机实验。按项目说明安装编译依赖后运行以下命令。除下载编译依赖和标明的公网 STUN 测试外，不需要访问 Cloudflare。

```sh
python3 -B -m unittest discover -s rooms -v
make turn-trial
.build/turn-trial local       # 五人，回环 TURN，战斗 30 秒
.build/turn-trial local-full  # 同上，直到五人收到相同结算
.build/turn-trial stun        # 游戏网络库连接公网 STUN，三次
```

3. Cloudflare 真中继。会消耗账号额度。仅在可信 Linux 测试机上配置 `CF_TURN_KEY_ID` 和 `CF_TURN_TOKEN` 环境变量，后者使用 TURN Key 对应的 API Token。不要把它们发到聊天、放在客户端或提交到仓库。禁用其他提供商的 TURN_SECRET。先检查账号剩余额度。编译上面的测试程序后按需运行其中一条。

```sh
python3 -B rooms/turn_check.py --live
python3 -B rooms/turn_check.py --live --port 443
```

脚本调用房间服务同一套签发代码，申请五份有效期 300 秒的临时凭证，通过标准输入交给测试进程。未启动房间服务器。测试只允许指定中继端口，若无法确认四条连接均经中继，直接报错。v3.7 游戏在收到 turn.cloudflare.com 的 3478 临时配置时同时尝试 UDP 3478 和 443，仍优先直连。两端口均可用时可能占用两份中继分配。游戏内的网络自测只检查 STUN 映射。当前客户端没有 TCP 或 TLS 中继。

`downlink_bytes` 是战斗期间所有客户端从中继端口收到的 UDP 载荷合计，包括 TURN 封装，不含 IP 和 UDP 头。它与 `encrypted_bytes` 的统计范围重叠，不能相加。外推适合估算预算，用量以 Cloudflare 账单为准。同机跑公网中继也不能替代异地宽带、移动网络和双端实机测试。见[实验记录](../tests/network/cloudflare.txt)。

## Cloudflare Workers 版本

v3.7 也可使用 [Workers 与 Durable Objects 房间服务](worker/README.md)，无需自备虚拟机。两种部署方式使用相同客户端协议。见[五人双端测试](../tests/network/mixed-v3.7.txt)。
