#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
"""Make the Aspen Breeze site for GitHub Pages (https://salteedog.github.io/mvave-fm1-garden/):

  index.html                  what Aspen Breeze is, and the ways in: try, install, manual, download, source
  img/                        screenshots (docs/img)
  emu/                        Aspen Breeze in the browser (app/build/emu, from ./build.sh --web)
  words/                      the screen reader's words files (app/web/words, from app/words.tsv)
  install/index.html          fm1-base's web installer (base/web/installer.html, with fm1ports.js, fm1pkg.js, fm1ota.js and
                              the package's metadata inlined; Chrome or Edge, Web MIDI)
  manual/index.html, img/     the manual (fm1-base's tools/manual_html.py, from docs/MANUAL.md)
  firmware/aspen-VERSION.fwsc the package the installer writes; also the download

  tools/make_pages.py app/build/aspen-0.9.8.fwsc 0.9.8 OUT_DIR

The package must be a release build (./build.sh --release X.Y): its identity, FM-1_7XXYYZZ, is what
the installer checks the download against and what the FM-1 reports after the install."""
import hashlib
import html
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
BASE = SRC / "base"
sys.path.insert(0, str(BASE / "tools"))
from make_site import MBOOT_VERSION, product_of, read_conf, strip_module  # noqa: E402  (fm1-base's: the package format)

REPO = "https://github.com/SalteeDog/mvave-fm1-garden"

LANDING = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Aspen Breeze · An ambient garden for the FM-1</title>
<meta name="description" content="A generative ambient machine for the M-VAVE FM-1, inspired by Brian Eno's Music for Airports: breathing voices, bells on tape loops of unequal length, a slow tide.">
<meta name="theme-color" content="#f7f2e8">
<style>
/* Aspen Breeze's own palette: birch paper, aspen-leaf green, autumn amber and ink; distinct from AMB-1's
   Ambient 1 paper, moss and river colours */
