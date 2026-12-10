#!/usr/bin/env bash
# Installiert alle Entwicklerwerkzeuge für AutoNeg unter Linux / WSL (siehe BUILDING.md).
# Aufruf: bash tools/setup/install_tools_linux.sh [vcpkg-Ordner]   (Standard: ~/vcpkg)
#
# Unterstützt: Arch (geprüft, WSL), Debian/Ubuntu und Fedora (Paketlisten ungeprüft).
# Kann mehrfach laufen; vorhandene Pakete werden übersprungen.
set -euo pipefail

VCPKG_DIR="${1:-$HOME/vcpkg}"
VCPKG_BASELINE="664933b8d385dfc01f4e0cdff4c7c74e71f6a740" # aus vcpkg.json
PYENV_DIR="$HOME/pyenv"
PYTHON_PACKAGES=(numpy pillow tifffile imagecodecs rawpy pypdf)

step() { printf '\n==> %s\n' "$*"; }

# root braucht kein sudo (WSL-Arch läuft als root)
SUDO=""
if [ "$(id -u)" -ne 0 ]; then
    command -v sudo >/dev/null || { echo "sudo fehlt – bitte als root ausführen" >&2; exit 1; }
    SUDO="sudo"
fi

[ -r /etc/os-release ] || { echo "/etc/os-release fehlt – Distribution unbekannt" >&2; exit 1; }
. /etc/os-release
DISTRO="${ID} ${ID_LIKE:-}"

# --- 1. Systempakete ---------------------------------------------------------
step "Systempakete (${PRETTY_NAME:-$ID})"
case "$DISTRO" in
    *arch*)
        # Arch unterstützt nur Komplett-Updates (BUGS.md B-02)
        $SUDO pacman -Syu --needed --noconfirm \
            base-devel git curl tar zip unzip \
            clang lld compiler-rt openmp gcc \
            cmake ninja python \
            autoconf autoconf-archive automake libtool pkgconf bison flex \
            ttf-dejavu
        ;;
    *debian*|*ubuntu*)
        # X11-/OpenGL-Entwicklerpakete für den Qt-Bau durch vcpkg – geraten, bitte prüfen
        $SUDO apt-get update
        $SUDO apt-get install -y \
            build-essential git curl tar zip unzip \
            clang lld libomp-dev \
            cmake ninja-build python3 python3-venv python3-pip \
            autoconf autoconf-archive automake libtool pkg-config bison flex \
            fonts-dejavu-core linux-libc-dev \
            libx11-dev libx11-xcb-dev '^libxcb.*-dev' libxkbcommon-dev libxkbcommon-x11-dev \
            libxi-dev libxrender-dev libgl1-mesa-dev libegl1-mesa-dev libglu1-mesa-dev
        ;;
    *fedora*|*rhel*)
        # X11-/OpenGL-Entwicklerpakete für den Qt-Bau durch vcpkg – geraten, bitte prüfen
        $SUDO dnf install -y \
            gcc gcc-c++ make git curl tar zip unzip perl \
            clang lld libomp-devel \
            cmake ninja-build python3 \
            autoconf autoconf-archive automake libtool pkgconf bison flex \
            dejavu-sans-fonts \
            libX11-devel libxcb-devel libxkbcommon-devel libxkbcommon-x11-devel \
            libXi-devel libXrender-devel mesa-libGL-devel mesa-libEGL-devel mesa-libGLU-devel
        ;;
    *)
        echo "Distribution '$ID' wird nicht unterstützt – Pakete siehe BUILDING.md" >&2
        exit 1
        ;;
esac

# Hinweis zur Compilerversion: zuletzt geprüft mit clang 23 (C++23)
clang_major="$(clang -dumpversion 2>/dev/null | cut -d. -f1 || true)"
echo "clang-Version: ${clang_major:-unbekannt} (zuletzt geprüft: 23)"
cmake --version | head -n 1

# --- 2. Python-Umgebung für die Tests (B-17) ---------------------------------
step "Python-Umgebung $PYENV_DIR"
if [ ! -x "$PYENV_DIR/bin/python" ]; then
    python3 -m venv "$PYENV_DIR"
fi
"$PYENV_DIR/bin/pip" install --upgrade pip
"$PYENV_DIR/bin/pip" install --upgrade "${PYTHON_PACKAGES[@]}"

# --- 3. vcpkg ------------------------------------------------------------------
step "vcpkg nach $VCPKG_DIR"
if [ ! -d "$VCPKG_DIR/.git" ]; then
    git clone https://github.com/microsoft/vcpkg "$VCPKG_DIR"
fi
if ! git -C "$VCPKG_DIR" cat-file -e "${VCPKG_BASELINE}^{commit}" 2>/dev/null; then
    echo "Baseline fehlt im Klon, hole Aktualisierungen ..."
    git -C "$VCPKG_DIR" pull --ff-only
fi
if [ ! -x "$VCPKG_DIR/vcpkg" ]; then
    "$VCPKG_DIR/bootstrap-vcpkg.sh" -disableMetrics
fi

# --- 4. Umgebungsvariablen in ~/.profile ---------------------------------------
step "Umgebungsvariablen in ~/.profile"
add_profile_line() {
    grep -qxF "$1" "$HOME/.profile" 2>/dev/null || echo "$1" >> "$HOME/.profile"
}
add_profile_line "export VCPKG_ROOT=\"$VCPKG_DIR\""
# WSL stürzt bei voller Parallelität ab (B-09)
if grep -qi microsoft /proc/version 2>/dev/null; then
    add_profile_line "export VCPKG_MAX_CONCURRENCY=4"
    echo "WSL erkannt: VCPKG_MAX_CONCURRENCY=4 gesetzt; Ninja mit -j 8 aufrufen"
fi

step "Fertig"
echo "Neue Shell öffnen (oder: . ~/.profile)."
echo "CMake mit -DPython3_EXECUTABLE=$PYENV_DIR/bin/python konfigurieren (B-17)."
