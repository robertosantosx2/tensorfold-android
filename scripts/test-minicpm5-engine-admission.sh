#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ENGINE_DIR=${TENSORFOLD_ENGINE_DIR:-"$ROOT/engine"}
PIN=$(sed -n 's/.*"commit": *"\([0-9a-f]*\)".*/\1/p' "$ROOT/engine-pin.json")
HEAD=$(git -C "$ENGINE_DIR" rev-parse HEAD)
test "$HEAD" = "$PIN" || {
  echo "TensorFold checkout $HEAD does not match engine pin $PIN" >&2
  exit 1
}
CONFIG="$ENGINE_DIR/engines/vulkan_tf/src/config_json.zig"
SPEC="$ROOT/app/src/main/java/com/thinkoff/tensorfold/ModelSpec.java"
test -f "$CONFIG"
test -f "$SPEC"

if grep -E 'std\.mem\.eql\(u8, mtype, "minicpm5_moe"' "$CONFIG" >/dev/null; then
  echo "Pinned parser now has a MiniCPM5 MoE branch; review and update this guard." >&2
  exit 1
fi
grep -A2 'static final ModelSpec MINICPM5_15B =' "$SPEC" | grep -F '"minicpm5-15b.manifest.json", false,' >/dev/null || {
  echo "MiniCPM5-15B must remain non-runnable until the parser admits minicpm5_moe." >&2
  exit 1
}
grep -F 'std.mem.eql(u8, mtype, "llama")' "$CONFIG" >/dev/null
echo "MiniCPM5 admission guard: minicpm5_moe unsupported; app catalog keeps MiniCPM5-15B non-runnable."
