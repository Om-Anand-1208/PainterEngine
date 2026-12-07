#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:?Set ANDROID_HOME or ANDROID_SDK_ROOT}}
ndk=${ANDROID_NDK_ROOT:-"$sdk/ndk/28.2.13676358"}
prefix="$root/build/android-deps/prefix"
sdl=${PAINTER_SDL_SOURCE:-"$root/build/android-deps/SDL3-3.4.22"}
png=${PAINTER_PNG_SOURCE:-"$root/build/android-deps/libpng-1.6.59"}
toolchain="$ndk/build/cmake/android.toolchain.cmake"
common=(-G Ninja -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix")
[[ -d "$sdl" && -d "$png" ]] || { echo 'Approved SDL3 and libpng sources must already exist in build/android-deps' >&2; exit 1; }
cmake -S "$sdl" -B build/android-deps/sdl-build "${common[@]}" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF
cmake --build build/android-deps/sdl-build --target install -j "${PAINTER_BUILD_JOBS:-4}"
cmake -S "$png" -B build/android-deps/png-build "${common[@]}" -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF
cmake --build build/android-deps/png-build --target install -j "${PAINTER_BUILD_JOBS:-4}"
mkdir -p "$prefix/lib/cmake/glm"
cp -a /usr/include/glm "$prefix/include/"
cat > "$prefix/lib/cmake/glm/glmConfig.cmake" <<'EOF'
add_library(glm::glm INTERFACE IMPORTED)
get_filename_component(_glm_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set_target_properties(glm::glm PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${_glm_prefix}/include")
EOF
cmake -S . -B build/android-arm64 -G Ninja -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DANDROID_STL=c++_shared -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_PREFIX_PATH="$prefix" -DPNG_LIBRARY="$prefix/lib/libpng16.a" -DPNG_PNG_INCLUDE_DIR="$prefix/include/libpng16" -DSDL3_DIR="$prefix/lib/cmake/SDL3" -Dglm_DIR="$prefix/lib/cmake/glm" -DGLSLANG_VALIDATOR="$(command -v glslangValidator)" -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384
