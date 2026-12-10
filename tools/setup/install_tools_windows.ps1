# Installiert alle Entwicklerwerkzeuge fuer AutoNeg unter Windows (siehe BUILDING.md).
# Aufruf: tools\setup\install_tools_windows.cmd  (oder)
#         powershell -ExecutionPolicy Bypass -File tools\setup\install_tools_windows.ps1 [-VcpkgRoot C:\vcpkg]
#
# Das Skript kann mehrfach laufen: vorhandene Werkzeuge werden uebersprungen.
# Fuer die VS Build Tools fragt Windows nach Administratorrechten (UAC).
# Datei bewusst nur ASCII: Windows PowerShell 5.1 liest .ps1 ohne BOM als ANSI.

param(
    [string]$VcpkgRoot = 'C:\vcpkg'
)

$ErrorActionPreference = 'Stop'

# vcpkg-Baseline aus vcpkg.json; muss in der Historie des vcpkg-Klons liegen
$VcpkgBaseline = '664933b8d385dfc01f4e0cdff4c7c74e71f6a740'
$PythonPackages = @('numpy', 'pillow', 'tifffile', 'imagecodecs', 'rawpy', 'pypdf')
$VsComponents = @(
    'Microsoft.VisualStudio.Workload.VCTools',
    'Microsoft.VisualStudio.Component.VC.Tools.x86.x64',
    'Microsoft.VisualStudio.Component.Windows11SDK.26100'
)
$VsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$VsSetup = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\setup.exe"

function Write-Step([string]$Text) {
    Write-Host ''
    Write-Host "==> $Text" -ForegroundColor Cyan
}

function Test-Command([string]$Name) {
    return [bool](Get-Command $Name -ErrorAction SilentlyContinue)
}

# PATH der laufenden Sitzung aus Benutzer- und System-PATH neu aufbauen,
# damit frisch installierte Werkzeuge sofort gefunden werden.
function Update-SessionPath {
    $machine = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $user = [Environment]::GetEnvironmentVariable('Path', 'User')
    $env:Path = "$machine;$user"
}

function Add-UserPath([string]$Dir) {
    if (-not (Test-Path $Dir)) {
        Write-Warning "Ordner fehlt, nicht in PATH eingetragen: $Dir"
        return
    }
    $user = [Environment]::GetEnvironmentVariable('Path', 'User')
    if ($null -eq $user) { $user = '' }
    $entries = $user.Split(';') | Where-Object { $_ -ne '' }
    if ($entries -contains $Dir) {
        Write-Host "PATH enthaelt bereits $Dir"
        return
    }
    $newPath = (($entries + $Dir) -join ';')
    [Environment]::SetEnvironmentVariable('Path', $newPath, 'User')
    Write-Host "PATH (Benutzer) ergaenzt: $Dir"
    Update-SessionPath
}

function Install-WingetPackage([string]$Id, [string[]]$ExtraArgs = @()) {
    winget list --id $Id -e --accept-source-agreements | Out-Null
    if ($LASTEXITCODE -eq 0) {
        Write-Host "$Id ist bereits installiert"
        return
    }
    Write-Host "Installiere $Id ..."
    $arguments = @('install', '--id', $Id, '-e', '--accept-package-agreements', '--accept-source-agreements') + $ExtraArgs
    & winget @arguments
    if ($LASTEXITCODE -ne 0) {
        throw "winget konnte $Id nicht installieren (Exitcode $LASTEXITCODE)"
    }
    Update-SessionPath
}

# --- Voraussetzung -------------------------------------------------------
if (-not (Test-Command 'winget')) {
    throw 'winget fehlt. Bitte "App Installer" aus dem Microsoft Store installieren.'
}

