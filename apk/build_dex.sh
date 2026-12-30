#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
java -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -classpath "$1" -d "$out" "$root"/java/*.java
"$2" --lib "$1" --min-api 26 --output "$out" "$out"/com/gouzu/chenxi/story/*.class
cp "$out/classes.dex" "$3"
