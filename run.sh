#!/data/data/com.termux/files/usr/bin/bash
set -e
cd "$(dirname "$0")"
# The repository may also contain an older binary. Refresh when sources change.
if [ ! -x ./gouzu ] || [ ! -f .build/net/linux/ok ] || \
    find src raid p2p build.sh -newer ./gouzu -print -quit | grep -q .; then
  bash ./build.sh
fi
# 有 PulseAudio 时自动启动并输出程序合成音频；GOUZU_AUDIO=0 可关闭
if [ "${GOUZU_AUDIO:-1}" != "0" ] && command -v pulseaudio >/dev/null 2>&1; then
  if ! pulseaudio --check >/dev/null 2>&1; then
    pulseaudio --start --exit-idle-time=-1 >/dev/null 2>&1 || true
    sleep 0.3
  fi
fi
if [ -n "$DISPLAY" ] || [ -n "$WAYLAND_DISPLAY" ]; then
  exec ./gouzu "$@"
fi
PORT="${GOUZU_PORT:-8085}"
DISP="${GOUZU_BDISPLAY:-:5}"
running=0
if command -v pgrep >/dev/null 2>&1; then
  pgrep -f "broadwayd.*$DISP" >/dev/null 2>&1 && running=1
else
  ps -A 2>/dev/null | grep -v grep | grep -q "broadwayd.*$DISP" && running=1 || true
fi
if [ "$running" = "0" ]; then
  broadwayd -p "$PORT" -a 127.0.0.1 "$DISP" >/dev/null 2>&1 &
  sleep 0.5
fi
echo "================================================"
echo " 狗族：工附晨曦 已启动（原生 GTK3 窗口）"
echo " 在手机浏览器打开： http://127.0.0.1:$PORT/"
echo " 点击画面聚焦后即可键鼠 / 屏幕触控操作"
echo "================================================"
GDK_BACKEND=broadway BROADWAY_DISPLAY="$DISP" exec ./gouzu "$@"
