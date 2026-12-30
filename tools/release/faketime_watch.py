#!/usr/bin/env python3
"""faketime_watch.py: a link whose export and image stamps are a second apart.

LINK writes the .exp early and the image at the end; a running clock puts
both stamps in the same second on a fast machine. Instead, libfaketime
reads its time from a file (FAKETIME_TIMESTAMP_FILE, FAKETIME_NO_CACHE=1):
the file holds the export stamp until the .exp appears in the output
folder, then the watcher rewrites it to the image stamp. Only the two
stamps are evidence; how long the link took between them is not.
"""
import os
import re
import shutil
import sys
import tempfile
import threading
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))
import build_dsp  # noqa: E402


def libfaketime():
    """The path of libfaketime.so.1, as the faketime program preloads it."""
    lib = os.environ.get("FAKETIME_LIB")
    if lib:
        return lib
    exe = shutil.which("faketime")
    if exe:
        m = re.search(rb"([\x21-\x7e]*/libfaketime\.so\.1)\x00", open(exe, "rb").read())
        if m and os.path.exists(m.group(1).decode()):
            return m.group(1).decode()
    for p in ("/usr/lib64/libfaketime.so.1", "/usr/lib/x86_64-linux-gnu/faketime/libfaketime.so.1",
              "/usr/lib/faketime/libfaketime.so.1", "/usr/local/lib/faketime/libfaketime.so.1"):
        if os.path.exists(p):
            return p
    sys.exit("faketime_watch.py: libfaketime.so.1 not found; set FAKETIME_LIB to its path")


def final_link(args, cwd, log, tool, exp, before, after, run=None):
    """Run a LINK call with the clock at BEFORE until EXP appears, then AFTER."""
    lib = libfaketime()
    if os.path.exists(exp):
        os.remove(exp)
    stamp = tempfile.NamedTemporaryFile("w", suffix=".faketime", delete=False)
    stamp.write(before + "\n")
    stamp.close()
    done = threading.Event()

    def watch():
        while not done.is_set():
            if os.path.exists(exp):
                with open(stamp.name, "w") as f:
                    f.write(after + "\n")
                return
            time.sleep(0.001)

    t = threading.Thread(target=watch)
    t.start()
    saved = dict(os.environ)
    os.environ.pop("FAKETIME", None)
    os.environ.update(LD_PRELOAD=lib, FAKETIME_TIMESTAMP_FILE=stamp.name,
                      FAKETIME_NO_CACHE="1", TZ="UTC", FAKETIME_DONT_FAKE_MONOTONIC="1")
    build_dsp.LINK_TIME = None
    try:
        return (run or build_dsp.run)(args, cwd, log, tool)
    finally:
        os.environ.clear()
        os.environ.update(saved)
        done.set()
        t.join()
        os.remove(stamp.name)