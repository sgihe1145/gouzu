# Linux cross-build for ARM64 Android

The release uses the original user-supplied native game and audio sources. Its visible name is 狗族; package com.gouzu.chenxi.story, versionCode 33, versionName 3.9.3, minimum Android 8/API 26. The package and signing certificate must match v3.5 to keep internal save.cfg. A JDK with jdk.compiler and Android d8 are required to package the release checker.

Prepare BUILD_DIR (outside source) with:
- Official Android NDK r27c Linux x86_64 and Android Build Tools r34 Linux (unpacks as android-14), SDK platform 34 ext7 r03 (android-34/android.jar).
- Termux aarch64 package headers from stable main package index: pango, libcairo, glib, fontconfig, harfbuzz, freetype, libffi, libiconv, libandroid-support, libpixman, libpng, libexpat, fribidi. Extract .deb packages with dpkg-deb -x into headers/.
- Extract builds/gouzu-v3.2/狗族-安卓.apk into old/. Existing packaged runtime dependencies and font assets are reused; the game native library is fully recompiled.

Run BUILD_DIR=/absolute/prepared-directory bash apk/build_cross_linux.sh. Sign aligned.apk via apksigner with the original v3.4 private keystore and alias; do not commit credentials. Verify apksigner verify --verbose, zipalign -c 4 and unzip -tq on the final APK. Native ELF load segments use 16KiB alignment; zip compression is compatible with manifest extractNativeLibs=true.

The build fetches nv-websocket-client 2.14 from Maven Central and checks its SHA-256 digest. Set NV_WEBSOCKET_JAR to a local copy for offline packaging.
