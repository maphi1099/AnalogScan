# AutoNeg bauen – Entwicklerwerkzeuge

Alle Werkzeuge, die man zum Bauen, Testen und Paketieren von AutoNeg braucht. Die
Bibliotheken (Qt, OpenCV, LibRaw, OpenImageIO, Little CMS, oneTBB, Highway, spdlog, xxHash,
gtest) installiert man **nicht** selbst: vcpkg baut sie beim ersten Konfigurieren aus
`vcpkg.json`.

Die Versionen sind die zuletzt erfolgreich benutzten (siehe `PROGRESS.md` → Arbeitsumgebung).
Neuere Versionen gehen meist auch; Mindestversionen sind ausdrücklich genannt.

## Automatische Installation

| System | Aufruf | Hinweis |
|---|---|---|
| Windows | Doppelklick auf `tools\setup\install_tools_windows.cmd` (optional `-VcpkgRoot D:\vcpkg`) | installiert per winget, fragt für die Build Tools nach Administratorrechten |
| Linux / WSL | `bash tools/setup/install_tools_linux.sh [vcpkg-Ordner]` | Arch geprüft; Debian/Ubuntu/Fedora-Paketlisten ungeprüft |

Beide Skripte überspringen Vorhandenes und können mehrfach laufen. Danach Terminal neu starten.
Die Tabellen unten zeigen, was sie installieren.

## Windows (Standard)

| Werkzeug | Version | Wofür | Installation |
|---|---|---|---|
| Visual Studio 2022 Build Tools | MSVC ≥ 14.44, Windows SDK 10.0.26100 | Standardbibliothek, CRT und SDK für clang-cl (der MSVC-Compiler selbst wird nicht benutzt) | `winget install Microsoft.VisualStudio.2022.BuildTools`, im Installer Workload **„Desktopentwicklung mit C++“** und **Windows 11 SDK 10.0.26100** wählen |
| LLVM (clang-cl) | 23.1.3 | Compiler (C++23), `clang-format` | `winget install LLVM.LLVM`; `C:\Program Files\LLVM\bin` in den `PATH` |
| CMake | ≥ 3.28 (benutzt 4.4) | Build-System, Presets | `winget install Kitware.CMake` |
| Ninja | ≥ 1.11 | Generator | `winget install Ninja-build.Ninja` |
| vcpkg | Baseline `664933b8d385dfc01f4e0cdff4c7c74e71f6a740` muss in der Historie sein | Drittbibliotheken | `git clone https://github.com/microsoft/vcpkg C:\vcpkg` → `C:\vcpkg\bootstrap-vcpkg.bat -disableMetrics` → Benutzervariable `VCPKG_ROOT=C:\vcpkg` |
| Python | ≥ 3.10 | Architekturprüfung, Übersetzungsprüfung, Testwerkzeuge | `winget install Python.Python.3.12` |
| Python-Pakete | – | Komponententests K-02, K-05, K-15 | `python -m pip install numpy pillow tifffile imagecodecs rawpy pypdf` |
| Inno Setup | 6 | Windows-Installer (Ziel `installer`) | `winget install JRSoftware.InnoSetup`; `ISCC.exe` in den `PATH` |
| Git | beliebig | Quellcode, vcpkg | `winget install Git.Git` |

Optional:

| Werkzeug | Wofür | Installation |
|---|---|---|
| LaTeX (MiKTeX oder TeX Live) | Handbuch `docs/handbuch/handbuch.tex`, Planungsdokumente setzen | `winget install MiKTeX.MiKTeX` |
| VS Code + CMake Tools, clangd | Entwicklung (`.vscode/extensions.json`) | – |

### Umgebung

clang-cl braucht die VS-Umgebung (`INCLUDE`, `LIB`). Entweder aus der „Developer PowerShell
for VS 2022“ arbeiten oder vorher `vcvars64.bat` aufrufen; VS Code mit CMake Tools richtet
sie selbst ein. LLVM muss danach noch im `PATH` stehen (BUGS.md B-01, B-48).

### Bauen

```
cmake --preset windows-release -DAUTONEG_TESTDATA_DIR="<Pfad zu den Testbildern>"
# Enthält der Projektpfad ein Leerzeichen, zusätzlich (BUGS.md B-49):
#   -DVCPKG_INSTALLED_DIR=C:/vcpkg/installed-autoneg
cmake --build --preset windows-release
ctest --preset windows-release --timeout 600
cmake --build --preset windows-release --target installer
```

Ergebnis: `build/Release_Win/installer/AutoNeg-<Version>-Setup-x64.exe`.
Der erste Lauf baut alle Bibliotheken mit vcpkg und dauert mehrere Stunden.

## Linux (WSL 2 oder nativ)

Zuletzt benutzt: WSL 2 mit Arch Linux. Unter Ubuntu/Fedora heißen die Pakete ähnlich
(z. B. `libomp-dev` statt `openmp`).

| Werkzeug | Version | Wofür | Arch-Paket |
|---|---|---|---|
| clang, lld, compiler-rt | 23.1.3 | Compiler, Sanitizer | `clang lld compiler-rt` |
| GCC | 16.1 | Kompatibilitätsbau `linux-gcc` | `gcc` |
| OpenMP für clang | – | LibRaw parallel (B-33) | `openmp` |
| CMake, Ninja | ≥ 3.28 / ≥ 1.11 | Build | `cmake ninja` |
| Python | ≥ 3.10 | Prüfungen, Tests | `python` |
| Autotools, pkgconf, bison, flex | – | vcpkg baut Qt-Abhängigkeiten (B-21) | `autoconf autoconf-archive automake libtool pkgconf bison flex` |
| zip, unzip | – | vcpkg | `zip unzip` |
| Schriften | – | PDF-/Kontaktabzug-Tests (B-27) | `ttf-dejavu` |
| vcpkg | gleiche Baseline | Drittbibliotheken | `git clone … ~/vcpkg && ~/vcpkg/bootstrap-vcpkg.sh -disableMetrics`, `VCPKG_ROOT` in `~/.profile` |
| Python-venv | – | Testpakete (B-17) | `python -m venv ~/pyenv && ~/pyenv/bin/pip install numpy pillow tifffile imagecodecs rawpy pypdf`; CMake mit `-DPython3_EXECUTABLE=$HOME/pyenv/bin/python` |

Arch: Pakete immer mit `pacman -Syu --needed …` installieren (B-02). In WSL
`VCPKG_MAX_CONCURRENCY=4` und Ninja mit `-j 8` (B-09).

Presets: `linux-debug`, `linux-release` (Installer `.sh` mit CPack), Prüfbauten
`linux-gcc`, `linux-asan`, `linux-tsan`.
