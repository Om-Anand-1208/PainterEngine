#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:?Set ANDROID_HOME or ANDROID_SDK_ROOT}}
ndk=${ANDROID_NDK_ROOT:-"$sdk/ndk/28.2.13676358"}
java_home=${JAVA_HOME:?Set JAVA_HOME to a JDK with javac and keytool}
sdl_source=${PAINTER_SDL_SOURCE:-"$root/build/android-deps/SDL3-3.4.22"}
tools="$sdk/build-tools/35.0.0"
platform="$sdk/platforms/android-35/android.jar"
out="$root/build/android-package"
mkdir -p "$out"
stage=$(mktemp -d "$root/build/painter-apk-stage.XXXXXXXX")
trap 'rm -rf "$stage"' EXIT
cmake --build build/android-arm64 -j "${PAINTER_BUILD_JOBS:-4}"
python3 tasks/m8_mobile_code/package_assets.py --project . --shaders build/android-arm64/shaders --output "$stage/assets" --temple assets/demo/m7a/ruined_courtyard.glb
python3 - "$stage/assets" <<'PYCODE'
import json, hashlib, shutil, sys
from pathlib import Path
root=Path(sys.argv[1]); manifest=root/'asset-manifest.json'; d=json.loads(manifest.read_text())
for name, source in [('shaders/hud.vert.spv','build/android-arm64/shaders/hud.vert.spv'),('shaders/hud.frag.spv','build/android-arm64/shaders/hud.frag.spv'),('shaders/composite.vert.spv','build/android-arm64/shaders/composite.vert.spv'),('shaders/composite.frag.spv','build/android-arm64/shaders/composite.frag.spv'),('scenes/pool-courtyard.glb','assets/demo/m8b/pool-courtyard.glb'),('scenes/m8c-hero-study.glb','assets/demo/m8c/hero-v2.glb')]:
    dest=root/name; shutil.copyfile(source,dest); data=dest.read_bytes()
    d['files'].append({'path':name,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
for name, source in [('shaders/sky_painted.frag.spv','build/android-arm64/shaders/sky_painted.frag.spv'),('skies/m8cr3-panorama.png','assets/research/m8c-r3/panorama.png'),('scenes/m8cr3-corner.glb','assets/demo/m8c-r3/hero-corner.glb'),('scenes/jungle-lake.glb','assets/demo/m8c-r3/jungle-lake.glb'),('scenes/jungle-lake-r4.glb','assets/demo/m8c-r4/jungle-lake-r4.glb'),('scenes/jungle-lake-r5.glb','assets/demo/m8c-r5/jungle-lake-r5.glb'),('scenes/jungle-lake-r5-art.glb','assets/demo/m8c-r5/jungle-lake-r5-art.glb'),('scenes/jungle-lake-r5-authored.glb','assets/demo/m8c-r5/jungle-lake-r5-authored.glb'),('waters/clear.png','assets/demo/m8c-r4/water/clear.png'),('waters/jade.png','assets/demo/m8c-r4/water/jade.png'),('waters/bright.png','assets/demo/m8c-r4/water/bright.png')]:
    dest=root/name; dest.parent.mkdir(parents=True,exist_ok=True); shutil.copyfile(source,dest); data=dest.read_bytes()
    d['files'].append({'path':name,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
for key in ('rock-raw','rock-current','rock-anime','wood-raw','wood-current','wood-anime'):
    name='scenes/m8cr2-'+key+'.glb';source=Path('assets/research/m8c-r2/material-controls')/(key+'.glb')
    dest=root/name;shutil.copyfile(source,dest);data=dest.read_bytes()
    d['files'].append({'path':name,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
d['files'].sort(key=lambda x:x['path']); manifest.write_text(json.dumps(d,indent=2)+'\n')
(root/'asset-list.txt').write_text(''.join(x['path']+'\n' for x in d['files']))
PYCODE
if [[ ${PAINTER_PHONE_TESTS_ONLY:-0} != 1 ]]; then
  for shader in build/android-arm64/shaders/*.spv; do spirv-val --target-env vulkan1.1 "$shader"; done
fi
mkdir -p "$stage/classes" "$stage/dex" "$stage/jniLibs/arm64-v8a"
mapfile -d '' -t java_sources < <(find "$sdl_source/android-project/app/src/main/java" android/app/src/main/java -name '*.java' -print0)
"$java_home/bin/javac" --release 17 -classpath "$platform" -d "$stage/classes" "${java_sources[@]}"
mapfile -d '' -t classes < <(find "$stage/classes" -name '*.class' -print0)
JAVA_HOME="$java_home" "$tools/d8" --min-api 29 --lib "$platform" --output "$stage/dex" "${classes[@]}"
cp build/android-arm64/libmain.so build/android-deps/prefix/lib/libSDL3.so "$ndk/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" "$stage/jniLibs/arm64-v8a/"
"$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded "$stage"/jniLibs/arm64-v8a/*.so
"$tools/aapt2" link --manifest android/app/src/main/AndroidManifest.xml -I "$platform" --min-sdk-version 29 --target-sdk-version 35 --version-code 1 --version-name 0.1-experimental --debug-mode -A "$stage/assets" -o "$stage/base.apk"
python3 - "$stage" <<'PY'
import pathlib,sys,zipfile
p=pathlib.Path(sys.argv[1])
with zipfile.ZipFile(p/'base.apk','a') as z:
    z.write(p/'dex/classes.dex','classes.dex',compress_type=zipfile.ZIP_STORED)
    for f in sorted((p/'jniLibs/arm64-v8a').glob('*.so')):
        z.write(f,'lib/arm64-v8a/'+f.name,compress_type=zipfile.ZIP_STORED)
PY
if [[ ! -f "$out/debug.keystore" ]]; then
    "$java_home/bin/keytool" -genkeypair -keystore "$out/debug.keystore" -storepass android -keypass android -alias painterdebug -keyalg RSA -keysize 2048 -validity 3650 -dname 'CN=PainterEngine Debug'
fi
"$tools/zipalign" -P 16 -f 4 "$stage/base.apk" "$stage/aligned.apk"
JAVA_HOME="$java_home" "$tools/apksigner" sign --ks "$out/debug.keystore" --ks-key-alias painterdebug --ks-pass pass:android --key-pass pass:android --out "$out/PainterEngine-mobile-debug.apk" "$stage/aligned.apk"
if [[ ${PAINTER_PHONE_TESTS_ONLY:-0} != 1 ]]; then
JAVA_HOME="$java_home" "$tools/apksigner" verify "$out/PainterEngine-mobile-debug.apk"
"$tools/zipalign" -c -P 16 4 "$out/PainterEngine-mobile-debug.apk"
python3 tasks/m8_mobile_code/apk_audit.py "$out/PainterEngine-mobile-debug.apk"
python3 - "$out/PainterEngine-mobile-debug.apk" <<'PYCODE'
import sys, zipfile
with zipfile.ZipFile(sys.argv[1]) as z:
    for path in ('assets/shaders/hud.vert.spv','assets/shaders/hud.frag.spv','assets/shaders/composite.vert.spv','assets/shaders/composite.frag.spv','assets/scenes/pool-courtyard.glb','assets/scenes/m8c-hero-study.glb'):
        if path not in z.namelist() or not z.read(path): raise SystemExit('Missing exploration asset: '+path)
    if 'assets/scenes/mannequin.glb' in z.namelist(): raise SystemExit('Unexpected retired mannequin')
print('FPS exploration APK assets present; mannequin absent')
PYCODE
fi
sha256sum "$out/PainterEngine-mobile-debug.apk"
