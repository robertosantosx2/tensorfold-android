#!/bin/sh
# Read-only host-side inventory for Xiaomi Mi 9T Pro (raphael).
# Does not install packages, change settings, root the device, or write to the phone.
set -eu

ADB=${ADB:-adb}
if ! command -v "$ADB" >/dev/null 2>&1; then
  echo "ERROR: adb not found on PATH" >&2
  exit 127
fi

if [ -z "${ANDROID_SERIAL:-}" ]; then
  attached=$("$ADB" devices | awk 'NR > 1 && $2 == "device" { n++ } END { print n+0 }')
  if [ "$attached" -ne 1 ]; then
    echo "ERROR: connect exactly one authorized device or set ANDROID_SERIAL." >&2
    exit 2
  fi
  ADB_ARGS=""
else
  ADB_ARGS="-s $ANDROID_SERIAL"
fi

# Keep the selected transport internal; never print the serial.
adb_cmd() {
  if [ -n "$ADB_ARGS" ]; then
    # ANDROID_SERIAL is treated as one argument; spaces are not valid in adb serials.
    "$ADB" -s "$ANDROID_SERIAL" "$@"
  else
    "$ADB" "$@"
  fi
}

state=$(adb_cmd get-state 2>/dev/null || true)
if [ "$state" != "device" ]; then
  echo "ERROR: selected ADB transport is not in device state (state=$state)." >&2
  exit 3
fi

device=$(adb_cmd shell getprop ro.product.device | tr -d '\r')
product=$(adb_cmd shell getprop ro.build.product | tr -d '\r')
model=$(adb_cmd shell getprop ro.product.model | tr -d '\r')
case "$device:$product" in
  raphael:*|*:raphael) ;;
  *)
    echo "ERROR: refusing non-raphael device (device=$device product=$product model=$model)." >&2
    exit 4
    ;;
esac

section() { printf '\n===== %s =====\n' "$1"; }
read_prop() {
  key=$1
  value=$(adb_cmd shell getprop "$key" | tr -d '\r')
  printf '%s=%s\n' "$key" "$value"
}

printf 'TensorFold Raphael read-only audit\n'
printf 'Target confirmed: codename=%s product=%s model=%s\n' "$device" "$product" "$model"
printf 'Collection mode: ADB read-only; transport serial intentionally omitted.\n'

section "Android build"
read_prop ro.product.manufacturer
read_prop ro.product.model
read_prop ro.build.version.release
read_prop ro.build.version.sdk
read_prop ro.build.version.security_patch
read_prop ro.build.fingerprint
read_prop ro.hardware
read_prop ro.hardware.egl
read_prop ro.opengles.version
read_prop ro.product.cpu.abilist
read_prop ro.vendor.build.version.sdk

section "CPU and memory"
adb_cmd shell 'grep -E "^(MemTotal|MemAvailable|SwapTotal|SwapFree):" /proc/meminfo 2>/dev/null || true'
adb_cmd shell 'grep -m 1 -E "^(Hardware|model name|Processor)" /proc/cpuinfo 2>/dev/null || true'
adb_cmd shell 'getconf _NPROCESSORS_ONLN 2>/dev/null || true'

section "GPU and graphics feature declarations"
adb_cmd shell 'for f in /sys/class/kgsl/kgsl-3d0/gpu_model /sys/class/kgsl/kgsl-3d0/devfreq/cur_freq /sys/class/kgsl/kgsl-3d0/devfreq/max_freq; do if [ -r "$f" ]; then printf "%s=" "$f"; cat "$f"; fi; done'
adb_cmd shell 'pm list features 2>/dev/null | grep -Ei "vulkan|opengles|gpu" || true'
adb_cmd shell 'dumpsys SurfaceFlinger 2>/dev/null | grep -iE "GLES:|Adreno|Vulkan" | head -n 30 || true'
adb_cmd shell 'for d in /vendor/etc/vulkan /system/etc/vulkan; do if [ -d "$d" ]; then echo "$d"; ls -la "$d"; fi; done'

section "Speech service declarations"
adb_cmd shell 'cmd package query-services -a android.speech.RecognitionService 2>/dev/null | head -n 60 || true'
adb_cmd shell 'cmd package query-services -a android.intent.action.TTS_SERVICE 2>/dev/null | head -n 60 || true'

section "Limits of this inventory"
cat <<'EOF'
This inventory does not measure Vulkan physical-device properties such as API version,
storageBuffer16BitAccess, descriptor limits, maxStorageBufferRange, heap budgets, or
shader correctness. Those require a purpose-built Vulkan probe/app run. It also does
not prove that any offline speech language pack is installed or usable.
No files or settings on the phone were changed.
EOF
