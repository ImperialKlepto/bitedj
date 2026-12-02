# Übergabe: DDJ-SZ Standalone

Stand: 02.12.2026 · Konzept-Doc: <https://claude.ai/artifact/S5oZnYzMczG7s5ykXaCWbH>

Diese Fassung ersetzt die Übergabe aus der Planungsphase. Sie enthält die
Entscheidungen von dort und die Ergebnisse der ersten Arbeitssitzung. Jede
Aussage ist gekennzeichnet: **geprüft** (im Quellcode oder in den Kernel-Quellen
nachgesehen), **übernommen** (aus der Planung, nicht neu geprüft) oder **offen**.

## Wo wir stehen

Erledigt:

- Fork `ImperialKlepto/bitedj` angelegt, Branch `sz` auf Basis von Bite DJ 1.0-6.
- SZ-Mapping „hardware mixer" unverändert nach `res/controllers/` übernommen.
- `sz/scripts/cachyos.sh`, `sz/README.md`, CI-Workflow für das arm64-Paket.

Zweite Sitzung (02.12.2026, Cloud-Container ohne SZ und ohne Pi):

- Taktsprung auf Shift + Jog im SZ-Mapping, siehe „Mapping".
- Der Branch baut unter Ubuntu 24.04 x86_64 (GCC 13, Konfiguration wie
  `tests.yml`): `mixxx`, `mixxx-test`, `bitedj-visual-test`. Das Programm
  startet dort ohne Bildschirm, auch mit vier Decks. `libkeyfinder` und
  `libdjinterop` lädt CMake beim Bauen von GitHub; wo das gesperrt ist, müssen
  sie vorab bereitliegen (Hinweis dazu im `CMakeLists.txt`).
- `SZ Pi package`: Die ersten zwei Läufe brachen nach zwei Minuten in
  `libdjinterop` ab (GCC 14 auf arm64, `-Wstringop-overflow` in dessen
  `date.h`, dort mit `-Werror`). Der Workflow setzt jetzt
  `CXXFLAGS=-Wno-error=stringop-overflow`. Damit baut Bite DJ auf dem
  arm64-Runner durch (18 Minuten ohne ccache). Der Paketschritt scheiterte
  danach an einer fehlenden `CHANGELOG.md`, die
  `packaging/CPackDebInstall.cmake` erwartet; der Workflow legt sie jetzt aus
  `git log` an. Seit Commit `ce1165e` ist der Lauf grün (20 Minuten) und
  liefert das Artefakt `bitedj-sz-arm64-deb` mit `mixxx-<commit>-aarch64.deb`
  (Paketname `mixxx`, Version 2.5.6-1, arm64, 53 MB; GitHub hebt Artefakte 90
  Tage auf). Den Inhalt habe ich nur am x86_64-Paket aus demselben Stand
  nachgesehen: `/usr/bin/mixxx` und das SZ-Mapping sind drin. Offen: die
  Installation auf dem Pi, darunter ob sich die Abhängigkeit `fonts-ubuntu`
  auf Raspberry Pi OS auflösen lässt.
