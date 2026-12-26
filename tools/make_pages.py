#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
"""Make the Aspen Breeze site for GitHub Pages (https://salteedog.github.io/mvave-fm1-garden/):

Links to the source point at the generative-instrument branch.

  index.html                  what Aspen Breeze is, and the ways in: try, install, manual, download, source
  img/                        screenshots (docs/img)
  emu/                        Aspen Breeze in the browser (app/build/emu, from ./build.sh --web)
  words/                      the screen reader's words files (app/web/words, from app/words.tsv)
  install/index.html          fm1-base's web installer (base/web/installer.html, with fm1ports.js, fm1pkg.js, fm1ota.js and
                              the package's metadata inlined; Chrome or Edge, Web MIDI)
  manual/index.html, img/     the manual (fm1-base's tools/manual_html.py, from docs/MANUAL.md)
  firmware/aspen-VERSION.fwsc the package the installer writes; also the download

  tools/make_pages.py app/build/aspen-0.9.8.fwsc 0.9.8 OUT_DIR

The package must be a release build (./build.sh --release X.Y): its identity from fm1.toml (FM-1_7260908 for
0.9.8) is what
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

REPO = "https://github.com/SalteeDog/mvave-fm1-garden/tree/generative-instrument"

LANDING = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Aspen Breeze · A generative musical ecosystem for the M-VAVE FM-1</title>
<meta name="description" content="Aspen Breeze is a generative ambient instrument for the M-VAVE FM-1, built around four independent musical organisms that listen, respond and evolve.">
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
.sub { font-size: 1.15rem; font-weight: 400; letter-spacing: .01em; margin: 0 0 1.2rem; padding-bottom: .8rem; border-bottom: 1px solid var(--ink); }
h2 { font-size: 1.35rem; font-weight: 400; letter-spacing: .01em; margin: 2.8rem 0 .7rem;
     padding-top: .8rem; border-top: 1px solid var(--ink); }
.lede { font-size: 1.15rem; margin: 0 0 1.6rem; max-width: 36rem; }
.shots { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 12px; margin: 0 0 1.8rem; }
.shots img { width: 100%; height: auto; image-rendering: pixelated; border: 1px solid var(--ink); }
.actions { margin: 0 0 1.8rem; font-size: 1.05rem; }
a:focus-visible { outline: 2px solid var(--ink); outline-offset: 2px; }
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
<p class="sub">A generative musical ecosystem for the M-VAVE FM-1</p>
<p class="lede">Aspen Breeze is an ambient instrument built around four independent musical organisms. Each has its
own musical identity, its own behaviour and its own way of evolving. They generate music independently, but they can
also listen to one another and respond.</p>
<p>Inspired by Brian Eno's generative approach to music, Aspen Breeze is not a conventional synthesizer or
sequencer. It is a small musical ecosystem. You establish the conditions, introduce relationships and let the music
develop.</p>
<nav class="actions" aria-label="Get Aspen Breeze">
  <a href="emu/"><strong>Try it in the browser</strong></a> ·
  <a href="install/"><strong>Install on your FM-1</strong></a> ·
  <a href="manual/"><strong>Read the manual</strong></a> ·
  <a href="__REPO__"><strong>Source code</strong></a>
</nav>
<div class="shots">
  <img src="img/screen-splash.png" width="240" height="240" alt="Aspen Breeze's startup screen">
  <img src="img/screen-garden.png" width="240" height="240" alt="Aspen Breeze's screen: Immortality on the Landscape page at dusk, the chord Dm7, the flock, the level bars and the pulse rings">
  <img src="img/screen-live2-space.png" width="240" height="240" alt="Aspen Breeze's Live 2 Space bank: Spread, Wander, USB channel and division">
  <img src="img/screen-voices.png" width="240" height="240" alt="Aspen Breeze's screen: the piece Identity, F Lydian, the chord FM7, the sung Voices">
</div>

<h2>The organisms</h2>
<p>Four organisms form the heart of Aspen Breeze: Pad, Bells, Bass and Pulse.</p>
<p>Each has its own pitch and envelope character, and its own controls for Activity, Probability, Density and Motion.
They decide when to make events, how often to act and how their musical habits change over time.</p>
<p>You can let them run freely, make them sparse and restrained, or encourage them to become more restless. Each can
have its own seed, stereo position and output routing.</p>
<p>They are independent, but they don't have to be isolated.</p>

<h2>A musical relationship is more than a sequence</h2>
<p>The Matrix lets each organism listen to the other three. Instead of simply playing alongside one another, they can
form relationships.</p>
<p>An organism can imitate, complement, avoid, reinforce, compete, synchronise or respond to another. These
relationships are directional: the organism listening decides how to react when it receives an event from a source.</p>
<p>A reaction is a new event generated by the listener. It carries the listener's own musical identity, rather than
simply copying the source's sound.</p>
<p>So when Bells listens to Pad, for example, a Pad event can provoke a new Bells event. The relationship determines the
nature and timing of the response; Bells supplies its own sonic character.</p>
<p>The result is a system of musical cause and effect, with each organism contributing both its own activity and its
responses to the others.</p>

<h2>The Event Engine</h2>
<p>The Event Engine is an additional, shared tone generator. It can receive events from the organisms as well as the
reactions created by the Matrix.</p>
<p>Its own timbre, shape and tone controls provide a further sonic voice, separate from the original Pad, Bells, Bass
and Pulse layers. Each organism can decide where its events are sent: to its original sound layer, the Event Engine,
USB MIDI, or a combination.</p>
<p>This makes it possible to build a piece from several overlapping kinds of activity: the original sound layers,
additional event tones and the more intricate patterns created by organism interactions.</p>

<h2>The original garden, extended</h2>
<p>Aspen Breeze retains the musical foundation of AMB-1, while extending it into a more flexible generative
instrument.</p>
<ul class="garden">
  <li><b>Pad:</b> Breathing voices that swell and fade, allowing chords to form and dissolve.</li>
  <li><b>Bells:</b> Soft FM tones moving through loops of different lengths.</li>
  <li><b>Bass:</b> A low, gliding foundation that follows the harmony.</li>
  <li><b>Pulse:</b> Quiet Euclidean percussion, with patterns that move against one another.</li>
  <li><b>Drone:</b> An optional sustained layer that follows the chord.</li>
  <li><b>Space:</b> Tape-inspired echo, a long loop and plate reverb create the atmosphere around everything.</li>
</ul>
<p>Choose a piece and a scale, remove or restore notes, adjust the behaviour of the organisms and let the music
evolve.</p>

<h2>Shape the ecosystem</h2>
<p>Aspen Breeze gives you control over how the system behaves without requiring you to compose every note.</p>
<ul class="garden">
  <li>Adjust each organism's activity, probability, density and motion.</li>
  <li>Control how quickly its habits evolve.</li>
  <li>Give organisms individual seeds for repeatable variations.</li>
  <li>Set their stereo spread and movement.</li>
  <li>Define relationships in the Matrix.</li>
  <li>Control the Event Engine's clock divisions and transport behaviour.</li>
  <li>Route events to the original layers, the Event Engine or USB MIDI.</li>
  <li>Build a piece on the Compose page from a mood, speed, key, textures, Bell voice and silences.</li>
</ul>
<p>The eight factory pieces provide different starting points, but each remembers your changes.</p>

<h2>An instrument to tend, not a performance to play</h2>
<p>Switch it on and the garden begins to grow. You can leave it alone, or intervene: change a relationship, quiet an
organism, alter the scale or redirect its events.</p>
<p>There is no fixed arrangement to complete. The interest comes from the interactions, the changing patterns and the
unexpected music that emerges from a small set of rules.</p>
<p>Aspen Breeze is a generative ambient instrument for exploring that space between composition and emergence.</p>
<p><strong>Built on AMB-1, extended by Aspen Breeze.</strong></p>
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
MANUAL_THEME = """<meta name="theme-color" content="#f4efe4">
<style>
:root {
  --paper: #f4efe4; --sheet: #e4ddcb; --rule: #c5b99f; --ink: #16302a; --muted: #4b6157;
  --hot: #b05a12; --hot-t: #efd9bb; --cool: #6f8f5a; --cool-t: #dbe5ca;
  --hot-ink: #7a3f10;
}
body { background: var(--paper); }
.site { background: var(--ink); color: var(--paper); border-bottom: 0; padding: .8rem 1rem;
        border-radius: 0 0 6px 6px; }
