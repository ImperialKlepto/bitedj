#!/usr/bin/env bash
# DDJ-SZ Standalone: Bite DJ auf dem Raspberry Pi 5 (Raspberry Pi OS 64-bit)
# einrichten und den SZ prüfen.
#
#   sz/scripts/pi.sh driver          SZ-Treiber bauen und installieren (fragt vorher nach)
#   sz/scripts/pi.sh install DATEI   Paket aus der CI installieren (.deb oder das .zip von GitHub)
#   sz/scripts/pi.sh check           Kernel, SZ-Audio und SZ-MIDI prüfen, Bericht schreiben
#   sz/scripts/pi.sh run             Bite DJ starten, Log nach sz-run.log
#
# "driver" und "install" brauchen sudo. "run" gehört in ein Terminal der
# grafischen Sitzung (über VNC), nicht in eine SSH-Sitzung.
# Stand 02.12.2026: auf keinem Pi gelaufen.

set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
DRIVER_REPO="https://github.com/hailthekid/ddj-sz-linux-audio.git"
DRIVER_DIR="${DDJ_SZ_DRIVER_DIR:-$HOME/ddj-sz-linux-audio}"

say() { printf '\n\033[1m== %s\033[0m\n' "$*"; }
die() { printf 'Fehler: %s\n' "$*" >&2; exit 1; }

cmd_driver() {
    local kernel
    kernel="$(uname -r)"
    say "SZ-Treiber für Kernel $kernel"
    if [ "$(modinfo snd_usb_audio 2>/dev/null | grep -ci 'v08E4p0191')" -gt 0 ]; then
        echo "Dieser Kernel kennt den DDJ-SZ schon. Nichts zu tun."
        return 0
    fi
    # install.sh bricht ohne die Header des laufenden Kernels ab.
    if [ ! -f "/lib/modules/$kernel/build/Module.symvers" ]; then
        die "Die Kernel-Header fehlen. Erst installieren:
  sudo apt install linux-headers-$kernel
(auf Raspberry Pi OS notfalls: sudo apt install linux-headers-rpi-2712)"
    fi
    if [ -d "$DRIVER_DIR/.git" ]; then
        git -C "$DRIVER_DIR" pull --ff-only
    else
        git clone "$DRIVER_REPO" "$DRIVER_DIR"
    fi
    cat <<TEXT

$DRIVER_DIR/install.sh lädt die Quellen des laufenden Kernels, baut daraus das
Modul snd-usb-audio mit dem SZ-Patch und ersetzt das Modul des Systems (das
Original wird nach /root/ddj-sz-backup gesichert). Es braucht sudo und einige
Minuten. Nach jedem Kernel-Update muss es wieder laufen. Der SZ sollte dabei
abgesteckt sein, und kein Programm darf Ton ausgeben.

TEXT
    local answer
    read -r -p "Jetzt ausführen? [j/N] " answer
    case "$answer" in
        j | J | ja | Ja) ;;
        *) echo "Abgebrochen. Von Hand: $DRIVER_DIR/install.sh"; return 0 ;;
    esac
    "$DRIVER_DIR/install.sh"
}

cmd_install() {
    local file="${1:-}"
    [ -n "$file" ] || die "Paket angeben: $0 install mixxx-…-aarch64.deb (oder das .zip aus Actions)"
    [ -f "$file" ] || die "Datei nicht gefunden: $file"
    local deb="$file" tmp=""
    case "$file" in
        *.zip)
            # GitHub liefert Artefakte als .zip mit dem .deb darin.
            tmp="$(mktemp -d)"
            unzip -q -o "$file" -d "$tmp"
            deb="$(find "$tmp" -name '*.deb' | head -n 1)"
            [ -n "$deb" ] || die "Im .zip steckt kein .deb."
            ;;
    esac
    say "Installiere $(basename "$deb")"
    dpkg-deb --field "$deb" Package Version Architecture
    # apt löst die Abhängigkeiten auf; der Pfad muss mit ./ oder / beginnen.
    sudo apt-get install -y "$(readlink -f "$deb")"
    [ -z "$tmp" ] || rm -rf "$tmp"
    say "Installiert"
    command -v mixxx
    # Ohne grafische Sitzung (SSH) braucht selbst --version eine Qt-Plattform.
    QT_QPA_PLATFORM=offscreen mixxx --version || true
}

cmd_check() {
    # Die Prüfung ist dieselbe wie am PC und hängt an keiner Distribution.
    "$HERE/cachyos.sh" check
}

cmd_run() {
    command -v mixxx >/dev/null || die "Bite DJ ist nicht installiert: $0 install DATEI"
    if [ -z "${WAYLAND_DISPLAY:-}" ] && [ -z "${DISPLAY:-}" ]; then
        die "Keine grafische Sitzung. Im Terminal auf dem Desktop (über VNC) starten."
    fi
    say "Starte Bite DJ, Log zusätzlich in $ROOT/sz-run.log"
    mixxx --log-level info "$@" 2>&1 | tee "$ROOT/sz-run.log"
}

case "${1:-}" in
    driver)  shift; cmd_driver "$@" ;;
    install) shift; cmd_install "$@" ;;
    check)   shift; cmd_check "$@" ;;
    run)     shift; cmd_run "$@" ;;
    *)
        sed -n '2,13p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
        exit 1
        ;;
esac
