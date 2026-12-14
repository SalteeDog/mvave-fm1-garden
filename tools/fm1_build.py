#!/usr/bin/env python3
"""Run fm1-base's build.py, applying this app's optional release identity.

fm1-base builds a release identity as id_prefix + six version digits. The
Firmware Hub needs FM-1_ and 3 to 8 digits, so a three-digit prefix plus 0.9.8
would be nine digits. `identity` in app/fm1.toml sets the release identity
exactly; this wrapper patches a temporary copy of build.py so the base
submodule stays unmodified.
"""
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "base" / "tools" / "build.py"
APP = ROOT / "app"
ARGS = sys.argv[1:]
CONF = (APP / "fm1.toml").read_text(encoding="utf-8")
found = re.search(r'^identity\s*=\s*"([^"]+)"', CONF, re.M)
if not found:
    os.execv(sys.executable, [sys.executable, str(BUILD), str(APP), *ARGS])

source = BUILD.read_text(encoding="utf-8")
prefix_line = '    prefix = CONF.get("id_prefix", "FM-1_0")\n'
product_line = '        PRODUCT = prefix + "%02d%02d%02d" % (int(m[1]), int(m[2]), int(m[3] or 0))\n'
if prefix_line not in source or product_line not in source:
    raise SystemExit("fm1_build: base/tools/build.py changed; update the identity override")

check = (
    '    identity = CONF.get("identity")\n'
    '    if identity is not None and (not isinstance(identity, str) or '
    'not re.fullmatch(r"FM-1_\\d{3,8}", identity)):\n'
    '        raise SystemExit(f"fm1.toml identity {identity!r}: FM-1_ and 3 to 8 digits")\n'
)
source = source.replace(prefix_line, prefix_line + check, 1)
source = source.replace(
    product_line,
    '        PRODUCT = CONF.get("identity") or prefix + "%02d%02d%02d" % (int(m[1]), int(m[2]), int(m[3] or 0))\n',
    1,
)

temp = None
try:
    with tempfile.NamedTemporaryFile(
        "w", dir=BUILD.parent, prefix=".build-", suffix=".py", delete=False, encoding="utf-8"
    ) as f:
        f.write(source)
        temp = f.name
    sys.exit(subprocess.call([sys.executable, temp, str(APP), *ARGS]))
finally:
    if temp:
        os.unlink(temp)
