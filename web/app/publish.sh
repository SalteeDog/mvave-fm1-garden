#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
# Publish the standalone web app to a static-site checkout in $SITE, commit and push (the site deploys on push).
# The GitHub Pages site is built by tools/publish_pages.sh; this script is only for a separate host.
#   SITE=/path/to/site web/app/publish.sh ["message"]
set -e
cd "$(dirname "$0")/../.."
SITE="${SITE:?set SITE to a checkout of the target static site}"
[ -d "$SITE/.git" ] || { echo "no site checkout at $SITE"; exit 1; }
sh web/app/build.sh
node tests/host/app_test.mjs app/build/app/amb.wasm
git -C "$SITE" pull -q --ff-only
mkdir -p "$SITE/amb"
cp app/build/app/index.html app/build/app/worklet.js app/build/app/amb.wasm "$SITE/amb/"
SHA=$(git rev-parse --short HEAD)
git -C "$SITE" add amb
if git -C "$SITE" diff --cached --quiet; then echo "site: amb unchanged"; exit 0; fi
git -C "$SITE" commit -q -m "${1:-Aspen Breeze web app} (mvave-fm1-garden $SHA)"
git -C "$SITE" push -q
echo "published standalone web app in $SITE (mvave-fm1-garden $SHA)"
