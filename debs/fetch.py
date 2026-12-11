#!/usr/bin/env python3
"""Resolve runtime/development packages from the Ubuntu noble index and unpack
them into ../sysroot. Used only to build and smoke-test in this container
(no root, no apt).  Usage: fetch.py pkg1 pkg2 ..."""
import re, os, sys, urllib.request

ROOT = os.path.dirname(os.path.abspath(__file__))
SYSROOT = os.path.join(ROOT, "..", "sysroot")
SKIP = {"libc6", "libc6-dev", "libc-bin", "base-files", "base-passwd", "dpkg",
        "debconf", "libgcc-s1", "gcc-14-base", "libstdc++6", "ubuntu-keyring",
        "mawk", "sysvinit-utils", "sysv-rc", "init-system-helpers", "tar", "perl-base",
        "libcrypt1", "libcrypt-dev", "sensible-utils", "debconf", "init-system-helpers",
        "libselinux1", "libsemanage-common", "libsemanage2", "usbutils", "udev",
        "libudev1", "libtlsh", "xml-core", "sgml-base"}

idx = {}
for f in os.listdir(ROOT):
    if not re.fullmatch(r"P-[a-z0-9]+", f):
        continue
    txt = open(os.path.join(ROOT, f), encoding="utf-8", errors="replace").read()
    for blk in txt.split("\n\n"):
        m = re.search(r"^Package: (\S+)", blk, re.M)
        fn = re.search(r"^Filename: (\S+)", blk, re.M)
        dp = re.search(r"^Depends: (.*)$", blk, re.M)
        if not (m and fn):
            continue
        deps = []
        if dp:
            for part in dp.group(1).split(","):
                name = part.strip().split(" ")[0].split("|")[0].strip()
                if name and not name.endswith(")"):
                    deps.append(name)
        idx.setdefault(m.group(1), (fn.group(1), deps))

args = sys.argv[1:]
if args and args[0] == "--all":
    SKIP = set()
    args = args[1:]
need, seen = list(args), set()
while need:
    p = need.pop()
    if p in seen or p in SKIP or p not in idx:
        continue
    seen.add(p)
    fn, deps = idx[p]
    need.extend(deps)
    out = os.path.join(ROOT, fn.split("/")[-1])
    if not os.path.exists(out):
        print("get", p, os.path.basename(fn), flush=True)
        try:
            urllib.request.urlretrieve("http://archive.ubuntu.com/ubuntu/" + fn, out)
        except Exception as e:
            print("  FAIL", p, e)
            continue
    os.system("dpkg-deb -x %s %s 2>/dev/null" % (out, SYSROOT))
print("packages:", len(seen))
