#!/usr/bin/env bash
# Пересобрать все диаграммы: PNG (uml/img, для SDD и GitHub) и векторные PDF (uml/pdf).
# Нужны Java 17+ и Maven; для PDF – Google Chrome или Chromium.
set -euo pipefail
cd "$(dirname "$0")"
VER=1.2024.8
JAR="$HOME/.m2/repository/net/sourceforge/plantuml/plantuml/$VER/plantuml-$VER.jar"
[ -f "$JAR" ] || mvn -q dependency:get -Dartifact=net.sourceforge.plantuml:plantuml:$VER
java -Djava.awt.headless=true -jar "$JAR" -charset UTF-8 -tpng -o ../img src/[a-z]*.puml

CHROME=$(command -v google-chrome || command -v chromium || command -v chromium-browser || true)
if [ -z "$CHROME" ]; then echo "Chrome не найден – PDF не обновлены"; exit 0; fi
TMP=$(mktemp -d)
java -Djava.awt.headless=true -jar "$JAR" -charset UTF-8 -Sdpi=96 -tsvg -o "$TMP" src/[a-z]*.puml
mkdir -p pdf
for svg in "$TMP"/*.svg; do
  name=$(basename "$svg" .svg)
  w=$(grep -o 'width="[0-9.]*px"' "$svg" | head -1 | grep -o '[0-9.]*')
  h=$(grep -o 'height="[0-9.]*px"' "$svg" | head -1 | grep -o '[0-9.]*')
  printf '<!doctype html><meta charset="utf-8"><style>@page{size:%spx %spx;margin:0}html,body{margin:0}img{display:block}</style><img src="%s">' \
    "$w" "$h" "$name.svg" > "$TMP/$name.html"
  "$CHROME" --headless --disable-gpu --no-pdf-header-footer --print-to-pdf="$PWD/pdf/$name.pdf" "file://$TMP/$name.html" 2>/dev/null
done
rm -rf "$TMP"
echo "PNG: img/, PDF: pdf/"
