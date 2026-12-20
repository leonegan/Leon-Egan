"""Turn source recordings into the plugin's embedded samples.

Reads tools/samples_manifest.json:
  [{"category": "cheer", "src": "/path/file.wav", "name": "stadium-applause",
    "author": "...", "license": "CC0 1.0", "url": "..."}, ...]
Writes Samples/<category>__<name>.ogg (44.1 kHz, trimmed, ogg q5) and CREDITS.md.
Usage: python prepare_samples.py
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, "tools", "samples_manifest.json")
OUT = os.path.join(ROOT, "Samples")
MAX_SECONDS = {"bed": 80, "cheer": 40, "applause": 25, "shout": 7, "whistle": 4, "clap": 1}


def main():
    entries = json.load(open(MANIFEST))
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        if f.endswith(".ogg"):
            os.remove(os.path.join(OUT, f))

    credits = ["# Sample credits", "",
               "Every crowd recording in DropCrowd is free to use (CC0 / public domain).",
               "Thank you to the recordists below.", "",
               "| File | Author | Licence | Source |", "|---|---|---|---|"]
    for e in entries:
        cat = e["category"]
        dst = os.path.join(OUT, f"{cat}__{e['name']}.ogg")
        trim = "silenceremove=start_periods=1:start_threshold=-50dB," if cat in ("whistle", "clap") else ""
        norm = "" if cat in ("shout", "whistle", "clap") else ",loudnorm=I=-20:TP=-2:LRA=15"
        af = f"{trim}highpass=f=60,atrim=end={MAX_SECONDS.get(cat, 30)}{norm}"
        seek = []
        if "start" in e: seek += ["-ss", str(e["start"])]
        if "end" in e: seek += ["-to", str(e["end"])]
        cmd = ["ffmpeg", "-v", "error", "-y", *seek, "-i", e["src"], "-af", af, "-ar", "44100", "-ac", "2",
               "-c:a", "libvorbis", "-q:a", "5", dst]
        subprocess.run(cmd, check=True)
        credits.append(f"| {os.path.basename(dst)} | {e.get('author', '')} | {e['license']} | {e.get('url', '')} |")
        print("ok", os.path.basename(dst))

    with open(os.path.join(ROOT, "CREDITS.md"), "w") as f:
        f.write("\n".join(credits) + "\n")


if __name__ == "__main__":
    sys.exit(main())
