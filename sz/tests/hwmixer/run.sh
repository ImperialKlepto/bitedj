#!/usr/bin/env bash
# DDJ-SZ Standalone: fährt das Profil "Decks 1-4" der Audio-Seite in der
# laufenden Anwendung durch, ohne Bildschirm und ohne SZ.
#
#   sz/tests/hwmixer/run.sh [build-Ordner] [Ausgabe-Ordner]
#
# Braucht bitedj-visual-test (Build mit -DBUILD_TESTING=ON) und einen Rechner
# ohne eigene ~/.asoundrc: das Skript legt für den Lauf eine an, die eine
# Soundkarte mit vielen Kanälen nachstellt, und räumt sie danach wieder weg.
# Die Bilder des Laufs landen im Ausgabe-Ordner und sind zum Ansehen gedacht;
# verglichen wird nichts, weil Schriften und Qt-Version das Bild verändern.

set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
BUILD="${1:-$ROOT/build}"
OUT="${2:-$ROOT/build/sz-hwmixer}"

if [ -e "$HOME/.asoundrc" ]; then
    echo "Es gibt schon eine ~/.asoundrc, die das Skript nicht anfasst." >&2
    exit 2
fi
WORK="$(mktemp -d)"
trap 'rm -f "$HOME/.asoundrc"; rm -rf "$WORK"' EXIT
cp "$HERE/asoundrc" "$HOME/.asoundrc"
# Der Runner schreibt Bilder mit --update neben das Szenario; deshalb eine Kopie.
mkdir -p "$WORK/a/b/c"
sed "s|\.\./\.\./\.\./src/test/|$ROOT/src/test/|" "$HERE/hwmixer.json" > "$WORK/a/b/c/hwmixer.json"

"$BUILD/bitedj-visual-test" --update --out "$WORK/out" "$WORK/a/b/c/hwmixer.json" 2>&1 |
    grep '^visual-test' | sed "s|$WORK/a/b/c/golden/||"
mkdir -p "$OUT"
cp "$WORK"/a/b/c/golden/*.png "$OUT/"
echo "Bilder in $OUT"
