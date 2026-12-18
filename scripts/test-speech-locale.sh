#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
javac -d "$OUT" "$ROOT/app/src/main/java/com/thinkoff/tensorfold/SpeechLocalePolicy.java" "$ROOT/tests/SpeechLocalePolicyTest.java"
java -cp "$OUT" com.thinkoff.tensorfold.SpeechLocalePolicyTest
