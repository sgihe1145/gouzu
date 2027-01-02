# 狗族 v4.0.0 验收记录

- Linux UI 187 项通过，剧情自测通过。配装与首领结果及复现方式见 tests/growth。
- Android 4.0.0，版本码 36。com.gouzu.chenxi.story。原签名证书核对一致，apksigner v2/v3、zipalign、ZIP 完整性及 Java 版本排序、实际 APK 哈希检查通过。原生音频链接 libaaudio.so。
- Windows x64 NSIS 在 Wine 中覆盖安装，原存档逐字节未变，安装后 UI 190 项和剧情自测通过。保留 WinMM waveOutOpen、SDL2、字体及依赖。Windows 未做 Authenticode 签名。
- 房间服务与更新相关 Node 测试 11/11，更新缓存 Python 2/2。未更改北京服务或其配置。
- 本机五客户端使用 TLS/WSS 测试中继，主动断开队员和房主。下列 result 1 表示胜利，各客户端各自核验一次奖励。2 表示战败，均未发奖励。张子牧数据来自阶段二，任禹翰为阶段三，林力为最终逻辑。仅本机模拟网络中断。
- 未在实体手机和 Windows 电脑上验证安装、跨平台互联、音频播放、自动提示更新和真实跨网时延。未测试阿里云当前公网路由，也未部署北京更新缓存。

## hunt 0

    PASS five seats, locked battle
    PASS recovered 3P after 3891 ms at frame 232
    PASS recovered 1P after 3910 ms at frame 299
    PASS same final frame 10345 result 1 staggers 8 elapsed 178824 ms

## hunt 1

    PASS five seats, locked battle
    PASS recovered 3P after 3879 ms at frame 232
    PASS recovered 1P after 3875 ms at frame 297
    PASS same final frame 9220 result 2 staggers 5 elapsed 160169 ms

## hunt 2

    PASS five seats, locked battle
    PASS recovered 3P after 3901 ms at frame 234
    PASS recovered 1P after 3879 ms at frame 301
    PASS same final frame 11085 result 2 staggers 5 elapsed 191198 ms

## 双端产物 SHA-256

    c7ec222da27636ea1fc15888004cfebd0d7da9bfaa29f990204aeb8224485281  gouzu-v4.0.0-arm64.apk
    b5fdcfb26b236b91450b5d91df393c169570c319d28cf4913f80cd25ed4946a5  gouzu-v4.0.0-setup.exe
    9edc2c732f1f86f084bd6d6ef95f0f7b7341f045f48b8a3c0e818912de276d72  gouzu-v4.0.0-win64.zip
