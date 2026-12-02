#!/usr/bin/env bash
set -euo pipefail
host=$1; arch=$2
root="$PWD/qt-sdk"
# list-qt не принимает --base. Зеркало задаётся только для install-qt.
versions=$(aqt list-qt "$host" desktop --spec '6.11' 2>/dev/null || true)
for v in $(printf '%s\n' $versions 6.11.2 6.11.1 6.11.0 | grep -E '^6\.11\.[0-9]+$' | sort -Vr -u); do
  for base in https://download.qt.io https://mirrors.ocf.berkeley.edu/qt; do
    if aqt install-qt "$host" desktop "$v" "$arch" -O "$root" --base "$base"; then
      qmake=$(find "$root/$v" -type f \( -name qmake -o -name qmake.exe \) -print -quit)
      if [[ -n "$qmake" ]]; then
        bin=$(dirname "$qmake"); prefix=$(dirname "$bin")
        if [[ "$host" == windows ]]; then prefix=$(cygpath -m "$prefix"); bin=$(cygpath -m "$bin"); fi
        echo "CMAKE_PREFIX_PATH=$prefix" >> "$GITHUB_ENV"
        echo "$bin" >> "$GITHUB_PATH"
        exit 0
      fi
    fi
  done
done
echo 'Qt 6.11 SDK unavailable; supply a verified SDK or build Qt from source.' >&2
exit 1
