#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
LLAMA_CPP_DIR=${LLAMA_CPP_DIR:-"$ROOT/llama.cpp"}
BUILD_DIR=${LLAMA_HOST_BUILD_DIR:-"$ROOT/.native/llama-host-smoke"}
MODEL_DIR=${LLAMA_MODEL_DIR:-"$ROOT/.native/model"}
OUT_DIR=${LLAMA_SMOKE_OUT_DIR:-"$ROOT/artifacts/lfm3-host-smoke"}
MODEL_REV=fa4368c4338a022b713374116ea8945ae416ee93
MODEL_SHA=3793e1e6e2266919d6e015287221b41100175a98eddaba92e111aed3b05c93c4
MODEL_BYTES=1099627808
ENGINE_PIN=8642541b255bfb5dc39cd351a178be09013a55d6
ENGINE_HEAD=$(git -C "$LLAMA_CPP_DIR" rev-parse HEAD)
if [ "$ENGINE_HEAD" != "$ENGINE_PIN" ]; then
  echo "llama.cpp checkout is at $ENGINE_HEAD, expected $ENGINE_PIN" >&2
  exit 1
fi

mkdir -p "$MODEL_DIR" "$OUT_DIR"
MODEL_FILE="$MODEL_DIR/LFM3-1.7B-Q4_K_M.gguf"
MODEL_URL="https://huggingface.co/LiquidAI/LFM3-1.7B-GGUF/resolve/$MODEL_REV/LFM3-1.7B-Q4_K_M.gguf"

if [ ! -f "$MODEL_FILE" ] || [ "$(wc -c < "$MODEL_FILE" | tr -d ' ')" != "$MODEL_BYTES" ]; then
  rm -f "$MODEL_FILE"
  curl --fail --location --retry 5 --retry-all-errors --connect-timeout 30 --max-time 1800 \
    "$MODEL_URL" --output "$MODEL_FILE"
fi

ACTUAL_BYTES=$(wc -c < "$MODEL_FILE" | tr -d ' ')
test "$ACTUAL_BYTES" = "$MODEL_BYTES"
printf '%s  %s\n' "$MODEL_SHA" "$MODEL_FILE" | sha256sum --check --status

cmake -S "$LLAMA_CPP_DIR" -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE=Release \
  -DGGML_NATIVE=OFF \
  -DGGML_OPENMP=OFF \
  -DGGML_LLAMAFILE=OFF \
  -DLLAMA_OPENSSL=OFF \
  -DLLAMA_BUILD_COMMON=ON \
  -DLLAMA_BUILD_TESTS=OFF \
  -DLLAMA_BUILD_TOOLS=OFF \
  -DLLAMA_BUILD_EXAMPLES=ON \
  -DLLAMA_BUILD_SERVER=OFF \
  -DLLAMA_BUILD_APP=OFF \
  -DLLAMA_BUILD_UI=OFF

cmake --build "$BUILD_DIR" --target llama-simple --parallel 2
BIN=$(find "$BUILD_DIR" -type f -name llama-simple -perm -111 -print -quit)
test -n "$BIN"

LOG="$OUT_DIR/llama-simple.log"
"$BIN" -m "$MODEL_FILE" -n 8 -ngl 0 "What is the capital of Spain? Answer briefly." >"$LOG" 2>&1
grep -E 'decoded [1-9][0-9]* tokens' "$LOG" >/dev/null

{
  echo "llama.cpp commit: $ENGINE_HEAD"
  echo "model repo: LiquidAI/LFM3-1.7B-GGUF"
  echo "model revision: $MODEL_REV"
  echo "model file: LFM3-1.7B-Q4_K_M.gguf"
  echo "model bytes: $ACTUAL_BYTES"
  echo "model SHA-256: $MODEL_SHA"
  echo "execution: host CPU only (-ngl 0), 8 generated-token maximum"
  echo "result: GGUF loaded and llama-simple decoded at least one token"
  echo "scope: host smoke only; not Android ABI, Raphael hardware, parity, quality or performance evidence"
} > "$OUT_DIR/receipt.txt"
(
  cd "$OUT_DIR"
  sha256sum llama-simple.log receipt.txt > SHA256SUMS
)
echo "LFM3 GGUF host smoke passed; receipt in $OUT_DIR"
