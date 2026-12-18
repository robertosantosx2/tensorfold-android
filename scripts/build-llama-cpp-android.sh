#!/bin/sh
set -eu

: "${LLAMA_CPP_DIR:?Set LLAMA_CPP_DIR to llama.cpp at the pinned commit}"
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to Android NDK 27.2}"
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PIN=8642541b255bfb5dc39cd351a178be09013a55d6
HEAD=$(git -C "$LLAMA_CPP_DIR" rev-parse HEAD)
if [ "$HEAD" != "$PIN" ]; then
  echo "llama.cpp checkout is at $HEAD, expected $PIN" >&2
  exit 1
fi

BUILD_DIR=${LLAMA_BUILD_DIR:-"$ROOT/.native/llama-cpp-android-arm64"}
ARTIFACT_DIR=${LLAMA_ARTIFACT_DIR:-"$ROOT/.native/llama-cpp-artifact"}
TOOLCHAIN="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake"
test -f "$TOOLCHAIN"
rm -rf "$BUILD_DIR" "$ARTIFACT_DIR"
mkdir -p "$ARTIFACT_DIR"

cmake -S "$LLAMA_CPP_DIR" -B "$BUILD_DIR" \
  -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-28 \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_SHARED_LIBS=OFF \
  -DGGML_NATIVE=OFF \
  -DGGML_OPENMP=OFF \
  -DGGML_LLAMAFILE=OFF \
  -DGGML_CPU_KLEIDIAI=OFF \
  -DLLAMA_OPENSSL=OFF \
  -DLLAMA_BUILD_COMMON=OFF \
  -DLLAMA_BUILD_TESTS=OFF \
  -DLLAMA_BUILD_TOOLS=OFF \
  -DLLAMA_BUILD_EXAMPLES=OFF \
  -DLLAMA_BUILD_SERVER=OFF \
  -DLLAMA_BUILD_APP=OFF \
  -DLLAMA_BUILD_UI=OFF

cmake --build "$BUILD_DIR" --target llama --parallel 2

find "$BUILD_DIR" -type f -name '*.a' -exec cp '{}' "$ARTIFACT_DIR/" \;
test -n "$(find "$ARTIFACT_DIR" -type f -name '*.a' -print -quit)"
mkdir -p "$ARTIFACT_DIR/include"
cp "$LLAMA_CPP_DIR/include/llama.h" "$ARTIFACT_DIR/include/"
cp "$LLAMA_CPP_DIR/ggml/include/ggml.h" "$ARTIFACT_DIR/include/"
cp "$LLAMA_CPP_DIR/ggml/include/ggml-backend.h" "$ARTIFACT_DIR/include/"
cp "$LLAMA_CPP_DIR/ggml/include/ggml-alloc.h" "$ARTIFACT_DIR/include/"
{
  echo "llama.cpp commit: $HEAD"
  echo "Android ABI: arm64-v8a"
  echo "Android platform: android-28"
  echo "NDK: $(basename "$ANDROID_NDK_HOME")"
  echo "Build: Release, static libraries, CPU backend"
  echo "GGML_NATIVE=OFF"
  echo "GGML_OPENMP=OFF"
  echo "GGML_LLAMAFILE=OFF"
  echo "GGML_CPU_KLEIDIAI=OFF (portable baseline; optional optimization is a later measured change)"
  echo "LLAMA_OPENSSL=OFF"
  echo "LLAMA_BUILD_COMMON/TESTS/TOOLS/EXAMPLES/SERVER/APP/UI=OFF"
  echo "This is a cross-compile receipt only; it is not device inference evidence."
} > "$ARTIFACT_DIR/build-receipt.txt"
(
  cd "$ARTIFACT_DIR"
  find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS
)
echo "Android ARM64 CPU static libraries and build receipt: $ARTIFACT_DIR"
