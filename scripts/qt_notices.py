"""Collect unmodified Qt sources and their notices without extracting archive paths."""
import hashlib
import json
import posixpath
import re
import shutil
import subprocess
import tarfile
import tempfile
from pathlib import Path

# SHA-256 values from download.qt.io/archive/qt/<series>/<version>/submodules/.
# Review the module list, licenses and deployed dependencies before adding a kit.
SOURCES = {
    "6.8.3": {
        "qtbase": "56001b905601bb9023d399f3ba780d7fa940f3e4861e496a7c490331f49e0b80",
        "qtsvg": "35eb516460f00f264eb504baa253432384351cf23fb9980a5857190e8deef438",
    },
    "6.12.0": {
        "qtbase": "a951bd163c7b80fc6b8c88d7668fb56abf91c152373e13c10666763238131307",
        "qtsvg": "e4ab39534ec97987b1b9b60ef7f4d3253d5912a69f8c713a01753174a4029331",
    },
}


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def fetch(cache, name, url, expected):
    path = cache / name
    if not path.exists():
        with tempfile.TemporaryDirectory(dir=cache) as tmp:
            download = Path(tmp) / name
            subprocess.run(["curl", "--fail", "--location", "--proto", "=https",
                            "--retry", "3", "--max-time", "300", "--silent", "--show-error",
                            "--output", str(download), url], check=True)
            if sha256(download) != expected:
                raise ValueError(f"Unexpected Qt download checksum for {name}")
            download.replace(path)
    if sha256(path) != expected:
        raise ValueError(f"Invalid cached Qt archive. Check or remove {path}")
    return path


def notices(archive):
    texts = {}
    references = set()
    # Read just the notice files. Some upstream JSON strings have literal newlines.
    with tarfile.open(archive, "r|xz") as source:
        for member in source:
            if not member.isfile():
                continue
            path = member.name.split("/", 1)[-1]
            name = posixpath.basename(path)
            if name.endswith((".png", ".py")):
                continue
            attribution = name == "qt_attribution.json"
            if not (path.startswith("LICENSES/") or (path.startswith("src/") and
                    (attribution or re.search("licen[cs]e|copyright|copying|^notice|^lgpl", name, re.I)))):
                continue
            data = source.extractfile(member).read()
            if attribution:
                records = json.loads(data, strict=False)
                for record in records if isinstance(records, list) else [records]:
                    for key in ("LicenseFile", "LicenseFiles", "CopyrightFile", "CopyrightFiles"):
                        values = record.get(key, [])
                        for value in values if isinstance(values, list) else [values]:
                            references.add(posixpath.normpath(posixpath.join(posixpath.dirname(path), value)))
            texts[path] = data.decode("utf-8-sig")
    missing = references.difference(texts)
    if missing or "LICENSES/LGPL-3.0-only.txt" not in texts:
        raise ValueError(f"Review missing notices in {archive.name}: {sorted(missing)}")
    return "".join(f"\n--- {path} ---\n{text}\n" for path, text in sorted(texts.items()))


def collect(version, cache, stage, output):
    if version not in SOURCES:
        raise ValueError(f"Qt {version} has no reviewed source checksums. See scripts/qt_notices.py")
    cache.mkdir(parents=True, exist_ok=True)
    summary = [f"Qt {version} / LGPLv3", "Download both source files from the same release as this ZIP.",
               "请在本 ZIP 所属发行版的附件中下载以下两份源码。", ""]
    series = version.rsplit(".", 1)[0]
    with (stage / "licenses/qt-attributions.txt").open("w", encoding="utf-8", newline="\n") as out:
        for module, checksum in SOURCES[version].items():
            name = f"{module}-everywhere-src-{version}.tar.xz"
            url = f"https://download.qt.io/archive/qt/{series}/{version}/submodules/{name}"
            package = fetch(cache, name, url, checksum)
            print(f"Collecting {package.name}", flush=True)
            summary.extend([name, f"SHA256  {checksum}", url, ""])
            out.write(f"\n=== {module} {version} ===\n")
            out.write(notices(package))
            shutil.copyfile(package, output / name)
    (stage / "QT-SOURCES.txt").write_text("\n".join(summary), encoding="utf-8")