.site .home, .site nav a { color: var(--paper); }
.site .home:hover, .site nav a:hover { color: var(--hot-t); background: none; }
.site nav a[aria-current] { color: var(--hot-t); }
.site a:focus-visible { outline-color: var(--paper); }
h2 { border-top-color: var(--hot); }
</style>"""


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    conf = read_conf(SRC / "app" / "fm1.toml")
    product = product_of(raw)
    identity = conf.get("identity")
    pattern = re.escape(identity) if identity else re.escape(conf.get("id_prefix", "FM-1_0")) + r"\d{6}"
    if not re.fullmatch(pattern, product):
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
    emu_page = out / "emu" / "index.html"             # build.py names the browser page from fm1.toml's file name;
    if emu_page.exists():                             # show the product's title there instead
        page = emu_page.read_text(encoding="utf-8")
        old_ac = '    const ac = new AudioContext({ sampleRate: 44100, latencyHint: "interactive" });\n'
        new_ac = (
            '    let ac;\n'
            '    try {\n'
            '        ac = new AudioContext({ sampleRate: 44100, latencyHint: "interactive" });\n'
            '    } catch (e) {\n'
            '        ac = new AudioContext({ latencyHint: "interactive" });\n'
            '    }\n'
            '    if (ac.state === "suspended") ac.resume().catch(() => {});\n'
        )
        old_ready = '    await ready;\n'
        new_ready = ('    await Promise.race([ready, new Promise((_, rej) => setTimeout(() => rej('
                     'new Error("The audio worklet did not start; reload the page or try another browser.")), '
                     '12000))]);\n')
        if old_ac not in page or old_ready not in page:
            raise SystemExit(f"{emu_page}: start-up code changed; update the site's audio fallback")
        page = page.replace(old_ac, new_ac, 1).replace(old_ready, new_ready, 1)
        emu_page.write_text(page.replace(conf["name"], conf.get("title", conf["name"])), encoding="utf-8")
    # the screen reader's words files (fm1-reader): every one ever made, for the devices that point at them
    shutil.copytree(SRC / "app" / "web" / "words", out / "words")
    shutil.copytree(BASE / "web" / "fonts", out / "fonts")   # the emulator's fonts (../fonts/fonts.css, fm1-base 61ab59e)
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html, install/ ({product}), manual/, emu/, words/, firmware/{name} ({len(raw)} B)")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
