#!/usr/bin/env bash
# DDJ-SZ Standalone: Bite DJ unter CachyOS / Arch bauen und den SZ prüfen.
#
#   sz/scripts/cachyos.sh deps    Build-Abhängigkeiten installieren (sudo pacman)
#   sz/scripts/cachyos.sh build   konfigurieren und bauen (Ordner build/)
#   sz/scripts/cachyos.sh check   Kernel, SZ-Audio und SZ-MIDI prüfen, Bericht schreiben
#   sz/scripts/cachyos.sh run     Bite DJ aus build/ starten, Log nach sz-run.log
#
# Das Skript ändert nichts am System außer in "deps" (Pakete über pacman).
# Den Kernel installiert es nicht, siehe sz/README.md.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$ROOT/build"

say() { printf '\n\033[1m== %s\033[0m\n' "$*"; }

cmd_deps() {
    say "Build-Abhängigkeiten (pacman)"
    # Paketliste aus tools/arch_buildenv.sh, ohne clazy/lcov (nur für Upstream-CI nötig).
    sudo pacman -S --needed \
        base-devel git cmake ninja ccache mold gcc \
        benchmark gtest microsoft-gsl lv2 \
        chromaprint faad2 ffmpeg fftw flac hidapi lame libebur128 libid3tag \
        libmad libmodplug libshout libsndfile libusb lilv openssl opus opusfile \
        portaudio portmidi protobuf rubberband soundtouch sqlite systemd taglib \
        upower wavpack mesa \
        qt6-5compat qt6-base qt6-declarative qt6-shadertools qt6-svg qtkeychain-qt6 \
        ttf-opensans ttf-ubuntu-font-family \
        alsa-utils
}

cmd_build() {
    say "Konfigurieren"
    cmake -S "$ROOT" -B "$BUILD" -G Ninja \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DBUILD_TESTING=OFF \
        -DBUILD_BENCH=OFF \
        -DWARNINGS_FATAL=OFF \
        -DDEBUG_ASSERTIONS_FATAL=OFF \
        -DDOWNLOAD_MANUAL=OFF \
        -DINSTALL_USER_UDEV_RULES=OFF
    say "Bauen (der erste Durchlauf dauert, danach hilft ccache)"
    cmake --build "$BUILD" --target mixxx
    say "Fertig"
    ls -l "$BUILD/mixxx"
    "$BUILD/mixxx" --version || true
}

cmd_check() {
    local out="$ROOT/sz-check.txt"
    {
        echo "# SZ-Check $(date -Is)"
        echo
        echo "## Kernel"
        uname -r
        echo
        echo "## Kennt snd-usb-audio den DDJ-SZ (08e4:0191)?"
        # grep -c statt -q: mit pipefail würde ein früh beendetes grep als Fehler zählen.
        if [ "$(modinfo snd_usb_audio 2>/dev/null | grep -ci 'v08E4p0191')" -gt 0 ]; then
            echo "ja (Quirk im Modul vorhanden)"
        else
            echo "NEIN - dieser Kernel hat den SZ-Quirk nicht (erst ab Linux 7.4; auf dem Pi: sz/scripts/pi.sh driver)"
        fi
        echo
        echo "## USB"
        lsusb 2>/dev/null | grep -i '08e4' || echo "kein Pioneer-Gerät (08e4) am USB gefunden"
        echo
        echo "## aplay -l"
        aplay -l 2>&1 || true
        echo
        echo "## arecord -l"
        arecord -l 2>&1 || true
        echo
        echo "## amidi -l"
        amidi -l 2>&1 || true
        echo
        echo "## Stream-Details der SZ-Karte"
        local found=0
        for card in /proc/asound/card*; do
            [ -r "$card/id" ] || continue
            if grep -qi 'ddj' "$card/id" "$card/usbid" 2>/dev/null || grep -qi '08e4:0191' "$card/usbid" 2>/dev/null; then
                found=1
                echo "Karte: $(basename "$card") id=$(cat "$card/id") usbid=$(cat "$card/usbid" 2>/dev/null)"
                cat "$card/stream0" 2>/dev/null || echo "(kein stream0)"
            fi
        done
        [ "$found" = 1 ] || echo "keine SZ-Karte unter /proc/asound"
        echo
        echo "## Kernel-Meldungen zum SZ"
        (journalctl -k -b --no-pager 2>/dev/null || dmesg 2>/dev/null) | grep -iE 'ddj|08e4|snd-usb-audio|usb-audio' | tail -n 40 || true
        echo
        echo "## Audio-Server"
        (pactl info 2>/dev/null | grep -E 'Server Name|Default Sink') || echo "pactl nicht verfügbar"
        (wpctl status 2>/dev/null | sed -n '/Audio/,/Video/p' | head -n 40) || true
        echo
        echo "## Echtzeit-Rechte"
        echo "rtprio-Limit: $(ulimit -r)   memlock-Limit: $(ulimit -l)   Gruppen: $(id -nG)"
    } | tee "$out"
    say "Bericht liegt in $out"
}

cmd_run() {
    local bin="$BUILD/mixxx"
    [ -x "$bin" ] || { echo "Erst bauen: $0 build" >&2; exit 1; }
    say "Starte Bite DJ, Log zusätzlich in $ROOT/sz-run.log"
    "$bin" --log-level info "$@" 2>&1 | tee "$ROOT/sz-run.log"
}

case "${1:-}" in
    deps)  shift; cmd_deps "$@" ;;
    build) shift; cmd_build "$@" ;;
    check) shift; cmd_check "$@" ;;
    run)   shift; cmd_run "$@" ;;
    *)
        sed -n '2,10p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
        exit 1
        ;;
esac
