#!/usr/bin/env python3
"""Generate ASHFALL music cues with Google's Lyria models through the Gemini API
(the same models behind the AI Studio music playground).

  generate_music.py --list
  generate_music.py --print main_theme            # copy this text into AI Studio by hand
  generate_music.py --id main_theme --dry-run     # show the exact request, send nothing
  generate_music.py --id main_theme               # needs GEMINI_API_KEY
  generate_music.py --id main_theme --model lyria-3-clip-preview
  generate_music.py --all --model lyria-3-clip-preview

Models (from Google's Gemini API docs): lyria-3-clip-preview = 30 s clips, MP3;
lyria-3.5 = full-length songs, MP3 by default. Iterate with the clip model first.

STATUS: written from the public docs; not run against the live API in the authoring
sandbox (no network, no key). Check the first response by hand. Generated audio carries
an inaudible SynthID watermark; confirm Google's current terms before shipping it.
"""
import argparse
import base64
import datetime
import json
import os
import sys
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ENDPOINT = "https://generativelanguage.googleapis.com/v1beta/interactions"
DEFAULT_MODEL = "lyria-3.5"


def load_cues():
    with open(os.path.join(HERE, "cues.json"), encoding="utf-8") as f:
        data = json.load(f)
    return data["cues"], data["style_suffix"]


def full_prompt(cue, suffix):
    return cue["prompt"].rstrip() + " " + suffix


def find_audio(node):
    """Return base64 audio data found anywhere in an API response, or None."""
    if isinstance(node, dict):
        if "output_audio" in node and isinstance(node["output_audio"], dict):
            d = node["output_audio"].get("data")
            if isinstance(d, str):
                return d
        mime = str(node.get("mime_type") or node.get("mimeType") or "")
        if mime.startswith("audio") and isinstance(node.get("data"), str):
            return node["data"]
        for v in node.values():
            r = find_audio(v)
            if r:
                return r
    elif isinstance(node, list):
        for v in node:
            r = find_audio(v)
            if r:
                return r
    return None


def request_body(model, prompt):
    return {"model": model, "input": prompt}


def call_api(model, prompt, key):
    req = urllib.request.Request(
        ENDPOINT,
        data=json.dumps(request_body(model, prompt)).encode("utf-8"),
        headers={"Content-Type": "application/json", "x-goog-api-key": key},
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=300) as resp:
            return json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        raise SystemExit("HTTP %d from Gemini API: %s" % (e.code, e.read().decode("utf-8", "replace")[:800]))
    except urllib.error.URLError as e:
        raise SystemExit("Network error: %s" % e.reason)


def generate(cue, suffix, model, out_dir, key):
    prompt = full_prompt(cue, suffix)
    resp = call_api(model, prompt, key)
    b64 = find_audio(resp)
    if not b64:
        dump = os.path.join(out_dir, "%s.response.json" % cue["id"])
        with open(dump, "w", encoding="utf-8") as f:
            json.dump(resp, f, indent=2)
        raise SystemExit("No audio found in the response. Raw response saved to %s" % dump)
    os.makedirs(out_dir, exist_ok=True)
    stamp = datetime.datetime.utcnow().strftime("%Y%m%d-%H%M%S")
    base = "%s_%s_%s" % (cue["id"], model.replace(".", "_"), stamp)
    path = os.path.join(out_dir, base + ".mp3")
    with open(path, "wb") as f:
        f.write(base64.b64decode(b64))
    with open(os.path.join(out_dir, base + ".json"), "w", encoding="utf-8") as f:
        json.dump({"cue": cue["id"], "model": model, "prompt": prompt, "generated_utc": stamp,
                   "note": "AI-generated; carries SynthID watermark. Take is non-repeatable."}, f, indent=2)
    print("saved", path)
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--print", dest="print_id", metavar="ID")
    ap.add_argument("--id", action="append", default=[])
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--model", default=DEFAULT_MODEL)
    ap.add_argument("--out", default="assets/audio/raw")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()

    cues, suffix = load_cues()
    by_id = {c["id"]: c for c in cues}

    if a.list:
        for c in cues:
            print("%-26s %3d BPM  %-26s %-7s %s" % (c["id"], c["bpm"], c["key"], c["rom_format"], c["chapters"]))
        return 0
    if a.print_id:
        if a.print_id not in by_id:
            raise SystemExit("unknown cue id: %s" % a.print_id)
        print(full_prompt(by_id[a.print_id], suffix))
        return 0

    ids = [c["id"] for c in cues] if a.all else a.id
    if not ids:
        ap.print_help()
        return 2
    for i in ids:
        if i not in by_id:
            raise SystemExit("unknown cue id: %s" % i)

    key = os.environ.get("GEMINI_API_KEY", "")
    for i in ids:
        cue = by_id[i]
        model = cue.get("model_hint") if (a.model == DEFAULT_MODEL and cue.get("model_hint")) else a.model
        if a.dry_run:
            print("POST", ENDPOINT, "(header x-goog-api-key: <your key>)")
            print(json.dumps(request_body(model, full_prompt(cue, suffix)), indent=2))
            continue
        if not key:
            raise SystemExit("Set GEMINI_API_KEY (create one in Google AI Studio) or use --dry-run / --print.")
        generate(cue, suffix, model, a.out, key)
    return 0


if __name__ == "__main__":
    sys.exit(main())
