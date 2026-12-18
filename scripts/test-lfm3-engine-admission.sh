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

grep -F 'std.mem.eql(u8, mtype, "lfm2")' "$CONFIG" >/dev/null
grep -F 'std.mem.eql(u8, mtype, "lfm2_moe")' "$CONFIG" >/dev/null
if grep -E 'std\.mem\.eql\(u8, mtype, "lfm3' "$CONFIG" >/dev/null; then
  echo "Pinned parser now has an LFM3 branch; review and update this guard." >&2
  exit 1
fi
grep -A2 'static final ModelSpec LFM3_1_7B =' "$SPEC" | grep -F '"lfm3-1.7b.manifest.json", false,' >/dev/null || {
  echo "LFM3 must remain non-runnable until the pinned engine admits its architecture." >&2
  exit 1
}
echo "LFM3 admission guard: pinned TensorFold parser lacks LFM3; app catalog keeps LFM3 non-runnable."
