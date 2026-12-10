# AutoNeg (AnalogScan) – Regeln für Claude

Open-Source-Spaßprojekt: Konvertierung kameradigitalisierter Filmnegative und Dias
(C++23, Qt 6, Windows + Linux).

Diese Datei enthält **Regeln** (wie gearbeitet wird). Projektwissen steht in:

| Datei | Inhalt | Wann |
|---|---|---|
| [`planning/lastenheft_autoneg.tex`](planning/lastenheft_autoneg.tex), [`planning/architektur_autoneg.tex`](planning/architektur_autoneg.tex) | **verbindliche Planung**: Anforderungen (LF-, NF-, RB-) und Architektur (Module, Schichten, Ports, Abläufe) | vor jeder Änderung die betroffenen Anforderungen/Abschnitte prüfen; **dauerhaft einzuhalten** (Abschnitt 4) |
| [`BUILDING.md`](BUILDING.md) | benötigte Entwicklerwerkzeuge mit Versionen und Einrichtung | bei Build-Problemen und neuen Werkzeugen |
| [`PROGRESS.md`](PROGRESS.md) | Stand, Meilensteine, Entscheidungen (D-, K-, T-Nummern), Arbeitsumgebung, plattformabhängiger Code | **zu Beginn jeder Sitzung lesen**, nach jedem Arbeitsschritt aktualisieren |
| [`BUGS.md`](BUGS.md) | wiederkehrende Build-/Test-/Werkzeugprobleme (B-Nummern) mit Symptom → Ursache → Abhilfe | bei jedem Build- oder Testfehler **zuerst hier nachsehen**; neue wiederkehrende Probleme eintragen |
| [`planning/abweichungen_planung.txt`](planning/abweichungen_planung.txt) | Abweichungen des Produkts von Lastenheft/Architektur und vom Nutzer gewünschte Anforderungsänderungen | bei jeder Anforderungsänderung ergänzen (Abschnitt 4) |

Bei Konflikt gilt: Anweisung des Nutzers im Chat > diese Datei > `PROGRESS.md`/`BUGS.md`.

---

## 1. Die wichtigsten Regeln

1. **IMPORTANT: Nie außerhalb des Arbeitsverzeichnisses lesen.** Arbeitsverzeichnis ist
   `C:\Development\Analog Scan` (Repository `AnalogScan/` und Testbilder `TestImages/`).
   Keine Dateien in Benutzer-, System-, vcpkg- oder Programmordnern lesen oder durchsuchen.
   Werkzeuge aufrufen (cmake, ctest, clang-cl, ISCC, wsl) ist erlaubt, ihre Installationsordner
   zu durchsuchen nicht. Fehlt ein Werkzeug: den Nutzer fragen, nicht suchen.
2. **Testbilder nur lesen.** `TestImages/` nie ändern, verschieben oder löschen.
3. **Nur ändern, was ausdrücklich erfragt wurde.** Keine Verbesserungen nebenbei, kein
   Umformatieren, keine ungefragten Umbenennungen. Auffälligkeiten **nennen**, nicht beheben.
4. **Einfache Lösung zuerst.** Etablierte Bibliotheksfunktionen (OpenCV, Qt, …) vor Eigenbau;
   keine versteckte Automatik – was das Bild verändert, ist sichtbar und abschaltbar.
5. **Kein verstecktes Gedächtnis.** Erinnerungen nur in `PROGRESS.md` und `BUGS.md`
   (eingecheckt). Das Auto-Memory unter `~/.claude/projects/*/memory/` wird **nicht** benutzt.
6. **IMPORTANT: Planung einhalten.** Lastenheft und Architektur in `planning/` sind
   verbindlich und gelten dauerhaft. Jede Änderung muss zu ihnen passen; Abweichungen nur mit
   Zustimmung des Nutzers, und dann protokolliert. Die Dokumente selbst ändert Claude nicht
   (siehe Abschnitt 4).

## 2. Ablauf einer Aufgabe

1. **Plan vor Umsetzung** – bei allem, was über eine einzelne offensichtliche Änderung
   hinausgeht: was, in welchen Dateien, in welcher Reihenfolge, warum; echte Alternativen mit
   Empfehlung. Freigabe abwarten.
