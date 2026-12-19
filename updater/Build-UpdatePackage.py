import hashlib
import json
import pathlib
import re
import sys
import zipfile

version, output = sys.argv[1:]
if not re.fullmatch(r"setup-v\d+\.\d+\.\d+", version):
    raise SystemExit("Invalid release version")
root = pathlib.Path(__file__).resolve().parent.parent
files = {
    "royal-dlp.exe": root / "build/royal-dlp.exe",
    "WebView2Loader.dll": root / "third_party/webview2/WebView2Loader.dll",
    "RoyalDlp-Update.ps1": root / "updater/RoyalDlp-Update.ps1",
    **{f"web/{name}": root / "web" / name for name in ("index.html", "styles.css", "app.js", "logo.png")},
}
data = {name: path.read_bytes() for name, path in files.items()}
data["version.txt"] = (version + "\n").encode("ascii")
manifest = {"version": version, "files": {name: hashlib.sha256(content).hexdigest() for name, content in data.items()}}
with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
    for name, content in data.items():
        archive.writestr(name, content)
    archive.writestr("manifest.json", json.dumps(manifest, separators=(",", ":")))