- Mapping-Check ohne Controller (`sz/tools/`, siehe „Mapping"): Das
  SZ-Mapping spricht in Bite DJ 1.0-6 kein unbekanntes Control an und wirft
  keinen Skriptfehler, mit zwei und mit vier Decks.

- Vier Deck-Ausgänge (Arbeitspaket 2, erster Teil): Die Master-Zeile der
  Audio-Seite bietet auf Geräten mit mindestens acht Kanälen „Decks 1-4" an,
  siehe „Audio-Routing". Geprüft mit Unit-Tests und in der laufenden
  Anwendung an einer nachgestellten Soundkarte, nicht am SZ.

- `sz/scripts/pi.sh` für den Pi (Treiber, Paket, Check, Start). Im Container
  nur so weit probiert, wie es ohne Pi geht: `install` mit einem
  x86_64-Paket im `.zip`, die Abbruchpfade von `driver` und `run`.

Noch nie gelaufen:

- `sz/scripts/cachyos.sh build` wurde auf keinem Rechner ausgeführt.
- Das arm64-Paket wurde noch auf keinem Pi installiert.
- Der SZ selbst war noch nie angeschlossen: Audio, MIDI am Gerät, LEDs und
  ob jede Taste das Richtige tut, sind ungeprüft.

## Nächste Schritte

Die Schritte 1 bis 5 setzen den PC-Test unter CachyOS voraus, der vorerst
gestrichen ist. Als Nächstes kommt deshalb Schritt 7; die Schritte 3 bis 5
(SZ prüfen, Bite DJ mit dem SZ starten, vier Deck-Ausgänge) laufen dann
sinngemäß auf dem Pi.

1. **CachyOS, Kernel:** `linux-cachyos-rc` und `linux-cachyos-rc-headers`
   installieren, davon booten, `uname -r` muss 7.4 zeigen.
2. **Bauen:** `sz/scripts/cachyos.sh deps` und `build`. Fehler beheben, das
   Skript dabei korrigieren.
3. **SZ prüfen:** `sz/scripts/cachyos.sh check`, dann `speaker-test` wie in
   `sz/README.md`. Erwartet: 10 Kanäle rein und raus, 44,1 kHz, S24_3LE, ein
   MIDI-Port.
4. **Bite DJ mit dem SZ starten:** Mapping wählen, Decks auf 4 stellen,
   `sz-run.log` nach unbekannten Controls und Skriptfehlern durchsehen. Daraus
   entsteht die Aufgabenliste für Arbeitspaket 1.
5. **Vier Deck-Ausgänge** (Arbeitspaket 2, siehe unten „Audio-Routing"). Erst
   mit ALSA direkt, dann PipeWire dagegen messen.
6. **CI:** erledigt, das arm64-Paket baut (siehe „Wo wir stehen").
7. **Pi (kommt Freitag, 04.12.):** Raspberry Pi OS 64-bit mit Desktop, SSH,
   5-GHz-WLAN, Hostname, wayvnc. Dann `sz/scripts/pi.sh driver` (ruft
   `install.sh` aus ddj-sz-linux-audio), `pi.sh install` mit dem Paket aus der
   CI, `pi.sh check`, `pi.sh run`; Ablauf in `sz/README.md` unter „Auf dem
   Raspberry Pi 5". In Bite DJ das Mapping wählen, „Priority: Latency" und
   die Master-Zeile auf „Decks 1-4". Rekordbox-Stick in einen blauen
   USB-3-Port, Bedienung per VNC vom iPad. Das NAS bleibt außen vor.

## Ziel

Ein Pioneer DDJ-SZ wird zu einem eigenständigen DJ-Gerät für zu Hause: ohne
Laptop, ohne Rekordbox, ohne Abo. Am Gerät auflegen (4 Decks), Beatgrids
anpassen, Hotcues, Memory Cues und Loops setzen, Playlists erstellen und für den
Club auf einen USB-Stick exportieren, den CDJs mit Hotcues, Beatgrid und
Waveforms lesen.

## Rahmen für den Anfang

- **Kein eigenes Display.** Bedienung nur per iPad über VNC (wayvnc). Das
  Waveshare 11EP kommt später, ebenso Skin für 11", Touch-Kalibrierung und
  Gehäuse.
- **Erst USB-Stick, dann NAS.** Erstes Ziel: Der Pi spielt mit dem SZ sauber von
  einem Rekordbox-Stick. NFS, Track-Cache und Playlists auf dem NAS danach.

## Entscheidungen (übernommen)

| Thema | Entscheidung |
|---|---|
| Rechner | Raspberry Pi 5, 4 GB, Miuzei-Aktivkühler, GeeekPi-Netzteil 27 W, SanDisk Extreme 128 GB |
| Display | vorerst iPad per VNC; später Waveshare 11EP-CAPLCD (11", 1920 × 1200, HDMI, Touch über USB-C) |
| Audio | Der Hardware-Mixer des SZ bleibt in Benutzung. Der Rechner liefert 4 Stereo-Kanäle ohne Fader und EQ. |
| Library | Musik, Analyse, Cues und Playlists auf dem NAS, per NFS unter `/media` (z. B. `/media/nas`) |
| Netz | 5-GHz-WLAN zum NAS, Kabel optional, NFS als soft-Mount mit kurzem Timeout |
| Quellen | NAS, eigene Sticks, fremde Rekordbox-Sticks |
| Bluetooth | Pi als A2DP-Empfänger über PipeWire, Signal als Aux-Eingang auf einem SZ-Kanal |
| Rekordbox | wird nicht genutzt; Rekordbox Free nur als Prüfwerkzeug und für den „Golden Stick" |
| Bedienung | drei Ansichten (Performance, Browser im Vollbild, Track-Editor), Umschalten per Taste am SZ |
| Gehäuse | später, gedruckt auf dem Bambu Lab H2D, erst nach dem Nachmessen des Displays |

Neu in der ersten Sitzung entschieden:

| Thema | Entscheidung |
|---|---|
| Fork | `ImperialKlepto/bitedj`, öffentlich, Arbeit auf Branch `sz` |
| Basis | Bite DJ 1.0-6 (01.12.2026), weil es vier Decks erst ab dieser Version gibt |
| PC-Test | Kernel 7.4-rc über `linux-cachyos-rc`, kein selbstgebautes Modul |
| arm64-Build | über GitHub Actions im Fork, keine lokale Cross-Toolchain |
| Audio-Reihenfolge | erst ALSA direkt als Basislinie, dann PipeWire dagegen messen |

In der zweiten Sitzung entschieden (02.12.2026):

| Thema | Entscheidung |
|---|---|
| PC-Test | CachyOS ist vorerst gestrichen (Marc arbeitet unter Windows). Der erste Test am Gerät ist der Pi am 04.12. Die Schritte 1 bis 4 unten gelten nur, falls der PC-Test doch noch kommt. |
| Shift + Jog | Taktsprung wie der Skip-Modus bei Serato: immer 4 Beats, unabhängig von der Beatjump-Größe der Pads, Weiterdrehen springt Takt für Takt, das Deck läuft weiter. Ersetzt das schnelle Suchen auf Shift + Jog. |
| Zuspieler | Marc wünscht sich das Gerät auch als Abspieler für Streaming: als Spotify-Connect-Lautsprecher, dazu YouTube und Ähnliches, am Bildschirm des Geräts bedienbar. Nicht parallel zu vier Decks: Der Zuspieler wird auf ein Deck geschaltet („Deck 4 oder so") und läuft dann über dessen Kanalzug. Noch nicht eingeplant (siehe Arbeitspaket 7). |

## Kernel und SZ (geprüft am 02.12.2026)

- Der Patch aus ddj-sz-linux-audio ist im Hauptkernel: Commit `eccc0dc233c8`
  („ALSA: usb-audio: add Pioneer DJ DDJ-SZ support", 14.09.2026), enthalten ab
  Linux 7.4-rc1. Hauptzweig steht bei 7.4-rc5.
- Nicht enthalten in `linux-7.3.y`, `linux-7.2.y`, `linux-6.18.y`,
  `linux-6.12.y` und in `raspberrypi/linux` (`rpi-6.18.y`, `rpi-6.12.y`).
- CachyOS: `linux-cachyos` ist 7.3.7 (ohne Quirk), `linux-cachyos-rc` ist
  7.4-rc5 (mit Quirk).
- Raspberry Pi OS: weiter `install.sh` nötig, nach jedem Kernel-Update neu
  ausführen oder den Kernel pinnen. Das Skript erkennt nur Kernel der Form
  `x.y.z+rpt-rpi-…` und wurde laut Kommentar auf Pi 5, „trixie",
  `6.18.34+rpt-rpi-2712` getestet.
- Gerät: USB `08e4:0191`, Interface 0 herstellerspezifisch, 10 Kanäle S24_3LE
  bei fest 44,1 kHz in beide Richtungen. Wiedergabe 1–2, 3–4, 5–6, 7–8 gehen auf
  die Kanalzüge 1–4, 9–10 auf Booth. Aufnahme 9–10 ist das Mikrofon. Der Master
  entsteht analog und läuft nicht über USB.
- MIDI ist ein eigenes, klassenkonformes Interface und braucht keinen Patch
  (laut Writeup des Projekts).

## Bite DJ 1.0-6: was für uns zählt (geprüft im Quellcode, wo nicht anders vermerkt)

**Basis und Build**

- Mixxx 2.5.6 plus der 2.5-Zweig bis zum kommenden 2.5.7. Nur Linux, nur die
  Skin `res/skins/BiteDJ`, QML entfernt.
- CMake-Projekt und Binärdatei heißen `mixxx`. `MIXXX_SETTINGS_PATH` ist im
  `CMakeLists.txt` `.mixxx/`, das README nennt `~/.bitedj`. Das installierte
  x86_64-Paket sucht beim Start `~/.mixxx/mixxx.cfg`; die Einstellungen liegen
  also unter `~/.mixxx/`. Ohne grafische Sitzung bricht selbst
  `mixxx --version` ab (Qt findet keine Plattform), mit
  `QT_QPA_PLATFORM=offscreen` läuft es.
- `tools/arch_buildenv.sh` listet die Arch-Pakete (ruft `yay`),
  `tools/debian_buildenv.sh` die für Debian. Das im README erwähnte
  aarch64-Cross-Build-Skript liegt nicht im Repo.
- `.github/workflows/tests.yml` baut und fährt die Unit-Tests; ein Build ohne
  ccache dauert dort rund eine Stunde. Unter `src/test/visual/` gibt es
  Screenshot-Tests ohne Display.
- Der Hauptthread und der Waveform-Takt laufen mit `SCHED_FIFO`
  (`src/util/rtscheduling.h`). Ohne rtprio-Rechte muss das am PC nicht
  funktionieren; `cachyos.sh check` zeigt die Limits.

**Vier Decks und die Deck-Umschaltung**

- Settings → General → Decks: 2 | 4 (`[BiteDJ],four_decks`).
- `src/mixer/decklayer.h`: Für Controller mit zwei Decks übersetzt die
  Controller-Schicht `[Channel1]` und `[Channel2]` eines Mappings auf die
  Decks, die die linke und rechte Seite gerade steuern. `[Channel3]` und
  `[Channel4]` werden nie umgeschrieben. Jeder Start beginnt mit 1 | 2.
- Das SZ-Mapping nennt alle vier Decks selbst (je 147 Bindungen pro Deck im
  XML). Es funktioniert also nur sauber, solange die Umschaltung auf 1 | 2
  bleibt. Offen für Arbeitspaket 1: Entweder das SZ-Mapping bleibt so und die
  Umschalt-Knöpfe in der Skin werden für den SZ stillgelegt, oder die
  DECK-Tasten des SZ steuern die Bite-DJ-Umschaltung und das Mapping wird auf
  zwei virtuelle Decks reduziert. Marc entscheiden lassen.

**Mapping**

- `res/controllers/` enthält weiter die Upstream-Mappings. Laut Planung sind
  nur DDJ-400, FLX2 und FLX4 an Bite DJ angepasst (übernommen).
- Das SZ-Mapping ist ein angepasstes DDJ-SX-Mapping (Präfix `PioneerDDJSX`).
  Fader, Trim und EQ sind dort absichtlich ohne Funktion, die Decks stehen fest
  auf voller Lautstärke und Crossfader-Mitte.
- Es nutzt unter anderem `[AutoDJ]`, `[Samplers],show_samplers`,
  `[EffectRack1],show`, `[PreviewDeck1]` und `[Library]`. Bite DJ blendet
  AutoDJ und Playlists aus, die Controls gibt es aber alle noch (Mapping-Check,
  siehe unten). Ob die Tasten dafür in Bite DJ etwas Sinnvolles tun, ist offen;
  die AutoDJ-Tasten sind Kandidaten für eine neue Belegung.
- Mapping-Check: `sz/tools/mappingcheck.py` startet Bite DJ ohne Bildschirm,
  lädt das Mapping auf einen simulierten MIDI-Controller und schickt für jede
  der 645 Eingabe-Bindungen Nachrichten hinein (1594 Stück). Ergebnis am
  02.12.2026 mit zwei und mit vier Decks: 552 Controls angesprochen, keines
  unbekannt, kein Skriptfehler. 11 Namen sind veraltet und laufen über Aliase
  (`VuMeter`, `hotcue_N_enabled`, `[Samplers],show_samplers`,
  `[EffectRack1],show`). Der Check prüft nicht, ob eine Taste das Richtige
  tut, läuft ohne geladenen Track und nur mit der Deck-Umschaltung auf 1 | 2.
- Das Log allein hätte fehlende Controls nicht vollständig gezeigt:
  `engine.setValue()` und `engine.setParameter()` auf ein unbekanntes Control
  tun stillschweigend nichts, nur lesende Zugriffe melden „Unknown control"
  (`controllerscriptinterfacelegacy.cpp`). Der Check liest deshalb jedes
  angesprochene Control einmal.
- Der Upstream-Test `LegacyControllerMappingValidationTest` lädt das Mapping
  ebenfalls fehlerfrei, ruft aber `init()` nicht auf.
- `ControllerSettings::findBestMapping` wählt ein Mapping über die
  Geräte-ID und sonst über den Namen.
- Für Arbeitspaket 1 fehlen: Umschalten der drei Ansichten, Memory Cues,
  Hotcues A–P statt 8.
- Taktsprung auf Shift + Jog ist eingebaut (`barJumpFromJog`, Optionen
  `shiftJogBarJump…` oben im Skript). Er nutzt `[ChannelN],beatjump`, das um
  exakte Beats springt, ohne das Deck anzuhalten; in einem aktiven Loop
  verschiebt die Engine stattdessen den Loop. Shift-Touch (Note `0x67`) startet
  kein Scratch mehr. Geprüft nur die Logik mit nachgebauter Engine:
  `node sz/tests/barjump_test.js res/controllers/Pioneer-DDJ-SZ-hwmixer-scripts.js`.
  Offen: ob 256 Ticks pro Sprung am SZ passen (Annahme 2048 Ticks pro
  Umdrehung aus dem Mapping) und ob der Sprung auf dem Pi ohne hörbaren Ruck
  läuft.

**Cues und Beatgrid**

- Hotcues und Memory Cues teilen sich die `hotcue_N_*`-Controls in zwei Bänken
  (`src/track/cueinfo.h`): Hotcues A–P auf den Plätzen 0–15, Memory Cues auf
  16–25 (10 Stück). `NUM_HOT_CUES` ist 37.
- `CueControl` hat eigene Memory-Cue-Funktionen (Setzen, Löschen, Vor, Zurück;
  `src/engine/controls/cuecontrol.h`). Die Control-Namen dazu sind noch nicht
  nachgesehen (offen).
- Die GRID-Seite der Skin (`res/skins/BiteDJ/templates/grid_deck_page.xml`)
  bietet Verschieben, Schneller/Langsamer, Verdoppeln/Halbieren, Downbeat und
  Rückgängig.
- Rekordbox-Grids sind schreibgeschützt (README zu 1.0-4): Pro Track wird auf
  der GRID-Seite zwischen RB und BITE gewählt, bearbeitet wird nur das
  BITE-Grid. Offen: ob das BITE-Grid beim Umschalten vom Rekordbox-Grid
  ausgeht.

**Audio-Routing**

- `src/preferences/audiodevicesettings.h`: Die Audio-Seite der Skin kennt nur
  Master, Booth und Kopfhörer und ist alleinige Besitzerin der
  Ausgabe-Konfiguration. Eingänge, Routing pro Deck und die Wahl der Audio-API
  sind dort nicht vorgesehen.
- `AudioPathType::Deck` gibt es weiter in `SoundManager` und im alten
  Einstellungsdialog (`DlgPrefSound`), der laut README „für Servicezwecke"
  wieder da ist.
- Der SZ braucht vier Deck-Ausgänge (1–2, 3–4, 5–6, 7–8) und nichts auf
  Master und Kopfhörer.
- Was ein Deck-Ausgang führt (`enginemixer.cpp`, `channelmixer.cpp`): das Deck
  nach Lautstärke-Fader, Crossfader und den Effekten des Decks, weil die
  Engine die Decks an Ort und Stelle mischt. Das FX-Panel wirkt also auch ohne
  Master-Ausgang, und das Mapping muss Fader und Crossfader offen halten (tut
  es). Sampler und Preview-Deck gibt es nur auf Master und Kopfhörer; mit dem
  Profil sind sie am SZ stumm. Offen, mit Marc zu klären: ob Sampler gebraucht
  werden und wohin Master dann soll (zum Beispiel auf 9–10).
- Eine von Hand geschriebene Konfiguration mit Deck-Ausgängen hätte nicht
  gehalten: `AudioDeviceSettings::applyBusConfig` löscht bei jedem „Apply"
  alle Ausgänge und schreibt nur Master, Booth und Kopfhörer; ohne
  Master-Ausgang bleibt außerdem das Banner „No audio output" stehen. Start,
  Rescan und die automatische Wiederverbindung lassen Deck-Ausgänge dagegen
  stehen.
- Deshalb das Profil: `src/preferences/hardwaremixerprofile.{h,cpp}` (neu)
  und eine kleine Erweiterung von `AudioDeviceSettings`. Die Master-Zeile der
  Audio-Seite durchläuft wie bisher „None" und die Stereo-Paare jedes Geräts
  und danach, wenn das Gerät Platz für alle Decks hat, „Decks 1-4 — Gerät ch
  1-8". Booth und Kopfhörer überspringen dann die Deck-Kanäle (am SZ bleibt
  9–10). Gespeichert wird das als normale Deck-Ausgänge in `soundconfig.xml`;
  beim Einlesen macht ein Ausgang für Deck 1 ohne Master-Ausgang die Zeile zu
  „Decks". Die Skin ist unverändert.
- Geprüft: `HardwareMixerProfileTest` (6 Tests) und `sz/tests/hwmixer/run.sh`,
  das die Auswahl in der laufenden Anwendung ohne Bildschirm an einer
  nachgestellten Soundkarte durchfährt (Zeilen, Apply mit 44,1 kHz, kein
  Banner, Decks 1 und 4 spielen bis zum Ende). Die Karte wurde dabei mit acht
  Kanälen geöffnet. Nicht gelungen ist ein Mitschnitt, der Deck für Deck das
  Signal auf dem richtigen Kanalpaar zeigt: Die Messmethode im Container
  lieferte auch für den normalen Master-Ausgang nur Stille. Offen bis zum SZ:
  ob Ton auf den richtigen Kanalzügen ankommt, und ob die Zeile nach einem
  Neustart wieder „Decks" zeigt (der Test startet jedes Mal mit frischem
  Profil).
- Das Projekt ddj-sz-linux-audio beschreibt dieselbe Belegung für Mixxx: vier
  Deck-Ausgänge, nichts auf Main, Kopfhörer und Booth, dazu als Eingang
  „Microphone 1" auf 9–10 (nur für Aufnahmen nötig; Eingänge kennt die
  Audio-Seite von Bite DJ nicht, offen).
- Am SZ muss dazu „Priority: Latency" gewählt sein (44,1 kHz). Mit „Quality"
  (48 kHz) schlägt das Öffnen fehl und Bite DJ stellt die alte Belegung
  wieder her (abgeleitet aus dem Code, offen am Gerät).
- Audio läuft über PortAudio. Bite DJ ist auf ALSA direkt abgestimmt
  (Echtzeit-Scheduling, Ring mit zwei Perioden, Überwachung auf Geräteverlust).
  Code für JACK ist vorhanden. Ob der SZ über PipeWire stabil und mit niedriger
  Latenz läuft, ist offen.
- Latenz-Voreinstellung: 44,1 kHz mit 256 Frames oder 48 kHz mit 1024 Frames.
  Der SZ kann nur 44,1 kHz.

**Library und Datenträger**

- `src/library/rekordbox/rekordboxfeature.cpp` (ab Zeile 271) sucht Geräte
  unter `/media`, `/media/$USER` und `/run/media/$USER`. Dass ein NFS-Mount
  unter `/media/nas` wie ein Stick erkannt wird, ist daraus abgeleitet und
  offen.
- Die Library-Datenbank liegt seit 1.0-6 nur im RAM (SQLite memdb). Sie ist ein
  Index dessen, was die Datenträger enthalten. Playlists, Crates und Auto DJ
  sind deshalb in Seitenleiste und Track-Menü ausgeblendet.
- Pro Datenträger unter `.bitedj/`: Cues (`FsCueOverrideStore`), Metadaten und
  Ratings, History, Sampler-Bänke, alle auf der Basis `FsStore`. `fsstore.cpp`
  setzt keinen Journal-Modus, also SQLite-Standard (Rollback-Journal).
- `analysis.sqlite` (`FsAnalysisCache`) wird auf WAL umgestellt
  (`fsanalysiscache.cpp`, um Zeile 225). WAL über NFS ist nicht zuverlässig,
  vor allem mit soft-Mount und sobald ein zweiter Rechner schreibt (geplanter
  Analyse-Job auf dem NAS). In Phase 2 testen oder für Netzlaufwerke umstellen.
- Cues, die am Gerät gesetzt werden, überschreiben beim Laden die
  Rekordbox-Cues. In ANLZ oder OneLibrary wird nicht zurückgeschrieben
  (übernommen).
- `TrackPageCache` (`src/util/trackpagecache.cpp`): Eine in ein Deck geladene
  Datei wird im Hintergrund komplett in den Seitencache gelesen. Das deckt
  einen Teil des geplanten Track-Caches ab, hält die Seiten aber nicht fest.
- ReplayGain ist abgeschaltet.

**Export-Vorarbeit**

- `src/test/visual/drives/rekordbox/make_fixture.py` erzeugt eine
  `export.pdb`, `src/test/visual/anlz/make_fixture.py` ANLZ-Dateien. Die
  Kaitai-Beschreibung liegt in `lib/rekordbox-metadata`. Leser für Rekordbox-
  Waveforms: `src/library/rekordbox/rekordboxwaveform.cpp`.
- `src/library/export/` enthält den Upstream-Export für Engine Prime, als
  Muster für ein eigenes Export-Modul.

## Basis-Projekte (übernommen, Stand November 2026)

| Projekt | Rolle | Stand |
|---|---|---|
| [ddj-sz-linux-audio](https://github.com/hailthekid/ddj-sz-linux-audio) | Kernel-Quirk, Installer für Raspberry Pi OS, Mapping | Patch ist im Hauptkernel, siehe oben |
| [Bite DJ](https://github.com/TeamDeckshark/bitedj) | Basis der Gerätesoftware | 1.0-6 vom 01.12.2026, GPL-2.0 |
| [openboxxx](https://github.com/sparkly-quasar/openboxxx) | C++-Writer für export.pdb und ANLZ | nur .DAT (PPTH, PQTZ, PCOB), kein .EXT, keine Waveforms, nicht am CDJ getestet; Index-Seiten fehlen, History leer, ANLZ-Pfad nach Track-ID statt Hash |
| [rbox](https://github.com/dylanljones/rbox) | Rust mit Python- und JS-Bindings für OneLibrary, export.pdb, ANLZ | frühe Phase |
| [DJSync](https://github.com/Pikkol0/djsync) | Referenz für Pioneer-Waveforms (`rbwave.py`) und OneLibrary | CDJ-Tests offen, GPL-3.0 |
| [Cuepoint](https://github.com/adamsardo/Cuepoint) | Referenz für den Aufbau der .EXT (PWV3/PWV4/PWV5) | Cue-Listen leer, nicht auf Hardware getestet |
| [rekordbox-pdb](https://github.com/fragmede/rekordbox-pdb) | ändert export.pdb gezielt | MIT |
| [pyrekordbox-Doku](https://pyrekordbox.readthedocs.io/en/latest/formats/anlz.html) | beste Formatdoku zu ANLZ und OneLibrary | – |
| [Mixxx-Proposal #20](https://github.com/mixxxdj/proposals/pull/20) | Plan für einen offiziellen Rekordbox-Export | offen |

## Arbeitspakete

1. **SZ-Mapping für Bite DJ.** Ausgangspunkt liegt im Branch. Log auswerten,
   Deck-Umschaltung klären, Ansichten umschalten, Memory Cues, Hotcues A–P.
2. **Audio.** Vier Deck-Ausgänge auf den SZ (Profil „Decks 1-4" ist eingebaut,
   am SZ ungeprüft), erst ALSA direkt, dann PipeWire. Latenz und Stabilität
   messen.
3. **NAS-Anbindung.** NFS-soft-Mount, Erkennung unter `/media`, Verhalten von
   `analysis.sqlite` (WAL) über NFS, Track-Cache über `TrackPageCache` hinaus,
   Schreibpuffer bei Verbindungsabbruch.
4. **Playlists.** `FsPlaylistStore` nach dem Muster von `FsStore` und die
   Playlist-Bedienung wieder einblenden.
5. **Export-Modul** (`xhigh`). export.pdb, .DAT (PPTH, PQTZ, PCOB, PWAV, PWV2,
   PVBR), .EXT (PCO2, PWV3, PWV4, PWV5). OneLibrary später über rbox. Hotcues
   A–P und Memory Cues direkt auf Rekordbox-Hotcues und Memory Points. Am Ende
   eine Prüfsumme.
6. **Rückweg** (`xhigh`). Cues vom CDJ-Stick ins NAS übernehmen.
7. **Zuspieler.** Bluetooth (PipeWire-A2DP-Senke) als Aux-Eingang; nach
   Marcs Wunsch vom 02.12.2026 dazu Spotify Connect und Streaming wie YouTube.
   Stand der Überlegung, nichts davon gebaut oder geprüft:
   - Spotify-Tracks in den Decks gehen nicht: Spotify hat die
     DJ-Integration seit September 2025 nur für rekordbox, Serato und djay
     freigegeben, eine offene Schnittstelle für Audio gibt es nicht.
   - Als Connect-Lautsprecher ginge es über librespot (inoffiziell, braucht
     Premium, laut Projekt von Spotify vermutlich nicht erlaubt; Marc will es
     trotzdem). YouTube und der Spotify-Webplayer liefen über einen Browser
     auf dem Pi.
   - Der eigentliche Knackpunkt ist der Tonweg: Bite DJ hält den SZ über ALSA
     allein, und mit dem Profil „Decks 1-4" gibt es keinen Master, auf den ein
     Aux-Kanal gemischt würde. Möglich wären: ein zweiter Tonausgang am Pi
     (USB-Soundkarte) in einen Line-Eingang des SZ; der SZ über PipeWire
     geteilt, mit dem Zuspieler auf einem Kanalpaar; oder der Zuspieler als
     Eingang durch ein Deck von Bite DJ (Passthrough). Hängt an der Messung
     ALSA gegen PipeWire aus Arbeitspaket 2.
   - Zu Marcs Entscheidung „auf Deck 4 schalten" passt der dritte Weg: Die
     Engine hat pro Deck weiter einen Eingang und `[ChannelN],passthrough`
     (`enginedeck.cpp`, `playermanager.cpp`), der den Eingang statt des Tracks
     auf den Deck-Ausgang legt, mit „Decks 1-4" also auf den Kanalzug des
     Decks. Dafür fehlen: ein Eingang auf der Audio-Seite (kennt bisher keine),
     ein Gerät, das den Ton des Systems als Eingang liefert (ALSA-Loopback
     oder PipeWire), und eine Taste zum Umschalten. Offen: ob der Ton über
     zwei Geräte mit getrennten Takten ohne Knackser läuft.
   - Bedienung am Gerät setzt das Display voraus (Phase 5). Bis dahin kann
     das iPad selbst abspielen und zum Pi senden.
8. **UI für 11".** Die drei Ansichten.

## Prüfung des Exports

1. Eigene Parser (rbox, rekordcrate) lesen den Stick fehlerfrei.
2. Rekordbox Free öffnet den Stick unter „Geräte" korrekt.
3. Ein echter CDJ (2000NXS2 oder 3000) spielt ihn ab, mit Hotcues, Grid und
   Waveform.

Als Referenz einen „Golden Stick" mit Rekordbox Free exportieren (dieselben
Tracks, einige Hotcues und Memory Cues) und den eigenen Export Feld für Feld
vergleichen. Bis Stufe 3 mehrfach bestanden ist, gehört zu jedem Club-Abend ein
Backup-Stick.

## Fahrplan

| Phase | Inhalt | Gate |
|---|---|---|
| 1 Gerät spielt | Pi 5, SZ-Patch, Bite DJ mit SZ-Mapping, vier Deck-Ausgänge, Musik vom USB-Stick, Bild per VNC | 4 Decks laufen stundenlang ohne Aussetzer |
| 2 NAS-Library | NFS-Mount, Track-Cache, Playlists, Bluetooth-Eingang | Playlists und Cues liegen auf dem NAS und überstehen einen Neustart |
| 3 Club-Export | Export-Modul inkl. .EXT und Farb-Waveforms | Rekordbox Free zeigt Playlists, Hotcues und Waveforms korrekt |
| 4 Am CDJ bewiesen | Test am echten CDJ, OneLibrary, Rückweg | ein Club-Abend nur mit eigenem Stick |
| 5 Display und Gehäuse | Waveshare 11EP, Skin für 11", gedrucktes Gehäuse | – |

## Offene Fragen und Risiken

- Läuft der SZ über PipeWire stabil und mit niedriger Latenz?
- Kommt mit dem Profil „Decks 1-4" am SZ Ton auf allen vier Kanalzügen an?
- Werden Sampler und Preview-Deck gebraucht, die es nur auf Master und
  Kopfhörer gibt?
- Wird ein NFS-Mount unter `/media` wie ein Stick erkannt?
- Wie verhält sich `analysis.sqlite` im WAL-Modus über NFS?
- Schafft der Pi 5 vier Decks mit Waveforms, erst über VNC, später auf
  1920 × 1200? Früh messen. Ausweg wäre ein gebrauchter Mini-PC (x86).
- Kommt der SZ-Quirk in einen Raspberry-Pi-Kernel, oder bleibt es bei
  `install.sh`?
- OneLibrary ist mit einem festen, nicht veröffentlichten Schlüssel per
  SQLCipher verschlüsselt. Rechtlichen Rahmen klären (openboxxx hat dazu
  `docs/legal.md`).
- In der Waveshare-Doku zum 11EP passen die Maße nicht zusammen. Vor der
  Gehäusekonstruktion am Gerät nachmessen.
- Eigene Waveform-Farben sehen anders aus als bei Rekordbox. Das ist nur Optik.
