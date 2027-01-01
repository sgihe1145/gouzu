#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
jar="$out/nv-websocket-client.jar"
if [[ -n "${NV_WEBSOCKET_JAR:-}" ]]; then cp "$NV_WEBSOCKET_JAR" "$jar"
else curl -fsSL --retry 2 https://repo.maven.apache.org/maven2/com/neovisionaries/nv-websocket-client/2.14/nv-websocket-client-2.14.jar -o "$jar"
fi
echo "eed0fb6f5ef5db17d087039f1e829cfe827363b2863265258a96f0ed323313b7  $jar" | sha256sum -c -
java -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -classpath "$1:$jar" -d "$out" "$root"/java/*.java
"$2" --lib "$1" --min-api 26 --output "$out" "$jar" "$out"/com/gouzu/chenxi/story/*.class
cp "$out/classes.dex" "$3"