2. **Betroffene Stellen vorher auflisten** – bei Änderungen über mehrere Dateien erst eine
   Tabelle (Datei | Zeile | was dort steht), dann ändern.
3. **Programmfehler zuerst per Test reproduzieren**, dann beheben (Test bleibt).
4. **Projektänderungen vollständig nachziehen:** neue Dateien/Module in der jeweiligen
   `CMakeLists.txt`, Abhängigkeiten in `vcpkg.json`, Modulregeln in
   `tools/architecture_rules.json`.
5. **Danach:** `PROGRESS.md` aktualisieren; wiederkehrende Probleme in `BUGS.md`;
   Anforderungsänderungen in `planning/abweichungen_planung.txt`.
6. **Bericht:** ein bis zwei Sätze, was geändert wurde und warum. Ungeprüftes als ungeprüft,
   Geratenes als geraten kennzeichnen. Offene Punkte am Ende.

## 3. Bauen und Testen

### Grundsätze

- **Jeder Build läuft mit allen Tests** (`ctest` über das Test-Preset, alle Labels:
  `unit`, `component`, `e2e`, `arch`). Nur wenn der Nutzer ausdrücklich einen
  **„schnellen Build“** verlangt, entfällt der Testlauf – im Bericht dann deutlich sagen:
  „ungetestet“.
- Ein Build gilt nur als erfolgreich, wenn **alle** Tests grün sind. Fehlschläge mit Ausgabe
  berichten, nicht verschweigen oder Tests abschalten.
- **Windows ist Standard.** Installer: Ziel `installer` im Release.
- **Linux nur auf ausdrückliche Aufforderung** und nur, wenn eine passende WSL existiert
  (`wsl -l -v` zeigt eine Distribution mit clang, CMake, Ninja und vcpkg, siehe `PROGRESS.md`
  → Arbeitsumgebung). Fehlt sie: melden, nicht installieren.
- Systemweite Installationen (Compiler, Build Tools, Inno Setup, WSL) nur nach Rückfrage.

### Windows (aus PowerShell bzw. Developer-Umgebung, siehe B-01, B-48)

Voraussetzungen: siehe [`BUILDING.md`](BUILDING.md). Neue Werkzeuge oder Versionen dort
nachtragen.

```
cmake --preset windows-release -DAUTONEG_TESTDATA_DIR="C:/Development/Analog Scan/TestImages" -DVCPKG_INSTALLED_DIR=C:/vcpkg/installed-autoneg   # B-49
cmake --build --preset windows-release
ctest --preset windows-release --timeout 600          # entfällt nur beim schnellen Build
cmake --build --preset windows-release --target installer
```

Ergebnis: `build/Release_Win/installer/AutoNeg-<Version>-Setup-x64.exe`.
Debug entsprechend mit `windows-debug` (kein Installer).

### Linux (nur auf Aufforderung, WSL)

Presets `linux-debug`, `linux-release` (Installer `.sh` über CPack), Prüfbauten `linux-gcc`,
`linux-asan`, `linux-tsan`. Aufruf aus Git-Bash siehe B-05, Parallelität siehe B-09,
Python-Umgebung siehe B-17.

## 4. Anforderungen und Planung

- Planungsdokumente liegen in `planning/` (`lastenheft_autoneg.tex`, `architektur_autoneg.tex`
  und PDFs). Sie sind **verbindlich und dauerhaft einzuhalten**:
  - Vor jeder Umsetzung die betroffenen Anforderungen (ID nennen) und Architekturabschnitte
    lesen; der Plan (Abschnitt 2) nennt sie.
  - Neue Module, Abhängigkeiten, Ports und Fremdbibliotheken nur so, wie die Architektur sie
    vorsieht (Schichtenregel, Fremdbibliothek nur im Adapter).
  - Abnahmekriterien der Anforderungen sind Testvorgaben; Tests verweisen auf die ID bzw. das
    Szenario.
  - Würde eine Aufgabe die Planung verletzen: **vorher** darauf hinweisen und Zustimmung
    einholen, nicht stillschweigend abweichen.