:root { --paper: #f7f2e8; --sheet: #e8ddc8; --leaf: #cfe0b9; --amber: #e0ad55; --amber-2: #8a5418;
        --ink: #20312a; --muted: #4f6256; --rule: #c9b99d; color-scheme: light; }
/* --amber-2 and --muted are dark enough for text on the paper and the cards (4.5:1 or better) */
body { background: var(--paper); color: var(--ink); margin: 0; padding-inline: 16px; padding-block: 48px 64px;
       font: 400 17px/1.6 "Helvetica Neue", Helvetica, Arial, sans-serif; }
main { max-width: 42rem; margin: 0 auto; }
h1 { font-size: 3rem; font-weight: 300; line-height: 1; letter-spacing: .06em; margin: 0 0 .3rem; }
.sub { text-transform: uppercase; letter-spacing: .08em; font-size: .9rem; margin: 0 0 1.2rem; padding-bottom: .8rem; border-bottom: 1px solid var(--ink); }
h2 { font-size: 1.1rem; font-weight: 400; text-transform: uppercase; letter-spacing: .06em; margin: 2.4rem 0 .6rem;
     padding-top: .6rem; border-top: 1px solid var(--ink); }
.lede { font-size: 1.15rem; margin: 0 0 1.6rem; max-width: 36rem; }
.shots { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 12px; margin: 0 0 1.8rem; }
.shots img { width: 100%; height: auto; image-rendering: pixelated; border: 1px solid var(--ink); }
.ways { display: grid; gap: 10px; margin: 0 0 1rem; }
.ways a { display: block; text-decoration: none; color: var(--ink); background: var(--sheet); border: 1px solid var(--ink); padding: 12px 16px; }
.ways a:first-child { background: var(--amber); }
.ways a:hover, .ways a:focus-visible { background: var(--leaf); }
.ways a:focus-visible { outline: 3px solid var(--ink); outline-offset: 2px; }
a:focus-visible { outline: 2px solid var(--ink); outline-offset: 2px; }
.ways strong { font-weight: 400; font-size: 1.15rem; text-transform: uppercase; letter-spacing: .05em; display: block; }
.ways span { color: var(--muted); font-size: .95rem; }
.ways a:first-child span { color: var(--ink); }
.ways em.v { font-style: normal; text-transform: none; letter-spacing: 0; }
ul.garden { padding-left: 1.2rem; margin: 0 0 1rem; }
ul.garden li { margin: 0 0 .4rem; }
ul.garden li::marker { color: var(--amber-2); }
p.small { color: var(--muted); font-size: .9rem; }
a { color: var(--ink); text-decoration-color: var(--amber-2); text-decoration-thickness: 2px; text-underline-offset: 3px; }
code { font-size: .9em; }
</style>
</head>
<body>
<main>
<h1>Aspen Breeze</h1>
<p class="sub">An ambient garden for the M-VAVE FM-1</p>
<p class="lede">Aspen Breeze is a generative ambient machine, inspired by Brian Eno's <i>Music for Airports</i>. Switch
it on and it starts playing by itself. You don't perform it so much as tend it: pick a piece and a scale, take
notes out, put them back, and let it grow.</p>
<div class="shots">
  <img src="img/screen-splash.png" width="240" height="240" alt="Aspen Breeze's startup screen">
  <img src="img/screen-garden.png" width="240" height="240" alt="Aspen Breeze's screen: Immortality on the Landscape page at dusk, the chord Dm7, the flock, the level bars and the pulse rings">
  <img src="img/screen-live2-space.png" width="240" height="240" alt="Aspen Breeze's Live 2 Space bank: Spread, Wander, USB channel and division">
  <img src="img/screen-voices.png" width="240" height="240" alt="Aspen Breeze's screen: the piece Identity, F Lydian, the chord FM7, the sung Voices">
</div>
<nav class="ways" aria-label="Get Aspen Breeze">
  <a href="emu/"><strong>Try it in the browser</strong><span>Listen right here, and play it with a mouse, a touch screen or the keyboard. It runs the same code as the FM-1, so you don't need one.</span></a>
  <a href="install/"><strong>Install <em class="v">v__VERSION__</em></strong><span>Connect your FM-1 by USB and install from Chrome or Edge. There's nothing to install on your computer.</span></a>
  <a href="manual/"><strong>Manual</strong><span>Get started in a few minutes, then read about everything else.</span></a>
  <a href="firmware/__PKG__"><strong>Download <em class="v">__PKG__</em></strong><span>For the command-line installer: <code>python3 base/tools/fm1_install.py __PKG__</code></span></a>
  <a href="__REPO__"><strong>Source</strong><span>On GitHub under MPL-2.0. Built on fm1-base and felucca-bsp, which grew out of Felucca by Hügelton Instruments.</span></a>
</nav>

<h2>The garden</h2>
<ul class="garden">
  <li>The <b>pad</b> is four breathing voices, a Rhodes or sung voices. Each one swells and fades on its own cycle, so the chord forms and dissolves, and now and then it drifts to another chord in the scale.</li>
  <li>Soft FM <b>bells</b> play from four tape loops 13, 17, 23 and 29 beats long. The loops slide against each other, so the melody never quite repeats.</li>
  <li>The <b>bass</b> plays the chord's root, low and gliding.</li>
  <li>The <b>pulse</b> is a thump and two hats on Euclidean patterns of 16, 12 and 7 steps.</li>
  <li>The <b>space</b> is a tape echo, a long tape loop and a plate reverb, and it's most of what you hear. Press REC to freeze the chord and let the reverb ring on forever.</li>
</ul>
<p>Choose from eight pieces, and each one remembers how you left it. The keys are the scale: press one to take
its note out or put it back. A slow tide between sparse and full, with rests now and then, keeps it moving for
hours. The bells have five instruments, and the factory pieces each choose one. An optional drone layer grows a low bed under the chord.</p>
<p><b>New in Aspen Breeze:</b> four organisms with their own routings, seeds and stereo placement on the
Layer Engine pages; a shared Event Tones engine; Matrix interactions; the Clock page; and the Drone layer.
The <a href="manual/#s2">manual's What's new section</a> lists them all.</p>
<p class="small">To go back to the official firmware, use "Back to the stock firmware" in the installer, or
M-VAVE's own updater, M-UPGRADE, from <a href="https://www.m-vave.com/download">m-vave.com/download</a>.
M-VAVE and FM-1 are trademarks of their owners. Aspen Breeze is not affiliated with M-VAVE or Brian Eno.
AMB-1, the instrument Aspen Breeze grew from, was created by Charles Vestal; Aspen Breeze is developed by
Kieran Walsh. Aspen Breeze is a fork of AMB-1, maintained at SalteeDog/mvave-fm1-garden.</p>
</main>
</body>
</html>
"""

# The manual is fm1-base's page; this restyle gives Aspen Breeze its own palette, distinct from AMB-1's
# Ambient 1 paper/moss/river scheme. The selectors are fm1-base's, only the colours change.
MANUAL_THEME = """<meta name="theme-color" content="#f7f2e8">
<style>
:root {
  --paper: #f7f2e8; --sheet: #e8ddc8; --rule: #c9b99d; --ink: #20312a; --muted: #4f6256;
  --hot: #b3671c; --hot-t: #f2dfc2; --cool: #6d8b5a; --cool-t: #dfe7cf;
  --hot-ink: #7c4918;
}
body { background: var(--paper); }
</style>"""


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_7\d{6}", product):
        raise SystemExit(f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"aspen-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    if out.exists():
        shutil.rmtree(out)
    for d in ("install", "manual", "firmware"):
        (out / d).mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    # the installer: fm1-base's page, filled in from app/fm1.toml
    conf = read_conf(SRC / "app" / "fm1.toml")
    page = (BASE / "web" / "installer.html").read_text(encoding="utf-8")
    lib = "\n".join(strip_module((BASE / "web" / f).read_text(encoding="utf-8"))   # (fm1ota.js asks fm1ports.js's)
                    for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
    # m-bootloader (MIT), which the installer offers to install after Aspen Breeze, with its licence (as fm1-base's make_site)
    boot = BASE / "web" / "m-bootloader" / f"fm1-uboot-{MBOOT_VERSION}.fwsc"
    boot_name = f"m-bootloader-{MBOOT_VERSION}.fwsc"
    shutil.copy(boot, out / "firmware" / boot_name)
    shutil.copy(BASE / "web" / "m-bootloader" / "LICENSE", out / "firmware" / "m-bootloader-LICENSE.txt")
    meta = json.dumps({"version": version, "product": product, "pkg": "../firmware/" + name,
                       "backup": bool(conf.get("backup")),
                       "boot": {"pkg": "../firmware/" + boot_name, "version": MBOOT_VERSION,
                                "sha256": hashlib.sha256(boot.read_bytes()).hexdigest()}})
    for mark in ("/*LIB*/", "/*META*/", "/*APP*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"base/web/installer.html must contain {mark} once")
    for key, val in (("NAME", "Aspen Breeze"), ("REPO", REPO), ("REPO_SHORT", re.sub(r"^https?://", "", REPO)),
                     ("LICENSE", conf.get("licence", "MPL-2.0")), ("CREDITS", " " + conf.get("credits", ""))):
        page = page.replace("{{" + key + "}}", val)
    # the firmware's own steps around an install (fm1.toml install_app; base/web/installer.html APP): Aspen Breeze has none
    app_js = (SRC / "app" / conf["install_app"]).read_text(encoding="utf-8") if conf.get("install_app") else "null"
    (out / "install" / "index.html").write_text(page.replace("/*LIB*/", lib).replace("/*META*/", meta)
                                                .replace("/*APP*/", app_js), encoding="utf-8")
    # the manual (a complete page; its images beside it)
    subprocess.run([sys.executable, str(BASE / "tools" / "manual_html.py"), str(SRC / "docs" / "MANUAL.md"),
                    str(out / "manual" / "index.html"), "--name", "Aspen Breeze", "--repo", REPO,
                    "--tagline", conf.get("tagline", "")], check=True, capture_output=True)
    manual = out / "manual" / "index.html"
    page = manual.read_text(encoding="utf-8")
    if "</head>" not in page:
        raise SystemExit(f"{manual}: no </head>")
    manual.write_text(page.replace("</head>", MANUAL_THEME + "</head>", 1), encoding="utf-8")
    shutil.copytree(SRC / "docs" / "img", out / "manual" / "img")
    # the landing page and its screenshots
    shutil.copytree(SRC / "docs" / "img", out / "img")
    (out / "index.html").write_text(LANDING.replace("__VERSION__", html.escape(version)).replace("__PKG__", name)
                                    .replace("__REPO__", REPO), encoding="utf-8")
    emu = SRC / "app" / "build" / "emu"
    if not (emu / "app.wasm").exists():
        raise SystemExit("no app/build/emu/app.wasm: run ./build.sh --web (needs Emscripten)")
    shutil.copytree(emu, out / "emu")
    # the screen reader's words files (fm1-reader): every one ever made, for the devices that point at them
    shutil.copytree(SRC / "app" / "web" / "words", out / "words")
    shutil.copytree(BASE / "web" / "fonts", out / "fonts")   # the emulator's fonts (../fonts/fonts.css, fm1-base 61ab59e)
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html, install/ ({product}), manual/, emu/, words/, firmware/{name} ({len(raw)} B)")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
