# Aspen Breeze: rename and documentation screenshots

## Goal
Rename the current product from **AMB-1** to **Aspen Breeze**, rename the firmware package prefix from `amb` to `aspen`, and replace the stale `docs/img/screen-*.png` set with current captures (including the new Live, Live 2 banks, Matrix, Clock and startup screens).

## Locked decisions
- Product name is **Aspen Breeze** in all user-facing material.
- Package/build name becomes **Aspen**, producing `app/build/aspen.bin`, `app/build/aspen.fwsc`, `app/build/aspen-X.Y.fwsc`, and `app/build/host/aspen_host`.
- Firmware identity prefix stays `FM-1_7` (do not change update/install compatibility).
- Repository and GitHub Pages URLs stay `https://github.com/charlesvestal/fm1-amb` and `https://charlesvestal.github.io/fm1-amb/`.
- Internal code names (`app/dsp/amb.c`, `amb_test`, `amb.wasm`, Web Audio processor `amb-app`, source folder names) stay; only user-facing text and build/package names change.
- Add a short continuity note: “Aspen Breeze is the new name for AMB-1; the repository and Pages URL still say `fm1-amb`.”

## 1. Rename the build/package
- `app/fm1.toml`: `name = "Aspen"`; `usb_manufacturer = "Aspen Breeze"`; `usb_product = "Aspen Breeze FM-1"`; update comments, tagline, description, `id_prefix` comment. Keep `id_prefix = "FM-1_7"`, repo/install/site URLs and screenshot path.
- `tests/run_tests.sh`: use `$B/aspen.fwsc`, `$B/aspen.bin`, and `$B/host/aspen_host`; update comments.
- `tools/publish_pages.sh`: `PKG="app/build/aspen-$V.fwsc"`; commit message “Site for Aspen Breeze $V …”.
- `tools/make_pages.py`: `NAME` passed to installer/manual becomes `Aspen Breeze`; package filename `aspen-<version>.fwsc`; update docstring/example.
- `BUILDING.md` and `README.md`: update artifact table, build/install commands, host-binary path, release/attestation paths (`aspen-${tag#v}.fwsc`), release titles.
- Keep `app/dsp/amb.c`, `tests/host/amb_test.c`, `amb.wasm`, `amb-app` unchanged.

## 2. Rename user-facing prose
- `README.md`: title/intro/credits/disclaimer to Aspen Breeze; add continuity note; update package commands to `aspen`.
- `docs/MANUAL.md`: title/introduction and all current-product references to Aspen Breeze; example firmware `aspen-1.0.fwsc`; keep `fm1-amb` URLs and historical 0.9 lineage explicit (“formerly AMB-1”).
- `BUILDING.md`, `LICENSING.md`: rename current-product references; preserve historical “AMB-1 0.9 and earlier” with a “formerly AMB-1” note.
- `tools/make_pages.py` landing page: title, `<h1>`, subtitle, lede, aria labels, nav text and disclaimer → Aspen Breeze.
- `web/app/index.html`: `<title>`, description, `<h1>`, subtitle, MediaSession artist → Aspen Breeze. Keep web URL folder `/amb` and wasm filename.
- `web/app/publish.sh`, `web/app/build.sh`, `web/app/worklet.js`, `web/app/amb_api.c`, `web/app/make_artifact.py`: update user-facing/comments product name; keep internal filenames.
- Sweep `docs/development-roadmap.md`, `docs/feature-spec.md`, `docs/instrument-concept.md`, `docs/hardware-constraints.md`: update references that mean the current product; leave historical lineage as “AMB-1 (now Aspen Breeze)”.
- `tools/gen_manual_figures.py`: title/aria/comments → Aspen Breeze.

