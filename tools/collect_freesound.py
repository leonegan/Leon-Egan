"""Collect CC0 crowd recordings from Freesound search pages (no API key needed).

Only results filtered to license "Creative Commons 0" are taken. Downloads the
HQ preview MP3 of each pick and writes a manifest (id, title, author, url) used
for CREDITS.md.

Usage: python collect_freesound.py <out_dir>
"""
import html
import json
import os
import re
import sys
import time
import urllib.parse
import urllib.error
import urllib.request

UA = "Mozilla/5.0 (Macintosh) DropCrowd-sample-collector"

QUERIES = {
    "bed": ["nightclub crowd", "club crowd ambience", "concert crowd ambience", "crowd murmur", "party crowd",
            "bar crowd", "crowd waiting concert", "crowd chatter"],
    "cheer": ["crowd cheer", "concert cheer", "crowd roar", "audience cheering", "crowd cheering concert",
              "festival crowd cheer", "crowd scream concert", "crowd excited"],
    "shout": ["woo", "whoo hoo", "yeah shout", "whoop", "cheer single person", "excited scream", "woohoo",
              "man cheer", "woman cheer", "girl scream excited"],
    "whistle": ["whistle cheer", "finger whistle", "wolf whistle", "whistling crowd"],
    "clap": ["applause", "crowd clapping", "clapping rhythm crowd", "audience applause"],
}

PLAYER = re.compile(r'<div\s+class="bw-player"(.*?)tabindex', re.S)
ATTR = re.compile(r'data-([a-z0-9-]+)="([^"]*)"')


class Refused(Exception):
    pass


def fetch(url):
    """One polite request. Stops everything if the site refuses (403/429)."""
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    try:
        return urllib.request.urlopen(req, timeout=60).read()
    except urllib.error.HTTPError as e:
        if e.code in (403, 429):
            raise Refused(f"site refused with HTTP {e.code}")
        print("  skip", e, file=sys.stderr)
        return None


def search(q, page):
    params = {
        "q": q,
        "f": 'license:"Creative Commons 0"',
        "s": "Downloads (most first)",
        "page": str(page),
    }
    raw = fetch("https://freesound.org/search/?" + urllib.parse.urlencode(params))
    if not raw:
        return []
    out = []
    for m in PLAYER.finditer(raw.decode("utf-8", "replace")):
        a = dict(ATTR.findall(m.group(1)))
        if "sound-id" not in a:
            continue
        out.append({
            "id": int(a["sound-id"]),
            "user": html.unescape(a.get("username", "")),
            "title": html.unescape(a.get("title", "")),
            "duration": float(a.get("duration", 0) or 0),
            "downloads": int(a.get("num-downloads", 0) or 0),
            "preview": a.get("mp3", "").replace("-lq.mp3", "-hq.mp3"),
        })
    return out


def main(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, "candidates.json")
    manifest = json.load(open(path)) if os.path.exists(path) else {}
    done = set(manifest.get("_done_queries", []))
    try:
        for cat, queries in QUERIES.items():
            seen = {r["id"]: r for r in manifest.get(cat, [])}
            for q in queries:
                if f"{cat}:{q}" in done:
                    continue
                for r in search(q, 1):
                    r["query"] = q
                    seen.setdefault(r["id"], r)
                done.add(f"{cat}:{q}")
                manifest[cat] = sorted(seen.values(), key=lambda r: -r["downloads"])
                manifest["_done_queries"] = sorted(done)
                with open(path, "w") as f:
                    json.dump(manifest, f, indent=1)
                time.sleep(6.0)   # be gentle with the site
            print(f"{cat}: {len(seen)} candidates")
    except Refused as e:
        print("stopped:", e, "- progress saved, try again later")


if __name__ == "__main__":
    main(sys.argv[1])
