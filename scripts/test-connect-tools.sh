#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
JSON_VERSION=20240303
JSON_JAR="$OUT/json-$JSON_VERSION.jar"
curl --fail --location --retry 5 --retry-all-errors --retry-delay 2 --connect-timeout 30 \
  "https://repo.maven.apache.org/maven2/org/json/json/$JSON_VERSION/json-$JSON_VERSION.jar" -o "$JSON_JAR"
javac -cp "$JSON_JAR" -d "$OUT" \
  "$ROOT/app/src/main/java/com/thinkoff/tensorfold/ChatContext.java" \
  "$ROOT/app/src/main/java/com/thinkoff/tensorfold/ConnectHttp.java" \
  "$ROOT/app/src/main/java/com/thinkoff/tensorfold/ConnectTools.java" \
  "$ROOT/tests/ConnectToolsTest.java" \
  "$ROOT/tests/ConnectHttpTest.java"
java -cp "$OUT:$JSON_JAR" com.thinkoff.tensorfold.ConnectToolsTest
java -cp "$OUT:$JSON_JAR" com.thinkoff.tensorfold.ConnectHttpTest