## 3. Add a deterministic documentation screenshot pass
- Add `tools/docs_shots/shots.amb` and `tools/docs_shots.sh`:
  - `shots.amb`: `wait 300` → `shot screen-splash.png`; `wait 3300` → clean UI; capture Garden, Pad, Bells, Bass, Pulse, Space, Setup; navigate to Live, Live 2 (Organism bank), toggle SEL to Space bank, Matrix, Clock; then capture Voices (PRESETS), Frozen, SAVE help card, and Space/Echo-time turning.
  - Wait 2500–3000 ms after state changes that raise a header message (piece change, freeze, save) so banners do not appear in clean shots.
  - Do not hold SAVE long enough to trigger recipe reset when capturing the SAVE help card.
  - `docs_shots.sh`: `sh build.sh --host`; run the scenario into `app/build/scenarios/docs`; copy/rename into `docs/img`; run `python3 tools/gen_manual_figures.py`.
- Copy mapping:
  - `screen-garden`, `screen-pad`, `screen-bells`, `screen-bass`, `screen-pulse`, `screen-space`, `screen-setup`, `screen-voices`, `screen-frozen`, `screen-help`, `screen-turning` (replace existing).
  - New: `screen-splash`, `screen-live`, `screen-live2`, `screen-live2-space`, `screen-matrix`, `screen-clock`.
- Verify every image is 240×240, shows the dusk/Aspen background, the 11-page dot strip, and no splash/message overlay except `screen-splash`/`screen-help`.

## 4. Update documentation image use and captions
- `docs/MANUAL.md`:
  - Add `screen-splash.png` near the introduction.
  - Replace `screen-garden`, `screen-voices`, `screen-help`, `screen-turning`, and all page screenshots; rewrite alt text to match the new visuals (dusk sky, flock, chord, bars, pulse rings; no old cream visuals).
  - Add `screen-live.png` to “Live: the organisms”, `screen-live2.png` and `screen-live2-space.png` to “Live 2”, `screen-matrix.png` to “Matrix”, `screen-clock.png` to “Clock”.
- `README.md` hero: use `screen-splash`, `screen-garden`, `screen-voices`, `screen-frozen` with Aspen Breeze alt text.
- `tools/make_pages.py` landing hero: use the same four images and updated alt text; keep the `.shots` grid.
- Regenerate `docs/img/fm1-panel.svg` with `tools/gen_manual_figures.py` after replacing `screen-garden.png`.
  - Update the generated panel labels in the script before regenerating: SELECT “Page | SEL: menu”, ALGORITHM “Mode | Live: route”, PRESETS “Piece | Live: organism”, SEL button “Live pages | bank / field”, KNOB note “the page's four values”, bottom hint “SEL + SELECT: any page”, aria/title Aspen Breeze.
- Keep `app/fm1.toml` `screenshot = "docs/img/screen-garden.png"` pointing at the replaced image.

## 5. Validation
- `./build.sh` — succeeds; artifacts are `app/build/aspen.bin`, `app/build/aspen.fwsc`, identity still `FM-1_700`.
- `sh tests/run_tests.sh` — all tests pass with `aspen_host` and `aspen.fwsc`.
- `tools/docs_shots.sh` — regenerates all screenshots; visually inspect `docs/img` and confirm old cream images are gone.
- `python3 tools/gen_manual_figures.py` — SVG embeds the new Garden screen and updated labels.
- Optional: render the manual with `python3 base/tools/manual_html.py docs/MANUAL.md /tmp/aspen-manual.html --name "Aspen Breeze" --repo https://github.com/charlesvestal/fm1-amb` and check image references resolve.
- `grep -R "AMB-1" README.md docs/MANUAL.md BUILDING.md LICENSING.md tools/make_pages.py web/app/index.html` — only intentional historical/lineage mentions remain.
- `git diff --check`; inspect `git status` for replaced PNGs and the new SVG.

## Out of scope / risks
- Do not change the GitHub repository slug, Pages URL, or `FM-1_7` identity.
- Do not rename internal C modules/tests or the web `amb.wasm`/`amb-app` processor names.
- Renaming the USB manufacturer/product changes host OS device names; expected.
- Old release assets keep their `amb-*.fwsc` names; only new builds use `aspen-*.fwsc`.
- Screenshot captures must run from a host build after the splash hold; otherwise they capture the startup image.