# --- 1. Visual Studio 2022 Build Tools -------------------------------------
Write-Step 'Visual Studio 2022 Build Tools (C++-Workload, Windows SDK 26100)'
$vsWithCpp = $null
if (Test-Path $VsWhere) {
    $vsWithCpp = & $VsWhere -version '[17.0,18.0)' -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.Windows11SDK.26100 `
        -property installationPath
}
if ($vsWithCpp) {
    Write-Host "Vorhanden: $vsWithCpp"
} else {
    $addArgs = ($VsComponents | ForEach-Object { "--add $_" }) -join ' '
    $buildTools = $null
    if (Test-Path $VsWhere) {
        $buildTools = & $VsWhere -version '[17.0,18.0)' -products Microsoft.VisualStudio.Product.BuildTools -property installationPath
    }
    if ($buildTools) {
        # Build Tools vorhanden, aber ohne C++-Workload/SDK: Komponenten nachinstallieren
        Write-Host "Ergaenze Komponenten in $buildTools ..."
        $modifyArgs = "modify --installPath `"$buildTools`" $addArgs --includeRecommended --passive --norestart"
        $proc = Start-Process -FilePath $VsSetup -ArgumentList $modifyArgs -Verb RunAs -Wait -PassThru
        if ($proc.ExitCode -ne 0 -and $proc.ExitCode -ne 3010) {
            throw "VS-Installer meldet Exitcode $($proc.ExitCode)"
        }
    } else {
        Install-WingetPackage 'Microsoft.VisualStudio.2022.BuildTools' `
            @('--override', "--wait --passive --norestart $addArgs --includeRecommended")
    }
}

# --- 2. LLVM (clang-cl) ----------------------------------------------------
Write-Step 'LLVM (clang-cl, clang-format)'
Install-WingetPackage 'LLVM.LLVM'
Add-UserPath "$env:ProgramFiles\LLVM\bin"

# --- 3. CMake, Ninja, Git --------------------------------------------------
Write-Step 'CMake, Ninja, Git'
if (Test-Command 'cmake') { Write-Host 'cmake vorhanden' } else { Install-WingetPackage 'Kitware.CMake' }
if (Test-Command 'ninja') { Write-Host 'ninja vorhanden' } else { Install-WingetPackage 'Ninja-build.Ninja' }
if (Test-Command 'git') { Write-Host 'git vorhanden' } else { Install-WingetPackage 'Git.Git' }

# --- 4. Inno Setup 6 -------------------------------------------------------
# CMake sucht ISCC selbst in den Standardordnern (cmake/AutoNegInstall.cmake), PATH ist nicht noetig.
Write-Step 'Inno Setup 6'
Install-WingetPackage 'JRSoftware.InnoSetup'

# --- 5. Python und Testpakete ----------------------------------------------
Write-Step 'Python und Testpakete'
if (Test-Command 'python') {
    Write-Host "python vorhanden: $((Get-Command python).Source)"
} else {
    Install-WingetPackage 'Python.Python.3.12'
}
& python -m pip install --upgrade @PythonPackages
if ($LASTEXITCODE -ne 0) { throw 'pip install fehlgeschlagen' }

# --- 6. vcpkg ---------------------------------------------------------------
Write-Step "vcpkg nach $VcpkgRoot"
if ($VcpkgRoot.Contains(' ')) {
    Write-Warning 'Pfad mit Leerzeichen: einige vcpkg-Ports scheitern daran.'
}
if (-not (Test-Path "$VcpkgRoot\.git")) {
    & git clone https://github.com/microsoft/vcpkg $VcpkgRoot
    if ($LASTEXITCODE -ne 0) { throw 'git clone vcpkg fehlgeschlagen' }
} else {
    Write-Host 'vcpkg-Klon vorhanden'
}
# PowerShell 5.1 wertet Ausgaben nativer Programme auf stderr bei 'Stop' als Fehler; hier
# ist ein Fehlschlag erwartet (Baseline fehlt), deshalb kurz auf 'Continue'.
$ErrorActionPreference = 'Continue'
& git -C $VcpkgRoot cat-file -e "$VcpkgBaseline^{commit}" 2>$null
$baselineMissing = ($LASTEXITCODE -ne 0)
$ErrorActionPreference = 'Stop'
if ($baselineMissing) {
    Write-Host 'Baseline fehlt im Klon, hole Aktualisierungen ...'
    & git -C $VcpkgRoot pull --ff-only
    if ($LASTEXITCODE -ne 0) { throw 'git pull in vcpkg fehlgeschlagen' }
}
if (-not (Test-Path "$VcpkgRoot\vcpkg.exe")) {
    & "$VcpkgRoot\bootstrap-vcpkg.bat" -disableMetrics
    if ($LASTEXITCODE -ne 0) { throw 'bootstrap-vcpkg fehlgeschlagen' }
}
[Environment]::SetEnvironmentVariable('VCPKG_ROOT', $VcpkgRoot, 'User')
$env:VCPKG_ROOT = $VcpkgRoot
Write-Host "VCPKG_ROOT (Benutzer) = $VcpkgRoot"

# --- Abschluss --------------------------------------------------------------
Write-Step 'Pruefung'
foreach ($tool in 'cmake', 'ninja', 'clang-cl', 'git', 'python') {
    $cmd = Get-Command $tool -ErrorAction SilentlyContinue
    if ($cmd) { Write-Host ("{0,-10} OK   {1}" -f $tool, $cmd.Source) }
    else { Write-Host ("{0,-10} FEHLT" -f $tool) -ForegroundColor Red }
}
Write-Host ''
Write-Host 'Fertig. Bitte Terminal (und Claude Code / VS Code) neu starten, damit PATH und VCPKG_ROOT gelten.' -ForegroundColor Green
