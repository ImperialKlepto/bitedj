# DDJ-SZ Standalone

Dieser Fork von [Bite DJ](https://github.com/TeamDeckshark/bitedj) macht aus einem
Pioneer DDJ-SZ ein eigenständiges DJ-Gerät: Raspberry Pi 5 statt Laptop, kein
Rekordbox, Library auf dem NAS, Export auf CDJ-taugliche Sticks.

Konzept und Fahrplan: <https://claude.ai/artifact/S5oZnYzMczG7s5ykXaCWbH>

Stand, Entscheidungen und nächste Schritte: [`UEBERGABE.md`](UEBERGABE.md)

## Branches

| Branch | Inhalt |
|---|---|
| `main` | unveränderter Stand von Deckshark, wird nur per „Sync fork" nachgezogen |
| `sz` | unsere Arbeit, Basis ist Bite DJ 1.0-6 |

Änderungen bleiben klein und in eigenen Dateien oder Modulen, damit sich neue
Deckshark-Versionen ohne große Konflikte einmischen lassen.

## Was `sz` bisher gegenüber `main` ändert

- `res/controllers/Pioneer DDJ-SZ (hardware mixer).midi.xml` und
  `Pioneer-DDJ-SZ-hwmixer-scripts.js`: übernommen aus
  [ddj-sz-linux-audio](https://github.com/hailthekid/ddj-sz-linux-audio)
  (Hanh Kieu, GPL-2.0-or-later, abgeleitet vom DDJ-SX-Mapping von DJMaxergy).
  Einzige Änderung daran bisher: Shift + Jogwheel springt taktweise (4 Beats)
  statt schnell zu suchen, einstellbar über `shiftJogBarJump…` oben im Skript.
- `sz/`: diese Anleitung, die Übergabe, Skripte, Tests und der Mapping-Check
  (`sz/tools/`).
- `src/preferences/hardwaremixerprofile.{h,cpp}` und eine Erweiterung von
  `audiodevicesettings.{h,cpp}`: Auswahl „Decks 1-4" auf der Audio-Seite für
  Controller mit Hardware-Mixer.
- `CMakeLists.txt`: ein Ziel `bitedj-sz-mappingcheck` im Test-Teil, dazu die
  neue Quelldatei und ihr Unit-Test.
- `CLAUDE.md`: Arbeitsregeln für Claude Code.
- `.github/workflows/sz-pi-package.yml`: baut das arm64-Paket für den Pi.

## Stand der Voraussetzungen (02.12.2026)

- **Kernel:** Der SZ-Quirk für `snd-usb-audio` ist seit Linux 7.4-rc1 im
  Hauptkernel (Commit `eccc0dc233c8`). In 7.3.x, 6.18.x und in den
  Raspberry-Pi-Kerneln (`rpi-6.12.y`, `rpi-6.18.y`) fehlt er noch.
  - CachyOS: `linux-cachyos-rc` (7.4-rc) hat ihn, `linux-cachyos` (7.3) nicht.
  - Raspberry Pi OS: weiterhin `install.sh` aus ddj-sz-linux-audio, nach jedem
    Kernel-Update neu.
- **MIDI:** Der SZ meldet sich als normales USB-MIDI-Gerät, dafür braucht es
  keinen Patch.
- **Vier Decks:** gibt es in Bite DJ ab 1.0-6 (Settings → General → Decks: 4).
  Das SZ-Mapping spricht `[Channel1]` bis `[Channel4]` direkt an. Die
  Deck-Umschaltung von Bite DJ (für Controller mit zwei Decks) muss dafür auf
  1 | 2 stehen bleiben, das ist nach jedem Start so.

## PC-Test unter CachyOS

### 1. Kernel mit SZ-Unterstützung

```bash
sudo pacman -S linux-cachyos-rc linux-cachyos-rc-headers
```

Neu starten und im Bootmenü den rc-Kernel wählen. Der normale Kernel bleibt
daneben installiert. Kontrolle: `uname -r` zeigt `7.4.0-rc…`.

### 2. Bauen

```bash
git clone https://github.com/ImperialKlepto/bitedj.git
cd bitedj
git switch sz
sz/scripts/cachyos.sh deps
sz/scripts/cachyos.sh build
```

Das Programm heißt im Build-Ordner `build/mixxx` (der CMake-Name ist vom
Upstream geblieben), die Oberfläche ist Bite DJ.

### 3. SZ prüfen

SZ einschalten und per USB anschließen, dann:

```bash
sz/scripts/cachyos.sh check
```

Der Bericht landet in `sz-check.txt`. Erwartet wird eine Karte mit 10 Kanälen
Wiedergabe und Aufnahme, 44,1 kHz, S24_3LE, und ein MIDI-Port.

Ton ohne Bite DJ testen (X ist die Kartennummer aus `aplay -l`). Die Kanäle 1–8
gehen auf die Kanalzüge 1–4 des SZ, 9–10 auf Booth:

```bash
speaker-test -D hw:X,0 -c 10 -r 44100 -F S24_3LE -l 1
```

Meldet `speaker-test` „Device or resource busy", hält PipeWire die Karte. Für
den Test mit direktem ALSA die Karte in PipeWire abschalten:

```bash
pactl list cards short                    # Namen der SZ-Karte ablesen
pactl set-card-profile <kartenname> off
```

### 4. Bite DJ starten

```bash
sz/scripts/cachyos.sh run
```

In Settings → Devices den SZ aktivieren, als Mapping „Pioneer DDJ-SZ (hardware
mixer)". Das Log steht in `sz-run.log`; Zeilen mit unbekannten Controls daraus
sind die To-do-Liste für das Mapping.

### 5. Vier Decks auf die Kanalzüge des SZ

In Settings → Audio „Priority" auf „Latency" stellen (der SZ kann nur
44,1 kHz). Dann die oberste Zeile (Master) so oft antippen, bis sie „Decks 1-4
— … ch 1-8" zeigt; die Auswahl kommt nach den Stereo-Paaren des SZ. Mit „Apply"
übernehmen. Jedes Deck liegt danach auf seinem Kanalzug (1–2, 3–4, 5–6, 7–8),
einen Master-Ausgang gibt es in dieser Einstellung nicht. Sampler und
Preview-Deck sind damit nicht zu hören.

## Auf dem Raspberry Pi 5

Stand 02.12.2026: vorbereitet, auf keinem Pi gelaufen.

Voraussetzung ist Raspberry Pi OS 64-bit mit Desktop, SSH und wayvnc. Im
Terminal auf dem Pi:

```bash
git clone --depth 1 -b sz https://github.com/ImperialKlepto/bitedj.git
cd bitedj
sz/scripts/pi.sh driver     # SZ-Treiber bauen, fragt vor dem Eingriff nach
sz/scripts/pi.sh install ~/Downloads/bitedj-sz-arm64-deb.zip
sz/scripts/pi.sh check      # mit angeschlossenem SZ, Bericht in sz-check.txt
sz/scripts/pi.sh run        # im Terminal auf dem Desktop (über VNC)
```

- **Paket:** auf GitHub unter Actions → „SZ Pi package" → neuester grüner Lauf
  → Artifacts → `bitedj-sz-arm64-deb` herunterladen (dafür muss man bei GitHub
  angemeldet sein, zum Beispiel im Browser auf dem Pi). `install` nimmt das
  `.zip` oder das `.deb` darin.
- **Treiber:** `driver` holt
  [ddj-sz-linux-audio](https://github.com/hailthekid/ddj-sz-linux-audio) und
  startet dessen `install.sh`, das das Modul `snd-usb-audio` des laufenden
  Kernels mit dem SZ-Patch neu baut und ersetzt. Nach jedem Kernel-Update
  wiederholen.
- **Danach** in Bite DJ wie am PC: Mapping „Pioneer DDJ-SZ (hardware mixer)"
  wählen (Schritt 4 oben) und die vier Decks auf die Kanalzüge legen
  (Schritt 5).

## Mapping ohne Controller prüfen

Braucht einen Build mit Tests (`-DBUILD_TESTING=ON`, wie in
`.github/workflows/tests.yml`), aber weder SZ noch Bildschirm:

```bash
cmake --build build --target bitedj-sz-mappingcheck
sz/tools/mappingcheck.py            # SZ-Mapping, vier Decks
sz/tools/mappingcheck.py --decks 2
node sz/tests/barjump_test.js res/controllers/Pioneer-DDJ-SZ-hwmixer-scripts.js
```

`mappingcheck.py` startet Bite DJ ohne Bildschirm, spielt dem SZ-Mapping jede
Eingabe einmal vor und meldet Controls, die es in Bite DJ nicht gibt, sowie
Skriptfehler. `barjump_test.js` prüft nur die Logik des Taktsprungs.

Die Auswahl „Decks 1-4" der Audio-Seite lässt sich genauso ohne SZ durchfahren:

```bash
cmake --build build --target bitedj-visual-test mixxx-test
sz/tests/hwmixer/run.sh             # Bilder nach build/sz-hwmixer/
build/mixxx-test --gtest_filter='HardwareMixerProfileTest.*'
```

## Paket für den Pi

Jeder Push auf `sz` baut über GitHub Actions ein `.deb` für arm64 (Debian
trixie, passend zu Raspberry Pi OS 64-bit). Es liegt beim jeweiligen Lauf unter
Actions → „SZ Pi package" → Artifacts.

## Abweichungen vom Konzept, die noch einzuarbeiten sind

- Die Library-Datenbank liegt seit 1.0-6 nur im RAM, Playlists und Crates sind
  in der Oberfläche ausgeblendet. Für Playlists am Gerät braucht es neben dem
  `FsPlaylistStore` auch wieder eine Playlist-Bedienung.
- `analysis.sqlite` auf dem Datenträger läuft seit 1.0-6 im WAL-Modus. Über
  NFS muss das getestet oder für Netzlaufwerke umgestellt werden.
- `TrackPageCache` (1.0-6) liest geladene Tracks komplett in den Seitencache.
  Ein Teil des geplanten lokalen Track-Caches ist damit schon da.
