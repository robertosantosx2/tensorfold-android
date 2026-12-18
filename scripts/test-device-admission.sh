#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
javac -d "$OUT" "$ROOT/app/src/main/java/com/thinkoff/tensorfold/ModelDeviceAdmission.java" "$ROOT/tests/ModelDeviceAdmissionTest.java"
java -cp "$OUT" com.thinkoff.tensorfold.ModelDeviceAdmissionTest
