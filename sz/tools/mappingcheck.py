#!/usr/bin/env python3
"""Wertet einen Lauf von bitedj-sz-mappingcheck aus.

    sz/tools/mappingcheck.py [--build build] [--decks 4] [mapping.midi.xml]

Startet das Prüfprogramm und meldet:
  - Controls, die das Mapping anspricht und die es in Bite DJ nicht gibt
    (die Anwendung meldet sie als "Unknown control"), jeweils mit der
    Skriptfunktion und der ersten Eingabe, bei der es auffiel
  - Skriptfehler (Uncaught exception)
  - veraltete Control-Namen, die Bite DJ noch über einen Alias annimmt
  - sonstige Warnungen der Anwendung während der Prüfung
Exit-Code 0, wenn es keine fehlenden Controls, Skriptfehler und sonstigen
Warnungen gibt, sonst 1; 2, wenn der Lauf scheitert.
"""

import argparse
import collections
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
DEFAULT_MAPPING = ROOT / "res/controllers/Pioneer DDJ-SZ (hardware mixer).midi.xml"

# Meldungen, die nichts über das Mapping sagen.
NOISE = re.compile(
    r"QSvgHandler|propagateSizeHints|^ALSA lib|which is deprecated|"
    r"controls were leaked|QObject\(0x0\)|QStandardPaths|Cannot connect to server|"
    r"jack server|JackShmReadWritePtr|removeDatabase|is used before its declaration|"
    r"getControl returning NULL"
)
DEPRECATED = re.compile(r'deprecated key "(\[.*\])" "(\S+)" - use "(\[.*\])" "(\S+)"')
UNKNOWN = re.compile(r"Unknown control \((\[.*\]), (\S+)\) returning")
USE = re.compile(r"USE (\S+) (\[.*\]) (\S+)\"?$")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--build", default=str(ROOT / "build"))
    parser.add_argument("--decks", default="4", choices=["2", "4"])
    parser.add_argument("--log", help="vollständige Ausgabe des Laufs hier ablegen")
    parser.add_argument("mapping", nargs="?", default=str(DEFAULT_MAPPING))
    args = parser.parse_args()

    run = subprocess.run(
        [
            str(pathlib.Path(args.build) / "bitedj-sz-mappingcheck"),
            "--decks", args.decks,
            args.mapping,
        ],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        text=True,
        errors="replace",
    )
    log = run.stderr
    if args.log:
        pathlib.Path(args.log).write_text(log)
    if run.returncode != 0 or "CHECK done" not in log:
        print(f"Lauf gescheitert (Exit-Code {run.returncode}).", file=sys.stderr)
        print("\n".join(log.splitlines()[-15:]), file=sys.stderr)
        return 2

    phase = "Start der Anwendung"
    used = collections.OrderedDict()  # (group, key) -> (functions, first phase)
    unknown = set()
    deprecated = collections.OrderedDict()  # (old key, new key) -> groups
    exceptions = collections.OrderedDict()
    other = collections.Counter()
    inputs = 0
    for line in log.splitlines():
        if line.startswith("CHECK init"):
            phase = "init()"
        elif line.startswith("CHECK shutdown"):
            phase = "shutdown()"
        elif line.startswith("CHECK done"):
            phase = "Beenden der Anwendung"
        elif line.startswith("MIDI "):
            inputs += 1
            _, status, control, value, *description = line.split(" ", 4)
            phase = f"{status} {control} {value} {' '.join(description)}".strip()
        elif (match := USE.search(line)):
            function, group, key = match.groups()
            entry = used.setdefault((group, key), (set(), phase))
            entry[0].add(function)
        elif (match := UNKNOWN.search(line)):
            unknown.add(match.groups())
        elif (match := DEPRECATED.search(line)):
            old_group, old_key, new_group, new_key = match.groups()
            old = old_key if old_group == new_group else f"{old_group},{old_key}"
            new = new_key if old_group == new_group else f"{new_group},{new_key}"
            deprecated.setdefault((old, new), []).append(old_group)
        elif "Uncaught exception" in line:
            text = line.split("Uncaught exception: ", 1)[1].split("\\n\\nBacktrace")[0]
            text = re.sub(r"file://\S*/", "", text).replace("\\n", " ")
            exceptions.setdefault(text, []).append(phase)
        elif phase not in ("Start der Anwendung", "Beenden der Anwendung") \
                and not NOISE.search(line) and line.strip():
            other[re.sub(r"^\w+ \[[^\]]*\] ", "", line)] += 1

    missing = [(key, value) for key, value in used.items() if key in unknown]

    print(f"Mapping: {pathlib.Path(args.mapping).name}")
    print(f"Decks: {args.decks}, simulierte MIDI-Nachrichten: {inputs}, "
          f"angesprochene Controls: {len(used)}")

    print(f"\nControls, die es in Bite DJ nicht gibt: {len(missing)}")
    by_item = collections.OrderedDict()
    for (group, key), (functions, first) in missing:
        by_item.setdefault((key, tuple(sorted(functions)), first), []).append(group)
    for (key, functions, first), groups in by_item.items():
        print(f"  {key}  in {', '.join(groups)}")
        print(f"      über {', '.join(functions)}; zuerst bei: {first}")

    print(f"\nSkriptfehler: {len(exceptions)}")
    for text, phases in exceptions.items():
        print(f"  {text}")
        print(f"      {len(phases)}-mal; zuerst bei: {phases[0]}")

    print(f"\nVeraltete Control-Namen (funktionieren weiter): {len(deprecated)}")
    for (old, new), groups in deprecated.items():
        where = f"  in {', '.join(groups)}" if "," not in old else ""
        print(f"  {old} -> {new}{where}")

    print(f"\nSonstige Warnungen während der Prüfung: {len(other)}")
    for text, count in other.most_common(30):
        print(f"  {count:4d}x {text[:200]}")

    return 1 if missing or exceptions or other else 0


if __name__ == "__main__":
    sys.exit(main())
