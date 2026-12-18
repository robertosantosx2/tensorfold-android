#!/bin/sh
# Read-only host-side ELF inventory for Qualcomm runtime libraries copied by the
# user from /vendor/lib64. No proprietary binaries or firmware are added to git.
set -eu
DIR=${1:-}
if [ -z "$DIR" ] || [ ! -d "$DIR" ]; then
  echo "usage: $0 DIRECTORY_WITH_OPTIONAL_VENDOR_ELFS" >&2
  exit 2
fi
for tool in readelf sha256sum file; do
  command -v "$tool" >/dev/null 2>&1 || { echo "missing required tool: $tool" >&2; exit 2; }
done
found=0
for name in libadsprpc.so libcdsprpc.so libhta_controller.so libhta_hexagon_runtime.so unnhal-acc-hta.so; do
  path="$DIR/$name"
  [ -f "$path" ] || continue
  found=1
  echo "=== $name ==="
  sha256sum "$path"
  file "$path"
  readelf -h "$path" | grep -E 'Class:|Data:|Machine:|Type:'
  echo "-- dynamic dependencies --"
  readelf -d "$path" 2>/dev/null | grep -E 'NEEDED|SONAME|RPATH|RUNPATH' || true
  echo "-- selected exported symbols --"
  readelf -Ws "$path" 2>/dev/null | grep -E ' (adsprpc|rpcmem|remote_|HAP_|ht|hta|nn_)' | head -80 || true
  echo
done
if [ "$found" -eq 0 ]; then
  echo "No recognized Qualcomm DSP/HTA libraries found in $DIR"
  exit 1
fi
echo "Inventory complete. This does not prove app linker visibility, RPC permissions, firmware compatibility, or workload execution."
