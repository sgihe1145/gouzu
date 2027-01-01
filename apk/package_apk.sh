#!/data/data/com.termux/files/usr/bin/bash
set -e
cd "$(dirname "$0")/.."
ANDROID_JAR=${ANDROID_JAR:-/data/data/com.termux/files/usr/tmp/android-34/android.jar}
if [ ! -f "$ANDROID_JAR" ]; then echo "missing android.jar"; exit 1; fi
mkdir -p apk_build/assets apk/res/mipmap-xxxhdpi apk/res/drawable-xxxhdpi apk/res/mipmap-anydpi-v26
cp raid/NETWORK-LICENSES.txt apk_build/assets/
[ -f apk_build/assets/HarmonyOSHans.ttf ] || cp /system/fonts/DroidSansChinese.ttf apk_build/assets/HarmonyOSHans.ttf
if [ "${REBUILD_ICONS:-0}" = 1 ]; then
  ./gouzu --icon apk_build/icons >/dev/null
  cp apk_build/icons/ic_launcher_512.png apk/res/mipmap-xxxhdpi/ic_launcher.png
  cp apk_build/icons/ic_launcher_bg_432.png apk/res/drawable-xxxhdpi/ic_launcher_bg.png
  cp apk_build/icons/ic_launcher_fg_432.png apk/res/drawable-xxxhdpi/ic_launcher_fg.png
fi
rm -f apk_build/res.zip
aapt2 compile --dir apk/res -o apk_build/res.zip
aapt2 link -o apk_build/unsigned_base.apk -I "$ANDROID_JAR" --manifest apk/AndroidManifest.xml -A apk_build/assets --min-sdk-version 26 --target-sdk-version 34 apk_build/res.zip
bash apk/build_dex.sh "$ANDROID_JAR" d8 apk_build/classes.dex
python3 - <<'PY'
import zipfile,os
src='apk_build/unsigned_base.apk'; dst='apk_build/unsigned.apk'
if os.path.exists(dst): os.remove(dst)
z=zipfile.ZipFile(src,'r'); out=zipfile.ZipFile(dst,'w',zipfile.ZIP_DEFLATED,compresslevel=6)
out.write("apk_build/classes.dex","classes.dex")
for it in z.infolist():
    out.writestr(it, z.read(it.filename))
libdir='apk_build/lib/arm64-v8a'
for f in sorted(os.listdir(libdir)):
    if f.endswith('.so'):
        out.write(os.path.join(libdir,f),'lib/arm64-v8a/'+f)
out.close(); z.close()
print('unsigned.apk',os.path.getsize(dst))
PY
set -u
: "${GOUZU_KEYSTORE:?Set the pixel edition release keystore path}"
: "${GOUZU_KS_PASS:?Set the keystore password in the environment}"
zipalign -f 4 apk_build/unsigned.apk apk_build/aligned.apk
out=apk_build/gouzu-android-arm64.apk
apksigner sign --ks "$GOUZU_KEYSTORE" --ks-pass env:GOUZU_KS_PASS --ks-key-alias gouzu --out "$out" apk_build/aligned.apk
apksigner verify --verbose "$out"
zipalign -c 4 "$out"
