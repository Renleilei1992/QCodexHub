"""Stage a fresh install and create a platform archive and its companion assets."""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from qt_notices import collect, sha256


def target(stage):
    if sys.platform == "win32":
        executable = stage / "bin/QCodexHub.exe"
        with executable.open("rb") as stream:
            stream.seek(0x3C)
            stream.seek(int.from_bytes(stream.read(4), "little"))
            magic, machine = struct.unpack("<4sH", stream.read(6))
        if magic != b"PE\0\0":
            raise ValueError("Invalid Windows image")
        arch = {0x8664: "x64", 0xAA64: "arm64"}[machine]
        for required in ("bin/Qt6Core.dll", "bin/Qt6Network.dll", "bin/qt.conf",
                         "plugins/platforms/qwindows.dll", "plugins/tls/qschannelbackend.dll"):
            if not (stage / required).is_file():
                raise ValueError(f"Missing dependency: {required}")
        for item in (stage / "bin").iterdir():
            if item.name not in ("QCodexHub.exe", "qt.conf") and not re.fullmatch(
                    r"Qt6(Core|Gui|Network|Widgets|Svg|Concurrent|PrintSupport)\.dll", item.name):
                raise ValueError(f"Review unexpected dependency: {item.name}")
        return f"windows-{arch}", executable
    if sys.platform == "darwin":
        contents = stage / "QCodexHub.app/Contents"
        executable = contents / "MacOS/QCodexHub"
        for required in ("Frameworks/QtCore.framework", "Frameworks/QtNetwork.framework",
                         "PlugIns/platforms/libqcocoa.dylib", "PlugIns/tls/libqsecuretransportbackend.dylib"):
            if not (contents / required).exists():
                raise ValueError(f"Missing dependency: {required}")
        arches = subprocess.check_output(["lipo", "-archs", executable], text=True).split()
        if set(arches) == {"arm64", "x86_64"}:
            return "macos-universal", executable
        return "macos-" + {("arm64",): "arm64", ("x86_64",): "x64"}[tuple(arches)], executable
    raise ValueError("Unsupported platform")


def inspect(stage, executable):
    # Never follow framework links out of the staging area.
    for path in stage.rglob("*"):
        if not path.resolve(strict=True).is_relative_to(stage.resolve()):
            raise ValueError("External link in package")
        if path.name.lower() in (".codex", ".env", "auth.json", "config.toml", "ui.ini",
                                  "profiles.json", ".git", ".ds_store") or path.suffix.lower() in (
                                      ".jsonl", ".sqlite", ".pdb", ".log", ".key", ".pfx", ".pem"):
            raise ValueError("Unexpected local file in package")
    data = executable.read_bytes().lower()
    for root in (Path.home(), Path.cwd()):
        for value in (str(root), root.as_posix()):
            if any(value.lower().encode(enc) in data for enc in ("utf-8", "utf-16le")):
                raise ValueError("A local path was embedded in the executable")


def package(build):
    version, qt, library = (build / "package-info.txt").read_text().splitlines()
    if library != "SHARED_LIBRARY":
        raise ValueError("Use a shared, unmodified open source Qt kit")
    tag = f"v{version}"
    if os.environ.get("RELEASE_TAG", tag) != tag:
        raise ValueError(f"Expected tag {tag} from CMake project version")
    with tempfile.TemporaryDirectory(dir=build) as temp:
        stage = Path(temp).resolve() / "stage"
        assets = stage.parent / "assets"
        assets.mkdir()
        subprocess.run(["cmake", "--install", str(build), "--config", "Release",
                        "--prefix", str(stage)], check=True)
        platform, executable = target(stage)
        name = f"QCodexHub-{tag}-{platform}"
        collect(qt, Path("build/qt-sources"), stage, assets)
        inspect(stage, executable)
        archive = assets / f"{name}.zip"
        if sys.platform == "darwin":
            # Preserve Qt framework symlinks and file modes. Exclude host metadata.
            subprocess.run(["zip", "-q", "-X", "-y", "-r", str(archive), "."],
                           cwd=stage, check=True)
        else:
            with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as bundle:
                for path in sorted(stage.rglob("*")):
                    if path.is_file():
                        bundle.write(path, path.relative_to(stage))
        with zipfile.ZipFile(archive) as bundle:
            required = {"LICENSE", "THIRD_PARTY_NOTICES.md", "QT-SOURCES.txt",
                        "licenses/qt-attributions.txt", "licenses/LGPL-3.0-only.txt",
                        "licenses/GPL-3.0-only.txt", "licenses/tomlplusplus-MIT.txt",
                        executable.relative_to(stage).as_posix()}
            if bundle.testzip() or not required.issubset(bundle.namelist()):
                raise ValueError("Incomplete ZIP")
        checksums = "".join(f"{sha256(p)}  {p.name}\n" for p in sorted(assets.iterdir()))
        (assets / "SHA256SUMS.txt").write_bytes(checksums.encode("ascii"))
        output = Path("artifacts") / name
        output.mkdir(parents=True, exist_ok=True)
        if any(p.is_symlink() or not (assets / p.name).is_file() for p in output.iterdir()):
            raise ValueError(f"Unexpected files in {output}. Choose a clean output directory.")
        for path in assets.iterdir():
            shutil.copyfile(path, output / path.name)
        print(f"Release files: {output}")


if __name__ == "__main__":
    package(Path(sys.argv[1]))
