#!/usr/bin/env bash
# Run in Git Bash (Windows) or Bash (macOS) from any directory.
set -euo pipefail
cd "$(dirname "$0")/.."
case "$(uname -s)" in
    MINGW*|MSYS*) platform=windows; python=python ;;
    Darwin) platform=macos; python=python3 ;;
    *) echo "Use Git Bash on Windows or Bash on macOS." >&2; exit 1 ;;
esac

# install-qt-action sets QT_ROOT_DIR. Local builds can use qtpaths on PATH.
qt="${QT_ROOT_DIR:-}"
if [[ -z "$qt" ]]; then
    if command -v qtpaths6 >/dev/null; then
        qt="$(qtpaths6 --query QT_INSTALL_PREFIX)"
    else
        qt="$(qtpaths --query QT_INSTALL_PREFIX)"
    fi
fi
qt="${qt%$'\r'}"
if [[ "$platform" == windows ]]; then qt="$(cygpath -u "$qt")"; fi
export PATH="$qt/bin:$PATH"
unset QCODEXHUB_TEST_PREVIEW QCODEXHUB_APP
build="build/package-$platform"
"$python" -c 'import sys; sys.exit(sys.version_info < (3, 9))' || {
    echo "Python 3.9+ is required." >&2
    exit 1
}
cmake -S . -B "$build" -DCMAKE_PREFIX_PATH="$qt" -DQt6_DIR="$qt/lib/cmake/Qt6" \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build "$build" --config Release --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --test-dir "$build" -C Release --output-on-failure --no-tests=error
"$python" -B scripts/package_release.py "$build"
