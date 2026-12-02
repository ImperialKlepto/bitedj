# DDJ-SZ Standalone (Fork von Bite DJ)

Dieser Fork macht aus einem Pioneer DDJ-SZ ein eigenständiges DJ-Gerät auf einem
Raspberry Pi 5. Der volle Stand steht in **`sz/UEBERGABE.md`**, die Schritte für
den PC-Test in `sz/README.md`. Beide zuerst lesen.

## Arbeitsweise

- Mit Marc auf **Deutsch** kommunizieren.
- Bei Unsicherheit und bei Designentscheidungen nachfragen statt raten.
- **Aufwandsstufe ansagen:** Marc stellt sie selbst ein. Vor jedem Arbeitspaket
  in einem kurzen Satz sagen, wenn sie gewechselt werden sollte, dann erst
  anfangen.
  - `high`: Fork, Build, Mapping, PipeWire, NAS, FsPlaylistStore, Bluetooth, UI
  - `xhigh`: alles, was Binärformate liest oder schreibt (export.pdb, ANLZ,
    OneLibrary, Vergleich mit dem Golden Stick, Rückweg der CDJ-Cues) und die
    Fehlersuche, wenn ein Stick in Rekordbox Free oder am CDJ falsch erscheint
  - `medium`: Routine (Pakete, Konfigurationsdateien, Pi-Image, Doku)
- **Reihenfolge einhalten.** Vorerst gibt es kein eigenes Display (nur iPad per
  VNC) und Musik kommt vom USB-Stick, nicht vom NAS. Baut eine Aufgabe auf
  Display oder NAS auf, kurz darauf hinweisen und fragen, ob es vorgezogen
  werden soll.
- Übergabe und README aktuell halten, wenn sich ein Stand ändert. Nur
  eintragen, was geprüft ist; Abgeleitetes als „offen" markieren.

## Repo

- `main` ist der unveränderte Stand von TeamDeckshark/bitedj und wird nur per
  „Sync fork" nachgezogen. Gearbeitet wird auf **`sz`**.
- Änderungen klein und modular halten: neue Funktionen als eigene Dateien oder
  Module nach vorhandenem Muster, bestehende Bite-DJ-Dateien so wenig wie
  möglich anfassen. Neue Deckshark-Versionen sollen sich einmischen lassen.
- Lizenz GPL-2.0. Übernommener Fremdcode behält seine Urheberangaben.

## Befehle

```bash
sz/scripts/cachyos.sh deps    # Build-Abhängigkeiten (sudo pacman)
sz/scripts/cachyos.sh build   # konfigurieren und bauen, Ergebnis build/mixxx
sz/scripts/cachyos.sh check   # Kernel, SZ-Audio, SZ-MIDI -> sz-check.txt
sz/scripts/cachyos.sh run     # Bite DJ starten, Log -> sz-run.log
```

Das CMake-Ziel und die Binärdatei heißen weiter `mixxx`. Unit-Tests baut das
Skript nicht mit (`-DBUILD_TESTING=OFF`); für Tests siehe
`.github/workflows/tests.yml`.
