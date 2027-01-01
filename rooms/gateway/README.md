# Cloudflare 备用入口

gouzu-gate 通过 Service Binding 将 /health 和 /v39/party 交给 gouzu-raid。两个入口共享房间和席位，不单独维护状态。默认客户端连接会尝试切换，导入的自定义地址保持原样。两个默认入口都使用 workers.dev，共同受该域名可达性以及同一房间服务状态影响。

更新镜像只开放 /latest 和固定版本路径下的 APK、Windows 安装器与校验清单。对 GitHub 的请求使用固定主机与仓库，丢弃调用方查询参数和请求头，拒绝重定向。元数据缓存 45 秒。版本目录发布后不覆盖。

在仓库根目录运行 `node --test tests/network/gateway.mjs`。部署前确认同一账户下已有 rooms/relay 对应服务，随后在本目录用已授权的 Wrangler 运行 `wrangler deploy`。不要提交授权文件。
