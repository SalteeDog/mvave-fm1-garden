#!/bin/sh
# Regenerate docs/img/screen-*.png from the host simulator and rebuild the panel drawing.
# Run after source/UI changes: ./tools/docs_shots.sh
set -eu
cd "$(dirname "$0")/.."
OUT=app/build/scenarios/docs
sh build.sh --host
rm -rf "$OUT"
mkdir -p "$OUT"
app/build/host/aspen_host tools/docs_shots/shots.amb "$OUT"
for f in "$OUT"/screen-*.png; do
    cp "$f" docs/img/
done
python3 tools/gen_manual_figures.py
echo "docs screenshots: docs/img/screen-*.png and docs/img/fm1-panel.svg"
