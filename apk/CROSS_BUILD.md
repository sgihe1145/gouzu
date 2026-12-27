# Linux cross-build for ARM64 Android

The release uses the original user-supplied native game and audio sources. Its visible name is 狗族; package com.gouzu.chenxi.swap35, versionCode 23, versionName 3.2, minimum Android 8/API 26. This isolated package is distinct from previous releases and does not inherit their app sandbox/save data.

Prepare BUILD_DIR (outside source) with:
- Official Android NDK r27c Linux x86_64 and Android Build Tools r34 Linux (unpacks as android-14), SDK platform 34 ext7 r03 (android-34/android.jar).
- Termux aarch64 package headers from stable main package index: pango, libcairo, glib, fontconfig, harfbuzz, freetype, libffi, libiconv, libandroid-support, libpixman, libpng, libexpat, fribidi. Extract .deb packages with dpkg-deb -x into headers/.
- Extract the prior repository v3.1 gouzu-v3.1.apk into old/. Its SHA256 is d3d6055ffa7323df0ab3285733b5e7ec7c0be595288030c308a4ea55edbd0701. Existing packaged runtime dependencies and font assets are reused; the game native library is fully recompiled.

Run BUILD_DIR=/absolute/prepared-directory bash apk/build_cross_linux.sh. Sign aligned.apk via apksigner with an authorized private keystore and alias; do not commit credentials. Verify apksigner verify --verbose, zipalign -c 4 and unzip -tq on the final APK. Native ELF load segments use 16KiB alignment; zip compression is compatible with manifest extractNativeLibs=true.
