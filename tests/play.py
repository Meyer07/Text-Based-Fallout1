#!/usr/bin/env python3
"""Drive txtfallout through a scripted area visit and fight."""
import re
import subprocess
import sys

area = sys.argv[1] if len(sys.argv) > 1 else "subway"
talk = len(sys.argv) > 2 and sys.argv[2] == "talk"
markers = {
    "subway": "The last ghoul stops moving",
    "range": "The range goes quiet",
    "cells": "The wardens are down",
}

proc = subprocess.Popen(
    ["./txtfallout", "--no-color", "--seed", "7"],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE,
    stderr=subprocess.STDOUT, text=True, bufsize=1)

buf = ""
log = []
prompts = 0


def read_prompt():
    global buf
    while True:
        m = re.search(r"(?m)^> ", buf)
        if m:
            out = buf[:m.end()]
            buf = buf[m.end():]
            return out
        ch = proc.stdout.read(1)
        if not ch:
            return None
        buf += ch


def send(text):
    proc.stdin.write(text + "\n")
    proc.stdin.flush()


def menu_options(out):
    return re.findall(r"(?m)^\s*(\d+)\) (.+)$", out)


def choose(out):
    opts = menu_options(out)
    log.append(out)
    if "Target (0 to cancel):" in out:
        return "1"
    if "Attack (" in out:
        return "1"
    for num, label in opts:
        if label.startswith("Fight the"):
            return num
    if talk:
        for num, label in opts:
            if label.startswith("Talk to Razor"):
                return num
        for num, label in opts:
            if "The Blades seem to trust me now" in label:
                return num
        for num, label in opts:
            if label.startswith("End conversation"):
                return num
    for num, label in opts:
        if label.startswith("quit"):
            return "quit"
    return "quit"


won = False
while prompts < 120:
    out = read_prompt()
    if out is None:
        break
    prompts += 1
    if prompts == 1:
        send("2")           # load game
    elif prompts == 2:
        send("1")           # slot 1
    else:
        if markers.get(area, "") and markers[area] in out:
            won = True
        send(choose(out))
        if won:
            break

proc.terminate()
try:
    proc.wait(timeout=5)
except subprocess.TimeoutExpired:
    proc.kill()

text = "".join(log)
print(text[-4000:])
print("PROMPTS=%d WON=%s" % (prompts, won))
sys.exit(0 if won else 1)
