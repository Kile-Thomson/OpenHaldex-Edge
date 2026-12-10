# PlatformIO extra script (pre): build the LittleFS image from a packed copy
# of data/ instead of data/ itself. data/ is never touched.
#
# ESPAsyncWebServer serves "<file>.gz" with Content-Encoding: gzip whenever
# "<file>" is missing (both serveStatic and beginResponse(fs, path)), so the
# web UI works unchanged while taking far less flash and Wi-Fi airtime. The
# files are compressed byte-for-byte - no minifying, so nothing in the
# JavaScript can break.
#
# What the packed copy holds:
# - version.json plain: the firmware reads it directly (readFsVersion).
# - index.html plain, with its app.js script tag pointed at ui.js?v=<FW_VERSION>.
# - the real script gzipped as ui.js.gz.
# - a small plain app.js stub. Edge v9.01 firmware (and upstream V11.00.2 or
#   older) keeps an uploaded web UI only when it holds files named exactly
#   "/index.html" and "/app.js", and the guided OTA flashes the web UI BEFORE
#   the firmware; without the stub the image is wiped and the unit falls to
#   the recovery page. Nothing loads the stub.
# - sw.js lists /ui.js instead of /app.js, and its cache name carries the
#   firmware version, so phones drop the old cached shell.
# - every other text file gzipped. Text files get LF line endings first, so a
#   Windows checkout (CRLF) packs the same bytes as git and the CI build.
# Images are already compressed, so they are copied as they are.
import gzip
import json
import os
import re
import shutil

Import("env")  # noqa: F821  (provided by PlatformIO/SCons)

COMPRESS = (".html", ".js", ".css", ".json", ".svg", ".webmanifest", ".txt")
KEEP_PLAIN = {"version.json", "index.html"}  # files the firmware looks for by name
UI_SCRIPT = "ui.js"  # the real script's name in the packed copy

APP_JS_STUB = (
    b"// Placeholder, not the web UI. The real script is ui.js (stored as ui.js.gz).\n"
    b"// Edge v9.01 firmware keeps a new web UI image during an OTA only when the image\n"
    b"// holds files named exactly /index.html and /app.js, so this stub stays in it.\n"
    b"// index.html loads ui.js; nothing loads this file.\n"
)

# <script ... src="app.js" / "./app.js" / "/app.js" with an optional ?v= query
SCRIPT_TAG_RE = re.compile(r'(<script\b[^>]*\bsrc=["\'])(\./|/)?app\.js(\?v=[^"\']*)?(["\'])', re.I)
SW_APP_RE = re.compile(r'(["\'])/app\.js\1')
SW_CACHE_RE = re.compile(r'(const\s+CACHE\s*=\s*["\'])openhaldex-shell-[^"\']*(["\'])')

project = env.subst("$PROJECT_DIR")  # noqa: F821
src = env.subst("$PROJECT_DATA_DIR")  # noqa: F821
out = os.path.join(env.subst("$BUILD_DIR"), "data_gz")  # noqa: F821


def fail(msg):
    print("gzip_webui: ERROR: " + msg)
    env.Exit(1)  # noqa: F821


def fw_version():
    ver_h = os.path.join(project, "include", "OpenHaldexC6_ver.h")
    with open(ver_h, "r", encoding="utf-8", errors="replace") as f:
        m = re.search(r'#define\s+FW_VERSION\s+"([^"]+)"', f.read())
    if not m:
        fail("FW_VERSION not found in include/OpenHaldexC6_ver.h")
    return m.group(1)


def to_lf(data):
    return data.replace(b"\r\n", b"\n")


def pack(data):
    # mtime=0 keeps the image reproducible from the same sources
    return gzip.compress(data, compresslevel=9, mtime=0)


if os.path.isdir(src):
    version = fw_version()
    try:
        with open(os.path.join(src, "version.json"), "rb") as f:
            fs_ver = json.loads(f.read().decode("utf-8")).get("fs")
        if fs_ver != version:
            print("gzip_webui: WARNING: data/version.json fs %s != FW_VERSION %s" % (fs_ver, version))
    except (OSError, ValueError) as e:
        print("gzip_webui: WARNING: cannot read data/version.json (%s)" % e)

    if not os.path.isfile(os.path.join(src, "app.js")):
        fail("data/app.js is missing")
    if os.path.exists(os.path.join(src, UI_SCRIPT)) or os.path.exists(os.path.join(src, UI_SCRIPT + ".gz")):
        fail("data/%s already exists; the packed copy writes that name" % UI_SCRIPT)

    shutil.rmtree(out, ignore_errors=True)
    before = after = 0
    for root, _dirs, files in os.walk(src):
        rel = os.path.relpath(root, src)
        dest_dir = os.path.normpath(os.path.join(out, rel))
        os.makedirs(dest_dir, exist_ok=True)
        top = rel == "."
        for name in files:
            path = os.path.join(root, name)
            with open(path, "rb") as f:
                data = f.read()
            before += len(data)
            text = name.lower().endswith(COMPRESS)
            if text:
                data = to_lf(data)

            if top and name == "app.js":
                packed = pack(data)
                with open(os.path.join(dest_dir, UI_SCRIPT + ".gz"), "wb") as f:
                    f.write(packed)
                with open(os.path.join(dest_dir, "app.js"), "wb") as f:
                    f.write(APP_JS_STUB)
                after += len(packed) + len(APP_JS_STUB)
                continue

            if top and name == "index.html":
                html, n = SCRIPT_TAG_RE.subn(
                    lambda m: "%s./%s?v=%s%s" % (m.group(1), UI_SCRIPT, version, m.group(4)),
                    data.decode("utf-8"))
                if n == 0:
                    fail("data/index.html has no <script src=\"app.js...\"> tag to point at %s. "
                         "Fix index.html or tools/gzip_webui.py." % UI_SCRIPT)
                data = html.encode("utf-8")

            if top and name == "sw.js":
                js = data.decode("utf-8")
                js, n_app = SW_APP_RE.subn(lambda m: "%s/%s%s" % (m.group(1), UI_SCRIPT, m.group(1)), js)
                js, n_cache = SW_CACHE_RE.subn(
                    lambda m: "%sopenhaldex-shell-%s%s" % (m.group(1), version, m.group(2)), js)
                if n_app == 0 or n_cache == 0:
                    fail("data/sw.js: expected a \"/app.js\" shell entry and const CACHE = \"openhaldex-shell-...\" "
                         "(found %d and %d)" % (n_app, n_cache))
                data = js.encode("utf-8")

            if text and name not in KEEP_PLAIN:
                packed = pack(data)
                with open(os.path.join(dest_dir, name + ".gz"), "wb") as f:
                    f.write(packed)
                after += len(packed)
            else:
                with open(os.path.join(dest_dir, name), "wb") as f:
                    f.write(data)
                after += len(data)
    env.Replace(PROJECT_DATA_DIR=out)  # noqa: F821
    print("gzip_webui: web UI %d -> %d bytes, script %s?v=%s (%s)" % (before, after, UI_SCRIPT, version, out))
