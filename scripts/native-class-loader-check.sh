#!/bin/bash
# Supply the gaps fixture's missing library in a temporary APK. JNI_OnLoad checks all six
# ways to call Class.getClassLoader() and uses the result to find the library itself.
set -euo pipefail
cd "$(dirname "$0")/.."
cc="${ANDROID_CC:-}"
if [[ -z "$cc" ]]; then
  sdk="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
  ndk="${ANDROID_NDK_HOME:-$(ls -d "$sdk"/ndk/* 2>/dev/null | sort -V | tail -1 || true)}"
  if [[ -z "$ndk" ]]; then echo 'Skipping JNI class loader fixture (no Android NDK)'; exit 0; fi
  bin="$(ls -d "$ndk"/toolchains/llvm/prebuilt/*/bin | head -1)"
  cc="$bin/aarch64-linux-android29-clang"
fi
out="$(mktemp -d "$PWD/work/class-loader.XXXXXX")"
trap 'rm -rf "$out"' EXIT
lib=lib/arm64-v8a/libnotintheapk.so
mkdir -p "$out/lib/arm64-v8a"
"$cc" -O2 -nostdlib -fPIC -fno-stack-protector -shared -Wl,-z,max-page-size=16384 \
  -o "$out/$lib" testapks/loader-fixture/classloader.c
cp testapks/gaps-fixture/gaps-fixture.apk "$out/check.apk"
(cd "$out" && zip -q -0 check.apk "$lib")
APKSIM_STANDBY=0 ./apksim --no-defaults --no-network --headless --exit-after-first-frame \
  --timeout 30 --feature gapsfixture.no-library "$out/check.apk" 2>&1 | tee "$out/run.log"
grep -q 'gapsfixture: did no-library' "$out/run.log"
