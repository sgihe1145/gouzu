# Ubuntu 24.04 上的五人中继

本目录为一台空闲的 Ubuntu 24.04 服务器生成安装文本。服务只负责组队和转发，战斗仍由房主判定。重启房间进程会清空所有房间。安装不会改变 SSH、添加管理账户或修改云防火墙。

## 安装

1. 确认拥有固定公网 IPv4、允许该用途，云防火墙和系统防火墙允许 TCP 80、443 入站。80 用于证书申请和续期。不要公开 8789。若已有站点或占用上述端口，先人工检查，脚本按空机设计。
2. 在仓库根目录执行 `python3 rooms/relay/ubuntu/build.py "$PUBLIC_IPV4" > gouzu-install.txt`，用实际公网地址设置变量。安装内容包括仓库当前的 hub.mjs、server.mjs 和本机五人检测，ws 压缩包按锁文件中的 SHA-512 核验。检查文本后在服务器 Workbench 以有 sudo 权限的用户完整粘贴并按回车。
3. 安装会使用 Ubuntu 软件源、npm 仓库和 Python 软件源，使用 Certbot 向 Let's Encrypt 申请公开 IP 短期证书，接受其服务协议，无邮箱注册。公网地址会出现在公开证书日志。请事先核对条款和当地网络服务要求。系统包 Node 18 的兼容启动参数仅用于 Ubuntu 24.04，其他环境优先使用当前受支持的 Node LTS。
4. 依次确认 LOCAL_5P_OK、TLS_5P_OK、GOUZU_READY。本机探针经回环地址验证证书与公网 IP 匹配，实际建立五个连接并在 1P 和 5P 间往返输入及快照。单独用手机流量打开输出的 HTTPS 地址加 /health，应见 gouzu-39，再在游戏中进行网络自测、跨网入房和实战。

## 维护

- `sudo systemctl status gouzu39 nginx gouzu39-renew.timer --no-pager` 查看服务状态。房间进程使用动态用户，目录在 /opt/gouzu39。证书续期每六小时检查，成功后重载 Nginx。
- `sudo journalctl -u gouzu39 -u gouzu39-renew --no-pager -n 30` 查看报错。不要公开密钥、授权信息或完整日志。
- `sudo /opt/gouzu39/certenv/bin/certbot certificates --cert-name gouzu39` 核对证书有效期。不要删除 80 入站规则或关闭证书校验。
- `sudo node /opt/gouzu39/probe.cjs "$PUBLIC_IPV4"` 复测本地 TLS 路径。每次占用一个短时房间，避免频繁运行触发限流。
- 下线前先通知玩家。可执行 `sudo systemctl disable --now gouzu39 gouzu39-renew.timer` 停止房间与续期，移出 /etc/nginx/conf.d/gouzu39.conf，检查 nginx -t 后重载。不要直接删除整台机器上的 Nginx 或证书目录。

## 已有北京中继增加更新入口

仅适用于本项目北京 IP 和上述 Nginx 配置。完整复制本目录 updates.sh 到服务器 Workbench，包含首行 sudo 和最末的 GOUZU_INSTALL_UPDATES。脚本新建无登录权限的服务用户 gouzu-updates，添加 /updates/ 静态目录，检查并重载 Nginx，启用半小时刷新一次的 systemd 计时器。不会重启房间进程。使用本机回环和正常证书校验检查 /updates/latest。成功标志为 UPDATE_READY，若看到 UPDATE_CACHE_PENDING，查看 GitHub 可达性及定时任务日志。

- 数据源为 GitHub 最新正式发布，不含本地测试包。只有高于 v3.9.5 的正式版才会缓存两端安装包。两份都核验通过后原子替换 latest。对外下载将占用本机流量和磁盘，每个连接最高 2 MiB/s。旧包不会自动清理，定期检查磁盘。
- 使用 `sudo journalctl -u gouzu-updates -n 20 --no-pager` 检查更新，使用 `sudo systemctl start gouzu-updates.service` 手动刷新。若源长期不可达，定时刷新失败且清单超过一天时它会被移除，客户端继续换源。
- 停用时执行 `sudo systemctl disable --now gouzu-updates.timer`，移除 gouzu39.conf 中引入 gouzu-updates.inc 的那一行，运行 `sudo nginx -t && sudo systemctl reload nginx`，不要删除证书及中继配置。