- **Claude ändert die Planungsdokumente nicht** – auch nicht automatisch per Skript.
- Jede vom Nutzer verlangte oder bei der Arbeit entstehende **Änderung einer Anforderung**
  (neu, geändert, entfallen, verschoben) wird in `planning/abweichungen_planung.txt` im
  Abschnitt „Änderungsprotokoll“ festgehalten: Datum (absolut), Anforderungs-ID, alt → neu,
  Anlass (Nutzerwunsch / Umsetzung), betroffene Dateien. Der Nutzer arbeitet die Einträge
  später selbst in die Planungsdokumente ein.
- Weicht ein Wunsch des Nutzers von einer Anforderung ab: kurz darauf hinweisen, dann
  wie gewünscht umsetzen und eintragen.

## 5. Technischer Stack

- **C++23** (`std::expected`), Compiler nur **clang** (Windows `clang-cl` mit MSVC-STL,
  Linux `clang`), GCC als Kompatibilitätsbau unter Linux. Kein MSVC-Compiler (`cl`).
- **Qt 6** über vcpkg (nur im Modul `ui` und im Druckadapter), OpenCV, LibRaw, OpenImageIO,
  Little CMS, oneTBB, Highway, spdlog, xxHash, gtest.
- **CMake-Presets + Ninja + vcpkg (Manifest)**, Build-Ordner `build/<Bau>/autoneg`.
  Es gibt **keine** `.sln`/`.vcxproj`.
- Architekturregeln (Module, Schichten, Fremd-Header nur im Adapter) werden bei jedem Build
  geprüft (`tools/check_architecture.py`); Verstöße nicht umgehen, sondern melden.
- Ordner `build`, `out`, `vcpkg_installed`, `.git` nie durchsuchen oder ändern.

## 6. Code-Regeln

- Stil nach `.clang-format` / `.clang-tidy`; im Zweifel den umliegenden Code nachahmen
  (Deutsch in Kommentaren und Bezeichnern der Oberfläche, Zeilenenden LF, UTF-8).
- Implementierung in die `.cpp`; im Header nur Templates und triviale Einzeiler.
- **Kein rohes `new`/`delete`** – `std::unique_ptr`/`std::shared_ptr`
  (Qt-Parent-Ownership ist erlaubt). Fremde Zeiger vor Benutzung auf `nullptr` prüfen.
- **Fehler explizit behandeln** – `base::Expected`/`std::optional` zurückgeben oder die
  Ausnahme behandeln.
- `const`/`constexpr` wo passend, `override` bei überschriebenen virtuellen Funktionen.
- Jeden benutzten Standard-Header selbst einbinden (Linux, B-20/B-44).
- **Lesbar statt clever:** sprechende Namen, eine Funktion = eine Aufgabe, Kommentare
  erklären das *Warum*. Bewusste Abweichungen kommentieren.
- **Keine Platzhalter** wie `// ... Rest wie gehabt` – geänderte Blöcke vollständig.
- **Geratenes markieren:** `/// geraten – bitte prüfen` im Code **und** im Bericht.

## 7. Fehler beheben

- Zuerst `BUGS.md` prüfen, bei Laufzeitfehlern im Debug-Bau das neueste Sitzungsprotokoll
  (`%LOCALAPPDATA%\AutoNeg\logs` – liegt außerhalb des Arbeitsverzeichnisses: den Nutzer
  bitten, es bereitzustellen).
- **Ursachen zählen, nicht Meldungen:** Tabelle *Ursache | Anzahl Meldungen | Status*.
- **Meldung ≠ Ursache:** bei Header-Konflikten rückwärts suchen (auch transitiv).

## 8. Werkzeuge

- Hilfs- und Änderungsskripte in den **Scratchpad**, nicht ins Projekt; dauerhaft nützliche
  Werkzeuge nach `tools/`.
- Änderungsskripte **scheitern lassen** (`assert`), wenn ihr Suchmuster nicht mehr passt.
- Python unter Windows mit `-X utf8`, Dateien mit `newline="\n"` schreiben (B-03, B-08).

## 9. Antworten

- **Deutsch, kurz und prägnant.** Tabellen statt Fließtext, wo es passt.
- **Ergebnis zuerst**, Begründung danach.
- **Bei Unsicherheit nachfragen** statt annehmen.
- **Ehrlich:** Ungeprüftes, Geratenes und Fehlgeschlagenes als solches benennen.
- Datum immer absolut (`2026-12-03`), nie „gestern“.
