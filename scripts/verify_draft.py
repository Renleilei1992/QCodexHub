"""Check the uploaded draft with read-only requests from the release job."""
import hashlib
import json
import os
import subprocess
from pathlib import Path


def verify(repo, tag, folder):
    endpoint = f"repos/{repo}/releases"
    pages = json.loads(subprocess.check_output(
        ["gh", "api", "--paginate", "--slurp", f"{endpoint}?per_page=100"]))
    matches = [r for page in pages for r in page if r["tag_name"] == tag]
    if len(matches) != 1 or not matches[0]["draft"]:
        raise RuntimeError(f"Expected one draft for {tag}")

    assets = {a["name"]: a for a in matches[0]["assets"]}
    files = {p.name: p for p in folder.iterdir() if p.is_file()}
    if files.keys() != assets.keys():
        raise RuntimeError("Remote assets differ from the prepared file list")
    for name, path in files.items():
        asset = assets[name]
        if asset["state"] != "uploaded" or not asset["size"] or asset["size"] != path.stat().st_size:
            raise RuntimeError(f"Incomplete upload of {name}")
        if asset.get("digest") and asset["digest"] != "sha256:" + hashlib.sha256(path.read_bytes()).hexdigest():
            raise RuntimeError(f"Digest mismatch for {name}")

    for platform in ("windows", "macos"):
        package, = folder.glob(f"QCodexHub-{tag}-{platform}-*.zip")
        asset_id = assets[package.name]["id"]
        downloaded = subprocess.check_output([
            "gh", "api", "-H", "Accept: application/octet-stream", f"{endpoint}/assets/{asset_id}"])
        if downloaded != package.read_bytes():
            raise RuntimeError(f"Downloaded {platform} ZIP differs from the build")
        print(f"::notice title=Draft verified::{len(assets)} assets, {package.name}, "
              f"{len(downloaded)} bytes, SHA-256 {hashlib.sha256(downloaded).hexdigest()}")


if __name__ == "__main__":
    verify(os.environ["GITHUB_REPOSITORY"], os.environ["GITHUB_REF_NAME"], Path("release"))
