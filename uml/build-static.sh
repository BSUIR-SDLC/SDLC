#!/usr/bin/env sh
# Генерация PNG статической модели (ЛР6). Нужны Java и plantuml.jar рядом (или PLANTUML_JAR=путь).
set -e
cd "$(dirname "$0")/src"
JAR="${PLANTUML_JAR:-../plantuml.jar}"
java -jar "$JAR" -tpng -charset UTF-8 -o .. class-data.puml class-api.puml class-logic.puml component.puml deployment.puml
