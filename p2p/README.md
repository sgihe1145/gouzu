# 炼钢厂双人直连试验

从仓库根目录操作。只在 Linux x86-64 做过实测。普通游戏和 Android、Windows 构建没有启用此模式。需单独编译，不读取正式进度，静音。两名玩家各有移动、普攻、第一技能和闪避，共享生命。试战固定为两波，不开放换人、联合技、主线推进和存档。

## 编译和复测

使用 GCC 14、GNU Make、pkg-config、GTK3、Cairo、Pango、Fontconfig、libsodium 开发包及 Python 3。libjuice 采用 [v1.7.6](https://github.com/paullouisageneau/libjuice/tree/v1.7.6) 的 CMake 静态库。以下命令将外部依赖放在 .build 内。

```bash
set -e
mkdir -p .build
curl -fL https://codeload.github.com/paullouisageneau/libjuice/tar.gz/refs/tags/v1.7.6 -o .build/juice.tar.gz
echo 'eeff67ebd5c163e219d93dc1957ec0c60bf9d9e3df5fcf4e7560fdd71d4db062  .build/juice.tar.gz' | sha256sum -c -
tar xzf .build/juice.tar.gz -C .build
cmake -S .build/libjuice-1.7.6 -B .build/juice -DBUILD_SHARED_LIBS=OFF -DNO_TESTS=ON -DNO_SERVER=ON -DCMAKE_BUILD_TYPE=Release
cmake --build .build/juice -j4
make -j4 -f p2p/Makefile test \
  ICE_FLAGS="-DJUICE_STATIC -I.build/libjuice-1.7.6/include $(pkg-config --cflags libsodium)" \
  ICE_LIBS=".build/juice/libjuice.a $(pkg-config --libs libsodium)"
```

## 邀请好友

房主运行 `.build/p2p/lab --host`，操作曲以达。队友运行 `.build/p2p/lab --join`，操作李鹏宇。双方私下互发各自的连接码，粘贴对方发来的码，各自点开始直连。连接码含候选地址、临时公钥与 ICE 凭据。只与可信好友通过可靠私聊交换，退出后重开会生成新码。没有公网信令或收费服务。

WASD 或方向键移动，J 或左键普攻，U 或中键第一技能，空格或右键闪避。按 Esc 退出。

默认只收集本机地址。跨网试验时双方可在启动前设置环境变量 GOUZU_STUN 和 GOUZU_STUN_PORT，分别指定可信的 STUN 服务主机名和端口，端口默认 3478。服务会看到请求来源地址。等待约六秒仍未获得映射时回退到本地候选。没有 TURN 中继，部分网络无法连通。

## 同步范围和限制

- libjuice 负责 ICE 和 UDP，libsodium 的 crypto_box 保护游戏数据。房主每秒 60 次结算，约每秒 20 次下发战场。队友发送输入，附带前两次离散按键和最近快照编号。房主按序去重，拒绝过期输入。
- 快照分片，收到完整一帧才更新。血量、坐标按四分之一单位量化。部分粒子、伤害数字只在房主侧显示。队友尚未做本地预测，公网延迟会影响手感。
- 超过 120 毫秒没有新操作就停止沿用移动，超过 300 毫秒没有新包暂停战斗。仅测试了同一连接短时断流，切网、房主迁移、掉线重新加入未完成。
- [试验日志](../tests/network/p2p-lab.txt)中第一组使用本机直连，第二组由 nat_test.py 在回环地址模拟两端的端口受限 NAT，过滤本机候选，只交换映射候选。两组均为独立游戏进程，在第 240 帧停住，比对同步字段序列化后的摘要。输出中的 srflx=1 仅表示收到了映射候选。战斗单元测试另行验证两波共 14 名敌人。
