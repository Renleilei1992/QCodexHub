#!/usr/bin/env bash
# Assemble the two artifact downloads in the Linux release job.
set -euo pipefail
tag=${1:?tag}
incoming=${2:?download directory}
out=${3:?new output directory}
[[ "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || exit 1
mkdir "$out"
for os in windows macos; do
    dirs=("$incoming"/package-"$os"/QCodexHub-"$tag"-"$os"-*)
    [[ ${#dirs[@]} == 1 && -d "${dirs[0]}" ]]
    dir=${dirs[0]}
    (cd "$dir" && sha256sum -c SHA256SUMS.txt)
    cp "$dir/$(basename "$dir").zip" "$out/"
    for module in qtbase qtsvg; do
        src=("$dir/$module"-everywhere-src-*.tar.xz)
        [[ ${#src[@]} == 1 && -f "${src[0]}" ]]
        if [[ $os == windows ]]; then
            cp "${src[0]}" "$out/"
        else
            cmp "${src[0]}" "$out/$(basename "${src[0]}")"
        fi
    done
done
(cd "$out" && sha256sum ./*.zip ./*.tar.xz > SHA256SUMS.txt)
sed "s/@TAG@/$tag/g" .github/RELEASE_TEMPLATE.md > notes.md
printf '\n' >> notes.md
awk '/^## / {if (++n==2) exit; next} n==1' CHANGELOG.md >> notes.md
