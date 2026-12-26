#!/data/data/com.termux/files/usr/bin/bash
set -e
cd "$(dirname "$0")/.."
ANDROID_JAR=/data/data/com.termux/files/usr/tmp/android-34/android.jar
if [ ! -f "$ANDROID_JAR" ]; then echo "missing android.jar"; exit 1; fi
mkdir -p apk_build/assets apk/res/mipmap-xxxhdpi apk/res/drawable-xxxhdpi apk/res/mipmap-anydpi-v26
[ -f apk_build/assets/HarmonyOSHans.ttf ] || cp /system/fonts/DroidSansChinese.ttf apk_build/assets/HarmonyOSHans.ttf
if [ -x ./gouzu ]; then
  ./gouzu --icon apk_build/icons >/dev/null
  cp apk_build/icons/ic_launcher_512.png apk/res/mipmap-xxxhdpi/ic_launcher.png
  cp apk_build/icons/ic_launcher_bg_432.png apk/res/drawable-xxxhdpi/ic_launcher_bg.png
  cp apk_build/icons/ic_launcher_fg_432.png apk/res/drawable-xxxhdpi/ic_launcher_fg.png
fi
rm -f apk_build/res.zip
aapt2 compile --dir apk/res -o apk_build/res.zip
aapt2 link -o apk_build/unsigned_base.apk -I "$ANDROID_JAR" --manifest apk/AndroidManifest.xml -A apk_build/assets --min-sdk-version 26 --target-sdk-version 34 --version-code 20 --version-name 3.1 apk_build/res.zip
python3 - <<'PY'
import zipfile,os
src='apk_build/unsigned_base.apk'; dst='apk_build/unsigned.apk'
if os.path.exists(dst): os.remove(dst)
z=zipfile.ZipFile(src,'r'); out=zipfile.ZipFile(dst,'w',zipfile.ZIP_DEFLATED,compresslevel=6)
for it in z.infolist():
    out.writestr(it, z.read(it.filename))
libdir='apk_build/lib/arm64-v8a'
for f in sorted(os.listdir(libdir)):
    if f.endswith('.so'):
        out.write(os.path.join(libdir,f),'lib/arm64-v8a/'+f)
out.close(); z.close()
print('unsigned.apk',os.path.getsize(dst))
PY
if [ ! -f apk_build/debug.keystore ]; then
  keytool -genkeypair -keystore apk_build/debug.keystore -alias gouzu -keyalg RSA -keysize 2048 -validity 10000 -storepass android -keypass android -dname "CN=Gouzu, OU=Game, O=Gouzu, L=Local, S=Local, C=CN" >/dev/null 2>&1
fi
apksigner sign --ks apk_build/debug.keystore --ks-pass pass:android --key-pass pass:android --ks-key-alias gouzu --out 狗族工附晨曦.apk apk_build/unsigned.apk
ls -lh 狗族工附晨曦.apk
