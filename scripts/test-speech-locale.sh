#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
javac -d "$OUT" "$ROOT/app/src/main/java/com/thinkoff/tensorfold/SpeechLocalePolicy.java" "$ROOT/tests/SpeechLocalePolicyTest.java" "$ROOT/app/src/main/java/com/thinkoff/tensorfold/RecognitionModePolicy.java" "$ROOT/tests/RecognitionModePolicyTest.java" "$ROOT/app/src/main/java/com/thinkoff/tensorfold/VulkanCapabilityPolicy.java" "$ROOT/tests/VulkanCapabilityPolicyTest.java"
java -cp "$OUT" com.thinkoff.tensorfold.SpeechLocalePolicyTest
java -cp "$OUT" com.thinkoff.tensorfold.RecognitionModePolicyTest\njava -cp "$OUT" com.thinkoff.tensorfold.VulkanCapabilityPolicyTest
