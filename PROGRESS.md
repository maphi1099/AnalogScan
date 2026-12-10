# PROGRESS – AutoNeg 1.0

Arbeitsgedächtnis zwischen Sitzungen. **Zu Beginn jeder Sitzung zuerst lesen**, nach jedem Arbeitsschritt aktualisieren.
Wiederkehrende Entwicklungsprobleme stehen in `BUGS.md`, Abweichungen von der Planung in `../Planning/abweichungen_planung.txt`.

Stand: 06.11.2026 – **Rückmeldungen des Nutzers umgesetzt: Bedienung (Zoom, Ziehen, Import), Film-Farbprofil (D-22), OpenCV-Standardfunktionen im CpuBackend (D-21), Staubretusche mit Formen (K-M10-23); Windows 375/375.** Offen: Linux-Bau und -Tests (nur auf Ansage), Leistungsmessung mit OpenCV, Vorschau p95 noch über 100 ms, Annotationen für K-11, OE-03 (Lizenz der Anwendung).

## Ablage

| Ort | Inhalt |
|---|---|
| `D:\Development\AutoNeg\AnalogScan\` | Git-Repository (Remote `github.com/maphi1099/AnalogScan`, Zweig `main`, Autor Max Philipp): gesamter Quellcode, `PROGRESS.md`, `BUGS.md` |
| `..\Planning\` | `lastenheft_autoneg.tex` (0.6), `architektur_autoneg.tex` (0.4), `Handbuch-Autoneg.tex` (Kopie von `docs/handbuch/handbuch.tex`), `reflexion_autoneg.tex` mit `reflexion_bilder/`, `abweichungen_planung.txt`; PDFs älterer Stände |
| `..\Testing\` | `testszenarien_autoneg.xlsx` (126 U, 20 K, 50 E), `Data\` (nur lesen) |
| `..\CLAUDE.md` | Projektregeln (liegt außerhalb des Repositorys) |

### Testdaten (Stand 19.10.2026)

- 448 Sony-ARW einer **ILCE-7RM4** (61 MP, je ca. 62 MB), alle Kleinbild mit sichtbarer Perforation.
- 1 Fujifilm-RAF: `Fuji RAW/MSCF0358.RAF`, **X-E5** (X-Trans), 35 MB. Ggf. folgen TIFF.
- Keine Soll-Annotationen, keine Hasselblad- und Fremdhersteller-Dateien, kein Mittelformat, keine defekten Dateien, keine erkennbare Leeraufnahme.

Vorläufige Einordnung nach dem eingebetteten Vorschaubild des jeweils ersten Scans (vom Nutzer zu bestätigen):

| Ordner | Dateien | Vermutung |
|---|---|---|
| `Testing/Data/*.ARW` (DSC08009–08082) | 64 | Dia |
| `100MSDCF` | 43 | Dia |
| `100MSDCF-2` | 37 | S/W-Negativ |
| `101MSDCF` | 29 | Dia (Sichtprüfung M3) |
| `101MSDCF-2` | 52 | gemischt: S/W-Negativ (DSC07505) und Farbnegativ (DSC07531) |
| `102MSDCF`, `102MSDCF-2`, `103MSDCF` | 33 / 36 / 43 | Farbnegativ |
| `Ali` | 36 | S/W-Negativ |
| `Ying` | 36 | S/W-Negativ |
| `Marius Götz` | 39 | S/W-Negativ (erstes Bild unscharfe Leuchtfläche) |
| `Fuji RAW` | 1 | S/W-Negativ |

### Arbeitsumgebung

- Windows 11: CMake 4.4.4, Ninja, LLVM/clang-cl 23.1.3, Build Tools 2022 mit MSVC 14.44.35207 (nur STL/Linker-Umgebung) und Windows SDK 10.0.26100.0, vcpkg `D:\vcpkg` (Commit `664933b8…`, 18.10.2026, `VCPKG_ROOT` als Benutzervariable), Python 3.12. clang-cl braucht die VS-Umgebung (B-01).
- WSL 2 Arch Linux (Benutzer root): clang 23.1.3, GCC 16.1.1, CMake 4.4.4, Ninja 1.13.2, Python 3.14.8, vcpkg `/root/vcpkg` (gleicher Commit, `VCPKG_ROOT` in `/root/.profile`). Aufruf aus Git-Bash siehe B-05.

## Meilensteine

| MS | Inhalt | Status | Umgesetzte Szenarien |
|---|---|---|---|
| M0 | Projektgerüst, Presets, vcpkg, Architekturprüfung | Fertig, OK am 19.10.2026 | – (kein Szenario) |
| M1 | base, model, image, ports | Fertig, OK am 22.10.2026 | U-MOD-01…13, U-IMG-01…04 (alle grün) |
| M2 | Pipeline, CPU-Backend | Fertig, OK am 22.10.2026 | U-PIP-01…18, U-BCK-01…06 (alle grün; U-BCK-01 mit Toleranz nach T-07) |
| M3 | Verarbeitungsschritte, Multigrade, Negativ-Generator | Fertig (Weiterarbeit auf Anweisung des Nutzers, OK formal offen) | U-STP-01…28, K-08, K-09, K-10 (alle grün) |
| M4 | LibRaw, OIIO, LCMS, Vertragstests | Fertig (Weiterarbeit auf Anweisung, OK formal offen) | K-01…K-05, K-07, K-14 (Teil Dateien/Farbe) |
| M5 | Analyse, K-11 | **Technik fertig, K-11 wartet auf Annotationen (L-06/L-07)** | U-ANA-01…12, K-14 (IVision) |
| M6 | Datenhaltung und Anwendung | Fertig (autonom, D-15) | U-DAT-01…15, U-APP-01…16, K-14 (ITaskExecutor) |
| M7 | Kontaktabzug | Fertig (autonom, D-15) | U-LAY-01…09, K-15 |
| M8 | Oberfläche, E2E | Fertig (autonom, D-15); Lücken siehe K-M8-11 | U-UI-01…05, K-14 (Repositories, Cache), E-01…03, E-05, E-09, E-10, E-12, E-13 (Teil), E-15, E-17…E-19, E-21…E-29, E-30, E-31…E-34, E-36, E-38, E-39, E-41…E-46, E-48 |
| M9 | CLI (am 05.11.2026 entfernt, K-M10-18), Leistung, Abschluss | Fertig (autonom, D-15) | K-16, K-17 (entfallen), K-18 (Messprogramm, T-17), K-20, E-49 (über K-18) |

### M0 – Ergebnis

Dateien:
- `CMakeLists.txt` (C++23, nur Clang/GCC zugelassen, Optionen `AUTONEG_BUILD_TESTS`, `AUTONEG_CHECK_ARCHITECTURE`, `AUTONEG_ARCH_VIOLATION_DEMO`, `AUTONEG_SANITIZER`, `AUTONEG_TESTDATA_DIR`)
- `CMakePresets.json`: `windows-clang`, `linux-clang`, `linux-gcc`, `linux-clang-asan`, `linux-clang-tsan`; Build-/Test-Presets `<preset>-debug`, `-release` (Sanitizer nur Debug). Ninja Multi-Config, Ausgabe `build/<preset>`. (Seit 26.10.2026 ersetzt, siehe „Ordnerstruktur vereinfacht“.)
- `vcpkg.json`: Baseline `664933b8d385dfc01f4e0cdff4c7c74e71f6a740`; Standard nur `gtest`; Features `raw`, `imageio`, `color`, `vision`, `threading`, `persistence`, `hashing`, `logging`, `gui` (noch nicht aktiviert).
- `cmake/AutoNegModule.cmake` (`autoneg_add_module`, `autoneg_add_program`, `autoneg_finalize_architecture`), `cmake/AutoNegWarnings.cmake` (Warnungen als Fehler, Sanitizer), `cmake/AutoNegTest.cmake` (`autoneg_add_test` mit Labels unit/component/e2e; linkt nur `GTest::gmock_main`; zusätzlicher CTest `<ziel>.linked` gegen still verschwundene Tests, B-07).
- 20 Module als statische Ziele mit Platzhalter `moduleName()`: `base`, `model`, `image`, `layout`, `ports`, `pipeline`, `steps`, `analysis`, `application`, `ui`, `adapter_{libraw,oiio,lcms,opencv,json,xxhash,qtprint,spdlog,tbb}`, `backend_cpu`. Kein Vulkan-Ziel.
- Programme `autoneg` (leer) und `autoneg-cli` (`--version`).
- `tools/check_architecture.py` + `tools/architecture_rules.json`: erlaubte direkte Abhängigkeiten, Fremdbibliotheken je Modul, Zyklen, Includes (Projekt-Header nur aus erlaubten Modulen, Fremd-/Qt-/OS-Header nur im zugehörigen Adapter, unbekannte Header abgelehnt). Läuft bei jedem Build (Ziel `check_architecture`) und als CTest `architecture.check`.
- `tests/architecture/test_check_architecture.py`: 15 Selbsttests mit absichtlichen Verstößen (CTest `architecture.selftest`).
- `tests/unit/model/scaffold_test.cpp`: Beispieltest.
- `.gitignore`, `.gitattributes`, `.clang-format`, `.clang-tidy`, `.vscode/extensions.json`, `.vscode/settings.json`.

Nachweise (19.10.2026):
- Windows: `windows-clang` Debug und Release bauen ohne Warnungen; je 4/4 Tests grün (`unit` 2, `arch` 2).
- Linux (WSL Arch): `linux-clang`, `linux-gcc`, `linux-clang-asan`, `linux-clang-tsan` Debug (clang auch Release): ohne Warnungen; je 4/4 grün.
- Absichtlicher Verstoß (`-DAUTONEG_ARCH_VIOLATION_DEMO=ON`, model → ports) auf beiden Systemen: Build bricht ab mit „[Abhängigkeit] model -> ports ist nicht erlaubt“ und „[Zyklus] ports -> layout -> model -> ports“.
- `clang-format --dry-run --Werror` auf allen Quellen: sauber.
- Gefundener Fehler B-07 (unter Windows verschwanden die gtest-Tests still): zuerst mit `autoneg_test_model.linked` reproduziert, dann behoben.

### M1 – Ergebnis

Umgesetzt (Architektur 9.1, 9.2, 9.9–9.11 mit A-01…A-07; Abweichungen K-M1-01…14 in `abweichungen_planung.txt`):
- `autoneg::base`: `error.hpp` (Error, ErrorCode, Expected, makeError), `hash.hpp` (Hasher), `geometry.hpp` (Vec3, Point2, Size, Mat3, Mat2x3), `bytes.hpp`.
- `autoneg::model`: `ids.hpp` (FrameId, RollId, StepId, UndoGroupId), `film.hpp` (FilmType, Rating, Origin, SourceFormat, FilmInfo, SourceInfo), `values.hpp` (NormPoint, NormRect, Curve, Spot, SpotList), `param_set.hpp` (ParamValue, ParamSet), `edit_entry.hpp`, `edit_list.hpp`, `edit_history.hpp` (Revision, EditHistory), `roll.hpp` (Frame, Roll), `json_value.hpp`.
- `autoneg::image`: `image_spec.hpp` (PixelFormat, ColorSpace, MemoryLocation, ImageSpec, Roi), `storage.hpp` (IStorage, AlignedAllocator, HostStorage, DeviceStorage), `image_buffer.hpp` (ImageBuffer, ImageView), `tile_grid.hpp` (Tile, TileGrid), `cancel_token.hpp`, `pixel_program.hpp` (Lut1D, Lut3D, PixelOp, PixelProgram), `warp_plan.hpp`, `histogram.hpp`.
- `autoneg::ports` (nur Schnittstellen): `raw_decoder.hpp`, `image_io.hpp`, `color.hpp`, `compute_backend.hpp` (KernelContext, IComputeBackend), `vision.hpp`, `repositories.hpp` (SourceStamp, SidecarData, SidecarRef, IRollRepository, IEditRepository, IPresetRepository, ISettingsStore, ICacheStore), `services.hpp` (IContentHasher, ILogger), `task_executor.hpp` (Priority, ITaskExecutor), `inference.hpp`, `film_profile_source.hpp`. `IDocumentRenderer` folgt in M7 (K-M1-13).
- Tests: `tests/mocks` (gmock-Attrappen aller Ports, Ziel `autoneg_test_mocks`), `tests/support` (Testhilfen, Ziel `autoneg_test_support`, Ränge der Stufenfolge), Unit-Tests in `tests/unit/{base,model,image,ports}`.
- Architekturprüfung: `autoneg/mocks/` und `autoneg/testing/` nur in `tests/` erlaubt (Selbsttest 16 Fälle).

Szenarien (alle grün auf beiden Systemen): U-MOD-01, -02, -03, -04, -05, -06, -07, -08, -09, -10, -11, -12, -13; U-IMG-01, -02, -03, -04.
Zusätzliche Tests ohne Szenario (Präfix `M1_`): 13 (base, ParamSet, Roll, JsonValue, ImageBuffer, CancelToken, Ports).

Nachweise (19.10.2026): `windows-clang` Debug + Release, `linux-clang`, `linux-gcc`, `linux-clang-asan`, `linux-clang-tsan` – je 37/37 Tests grün, keine Warnungen; `clang-format --dry-run --Werror` sauber. Die festgelegte Prüfsumme in `Hasher.M1_DeterministicAndSensitive` ist auf Windows und Linux identisch.

Offen aus M1:
- Platzhalter-Implementierungen für `IInferenceRuntime` und `IFilmProfileSource` (NF-ARC-15 „vorhanden und getestet“) → M6.
- `IDocumentRenderer` → M7.

### M2 – Ergebnis

- OE-01 entschieden: Highway + oneTBB (D-13). Benchmark-Prototyp: `prototypes/oe01-benchmark/` (ERGEBNIS.md, Rohdaten Windows/Linux).
- `autoneg::pipeline`: `step.hpp` (StepDescriptor, ParamSpec, FilmTypeMask, IStep, ControlStep/PointwiseStep/GeometricStep/RegionStep, StepContext, ExecContext), `pixel_program_builder.hpp`, `warp_builder.hpp`, `step_registry.hpp`, `render.hpp` (RenderMode, RenderProfile, RenderRequest), `compiled_pipeline.hpp` (Stage, PixelPass, WarpPass, RegionPass, OutputPass, CompiledPipeline), `pipeline_compiler.hpp`, `tile_planner.hpp`, `stage_cache.hpp`, `source_provider.hpp`, `pipeline_executor.hpp`, `backend_selector.hpp`.
- `autoneg::backend::cpu`: `CpuBackend` (Highway-Zeilenkernels in `src/kernels_hwy.cpp` für Punktprogramm, Multiplikation, Gauß, Schärfen, Lichter/Tiefen; Verzerrung, Skalierung, Rauschminderung, Retusche nur parallelisiert; Histogramm mit fester Blockeinteilung). Alle Highway-Ziele inkl. EMU128 mitkompiliert.
- `image::ImageBuffer::copyRegion` für die Kachelausführung.
- Tests: `tests/reference` (skalare Referenzkernels = Definition, `ReferenceBackend` mit Aufrufzähler und Abbruch-Haken), `tests/support/test_steps.hpp` (Test-Schritte nach Architektur 5.2/Tabelle 1), `tests/unit/pipeline`, `tests/unit/backend_cpu`.
- TSan-Preset: eigenes vcpkg-Triplet `cmake/triplets/x64-linux-tsan.cmake` (Abhängigkeiten mit TSan und clang), Testprogramme auf 8 CPUs begrenzt (B-12).

Szenarien (grün auf allen 6 Konfigurationen): U-PIP-01…18, U-BCK-01…06. Zusätzlich 11 Tests mit Präfix `M2_`.
Nachweise (22.10.2026): windows-clang Debug + Release, linux-clang, linux-gcc, linux-clang-asan, linux-clang-tsan je 70/70, keine Warnungen; clang-format sauber.

Gefundene und behobene Fehler: Cache-Markierung ohne useCache (Compiler), Sicht auf temporären Puffer (Test, B-10), Testmatrizen der 90°-Drehung (Test), Include-Reihenfolge Highway (B-11), Scheinrennen TSan/oneTBB (B-12).

Offen aus M2:
- **T-07**: U-BCK-01 fordert 1e-6; Ketten mit exp10 erreichen 1,6e-6 (Fehlerfortpflanzung). Test prüft linear/log10 mit 1e-6, exp10-Ketten mit 2e-6 – Entscheidung des Nutzers.
- T-01 (U-PIP-05 nach Architektur geprüft), T-08 (monotone Kante weich), T-09 (Proxy im Cache): zur Einarbeitung.
- Parallele Kacheln (Ebene 2) mit dem JobScheduler in M6; SIMD für Verzerrung/Skalierung/Rauschminderung/Retusche mit der Leistungsmessung in M9.

### M3 – Ergebnis

- `autoneg::steps` (Architektur 5, 9.5, 9.6): `multigrade.hpp` (GradeData, SplitGrade, PaperCurve, MultigradeModel mit 12 Stufen nach L-05), `pointwise_steps.hpp` (BwMix, FilmBase, Density, DensityRange, Exposure, WhiteBalance, Gradation, ColorGrade, Contrast, ToneCurve, Saturation), `other_steps.hpp` (FilmMode, Orientation, Rotation, Crop, FlatFieldCache/FlatField, Retouch, ShadowsHighlights, Denoise, Sharpen), `step_ids.hpp` (Kennungen, Ränge), `registry.hpp` (`registerStandardSteps`). 20 Schritte, alle Version 1 (Referenzliste `tests/unit/steps/step_ids.txt`).
- `pipeline`: `StepDescriptor::alwaysActive`, `RegionStep::halo(p, scale, image)`, `WarpBuilder::canvas()`. `image`: Punktoperation `Saturate`.
- `localTone` (Lichter/Tiefen): Guided Filter im log2-Raum (Halo 0,6 % statt 3,6 %). `inpaint` (Retusche): Heilen mit Helligkeitsausgleich über einen Ring. Beides in Referenz und CpuBackend.
- Testhilfen: `autoneg_test_synthetic` (`synthetic.hpp`: künstliche Farb-/S/W-Negative und Dias mit Filmrand, Perforation, Halter, Staub, Lichtleck, Drehung und Sollwerten; `color_metrics.hpp`: Rec. 2020 → Lab, CIEDE2000). Hilfe `autoneg_test_steps` heißt jetzt `autoneg_test_fakesteps` (B-13).
- Tests: `tests/unit/steps` (U-STP-01…28), `tests/component/pipeline` (K-08, K-09, K-10, Label `component`, echtes CpuBackend).
- Sichtprüfung (D-14): `tests/tools/render_pfm` (C++, PFM durch Pipeline + CpuBackend, kein CTest) und `tools/visual_check/visual_check.py` mit `cases.json` (rawpy → PFM → Pipeline → PNG). Ergebnis an 6 echten Scans (2 Farbnegativ, 2 S/W, 2 Dia, je 12–15 MP in 0,8–1,7 s): Konvertierung aller Filmtypen plausibel, S/W neutral, Multigrade 0/2/5 mit stabilem Mittelton. Befunde für M4/M5 als K-M3-14/-15 eingetragen (Basis bei S/W hinter bwmix messen; Weißabgleich vor der Farbmatrix; robuste Perzentile).

Szenarien (grün): U-STP-01…28, K-08, K-09, K-10. Auslegung einzelner Erwartungen: T-10, T-11.
Nachweise (22.10.2026, Stand 3d3a55a): windows-clang Debug + Release, linux-clang, linux-gcc, linux-clang-asan, linux-clang-tsan je 103/103, keine Warnungen; clang-format sauber.

Gefundene und behobene Fehler: Halo bei Lichter/Tiefen (K-M3-05), Rand bei der Retusche auf Verläufen (K-M3-06), synthetisches S/W-Negativ mit Farbmaske (Generator), Namenskollision der Testziele (B-13).

Offen aus M3:
- Automatiken (Bildfeld, Basis, Dichtegrenzen, Auto-Tonwerte) → M5; U-STP-04/K-08 dann zusätzlich mit echten Automatiken (T-10).
- FlatFieldCache aus dem Repository laden → M6.
- SIMD für Retusche, Rauschminderung, Verzerrung → M9.

### M4 – Ergebnis

- `autoneg::adapter::libraw::LibRawDecoder` (Pool von LibRaw-Instanzen, Rec. 2020 linear, Weißabgleich der Aufnahme, Erkennung abgeschnittener Dateien, verständliche Fehler mit Abhilfe).
- `autoneg::adapter::oiio::OiioImageReader` (TIFF/PNG/JPEG, ICC-Profil über `profile()`) und `OiioImageWriter` (TIFF 8/16/32, PNG 8/16, JPEG, JPEG XL; ICC, EXIF; temporäre Datei + Umbenennen; `encode()` in den Speicher).
- `autoneg::adapter::lcms::LcmsColorEngine` / `LcmsTransform` (Profile Rec. 2020 linear, sRGB, Adobe RGB, ProPhoto, Grau 2,2; float, threadsicher, `lut3d`).
- Port-Ergänzungen K-M4-01/02; vcpkg-Features `raw;imageio;color` in den Presets, Overlay-Port OIIO (B-16).
- Tests: `tests/component/contracts` (K-14 gegen Fakes und echte Adapter), `tests/component/adapters` (K-01, K-03, K-04, K-05, K-07; K-02 über `k02_linearity.py` + `tests/tools/decode_raw`), eingecheckte Testdateien `tests/component/data` aus `tools/gen_testdata/gen_component_data.py`, Fakes `tests/mocks/fakes.hpp`, `testing::TempDir`.
- Nachweise (22.10.2026): windows-clang Debug + Release, linux-clang, linux-gcc, linux-clang-asan, linux-clang-tsan je 151/151. Unter TSan zwei gutartige Meldungen in Fremdcode unterdrückt (`tests/tsan.supp`, B-19).
- Gefundene und behobene Probleme: JPEG XL fehlte (B-16, Overlay-Port), statische JXL-Abhängigkeiten (B-16), TSan-Toolchain ohne `CMAKE_SYSTEM_PROCESSOR` (B-18), abgeschnittene RAW-Dateien wurden stillschweigend aufgefüllt (K-M4-06), Thread-Pool von OIIO (K-M4-11).
- Messwerte (Windows Debug): K-01 448 × ILCE-7RM4 + 1 × X-E5, Schachbrettenergie 0,9 % (< 3 %); K-02 99. Perzentil 0,04 % (< 1 %); K-05 alle verlustfreien Formate bitgleich, JPEG 1,38 Stufen; K-07 größtes dE00 0,003 (sRGB, Adobe RGB, ProPhoto, Monitor P3).

### M5 – Ergebnis

- `autoneg::analysis`: `FrameDetector` (`detect`, `detectAll`), `SkewEstimator`, `RegionMap`/`RegionClass`, `BaseMeter` (`measure`, `measureRect`), `BaseEstimator`, `AutoLevels`, `AutoNeutral`, `HistogramCalculator`; interne Ebenen-Hilfen `src/planes.hpp`.
- `autoneg::adapter::opencv::OpenCvVision` (Canny, Konturen, HoughLinesP, Morphologie; vcpkg-Feature `vision`, nur core/imgproc). Vertrag von `IVision` präzisiert (K-M5-03), `FakeVision` in `tests/mocks`.
- Generator: mehrere Bildfelder je Streifen (`NegativeSpec::frames`).
- Tests: `tests/unit/analysis` (U-ANA-01…12), K-14 für `IVision` (Fake und OpenCV), Werkzeug `tests/tools/analyze` (Bericht + Übersichtsbilder für K-11).
- Echte Scans (Stichprobe 31, Sichtprüfung): etwa 21 von 26 bewertbaren richtig; Schräglage durchweg plausibel (Konsens paralleler Kanten). Fehlerfälle und Bedarf an Annotationen: L-07.
- Nachweise (22.10.2026): windows-clang Debug + Release, linux-clang, linux-gcc, linux-clang-asan, linux-clang-tsan je 174/174 (GCC nach Behebung zweier Warnungen).
- Laufzeit: Unit-Tests im Debug-Bau sequenziell 57 s (Vorgabe < 1 min, knapp; Release 8,5 s). Größter Einzeltest U-PIP-13 (18 s).

Offen aus M5:
- K-11 (Abnahme an echten Scans) braucht Soll-Annotationen (L-06). Vorschlag: Annotationen als JSON je Scan (Bildfeld-Ecken, Basis-Rechteck), erstellt mit einem kleinen Python-Werkzeug; danach Kennzahlen automatisch.
- Erkennung verbessern für: dunkle Bildränder (Dia/Negativ unterbelichtet), dünne Farbnegative, schwarze Masken (Fuji-RAF), leere Scans ablehnen.

### M6 – Ergebnis

- `autoneg::adapter::json`: `AtomicFileWriter` (temporär, fsync/FlushFileBuffers, rename/ReplaceFileW, Ordner-Sync; Prüfpunkte für Tests), `SchemaMigrator`, `EditCodec` (Bearbeitungsliste ↔ JSON über `ports::StepCatalog`), `JsonSidecarStore` (Begleit- und Rollendateien, Ersatzablage, Zuordnung über Größe/Zeit/Prüfsumme, defekte Dateien, neueres Schema nur lesend, Sperrdatei, Umbenennen), `JsonConfigStore` (Einstellungen ohne Standardwerte, Vorlagen je Art).
- `autoneg::adapter::xxhash::XxHasher` (XXH3-128, 8-MB-Blöcke). `autoneg::adapter::tbb::TbbTaskExecutor` (drei Arenen mit Priorität, Threadzahl zur Laufzeit).
- `autoneg::application`: Befehle (`SetEntry`, `RemoveEntry`, `ToggleEntry`, `Paste` mit `PasteMode`, `ApplyPreset`, `SetRollDefaults`, `SetAutomaticEntries`), `EditClipboard`, `CommandBus` mit `UndoStack`/`UndoGroup`, `Session`, `SyncController`, `PersistenceQueue`, `MemoryBudget`, `JobScheduler`/`JobHandle`/`ThreadConfig`, `RenderService` (+ `IRenderer`, `PipelineRenderer`), `AnalysisService`, `ExportService` (Dateinamen, Export-Job), `stepCatalog(registry)`, Platzhalter `NoInferenceRuntime`, `NoFilmProfiles`.
- Ports: `StepCatalog`, `lock`/`unlock`, `relink`, `ErrorCode::Conflict`; `Roll::extra`.
- Tests: `tests/unit/data` (U-DAT-01…15), `tests/unit/application` (U-APP-01…16 + 4 × `M6_`), K-14 für `ITaskExecutor` (Fake und oneTBB), Fakes `FakeTaskExecutor`.
- Gefundener und behobener Fehler (zuerst durch Test reproduziert): `TbbTaskExecutor` benachrichtigte nach dem Freigeben der Sperre; `shutdown()` konnte zurückkehren und das Objekt zerstören, bevor `notify_all()` lief (TSan, Vertragstest). Ebenso in `MemoryBudget::release` vorsorglich umgestellt. Weitere: Datei beim Umbenennen nach `.defekt` noch geöffnet (Windows), `extra` = `{}` statt leer.
- Nachweise (23.10.2026, Stand f4844c3): windows-clang Debug + Release, linux-clang, linux-gcc, linux-clang-asan, linux-clang-tsan je 216/216.
- Laufzeit Unit-Tests Debug 58 s (Vorgabe < 1 min, knapp), Release 9,4 s.

Offen aus M6:
- `FileThumbnailCache`, `ThumbnailService`, `RollService` (Ordner öffnen, Frames, Prüfsummen) mit der Oberfläche (M8); K-14 für die Repositories (IEditRepository, IRollRepository) folgt mit `RollService`.
- Unit-Laufzeit: U-PIP-13 (18 s) und die Analyse-Tests verkürzen, bevor neue Unit-Tests dazukommen.

### M7 – Ergebnis

- `autoneg::layout`: Seiten- und Filmformate (`PaperSize`, `FilmFormat::catalog()` mit 7 Formaten), `ContactSheetSpec`, `ContactSheetLayouter` (Streifen in Aufnahmereihenfolge, Filmrand, Heftrand mit Lochmarken, Kopfzeile, Seitenzähler, 1:1 mit Hinweis, mehrseitig), Elemente `ImageSlot`, `TextBox` (mit Ausrichtung), `PunchMark`.
- Port `IDocumentRenderer` (`RenderedPage`, `PrintSettings`), Adapter `QtDocumentRenderer` (QPdfWriter, ICC als Output Intent PDF/X-4, QPrinter mit Druckdialog im UI-Thread) und `QtGuiSession`.
- `ContactSheetService` (application): Layout, Rendern je Slot in Slotauflösung, einheitlich/wie bearbeitet, Filmrand durch erweiterten Zuschnitt, PDF- und Druck-Job.
- Qt 6.11.2 über vcpkg (Feature `gui`, D-16), Option `AUTONEG_WITH_GUI`; TSan-Preset ohne GUI.
- Tests: U-LAY-01…09, K-15 (pypdf: Seitengröße, Lage/Größe ±0,2 mm, ≥ 300 dpi, ICC, Text), `M7_*` für Dienst und Adapter.
- Gefundene Probleme: offscreen ohne Schriften unter Windows (B-22), Autotools für gperf in WSL (B-21).

### M8 – Ergebnis

- `autoneg::ui`: `MainWindow` (Filmstreifen, Arbeitsfläche, Werkzeuge, Bearbeitungsliste, Histogramm, Menüs, Kürzel, Drag & Drop, Bewertung und Filter, Vorlagen, Einstellungen), `ImageCanvas` (QRhiWidget, Textur-Kopie, Zoom Einpassen/100 %/200 %), Werkzeuge `CropRotateTool`, `RectPickerTool`, `RetouchTool`, Felder `ConversionPanel`, `GradationPanel`, `AdjustPanel` (`ParamSlider`), `EditListModel`, `FilmstripModel`/`FilmstripView`, `HistogramWidget`, Dialoge (Export, Kontaktabzug, Einfügen, Einstellungen), `QtSessionBridge`, `UiController`, `GuiApplication`, englische Oberfläche über `TableTranslator` (Tabelle, Prüfung `tools/check_translations.py`).
- application: `RollService` (Ordner öffnen, Prüfsummen, Begleitdateien, Umbenennungen), `ThumbnailService` (JPEG, Cache, Bündelung), `AnalysisService::measureBase` (Rechteck), `CommandBus::setRating`, `ExportSettings::longEdge/grayscale` (Pipeline verkleinert beim Export).
- adapter_json: `FileThumbnailCache` (LRU, 2 GB); Vorlagennamen mit Sonderzeichen und Umlauten (Fehler zuerst per Test `M8_PresetNamesWithSpecialCharacters` reproduziert, dann behoben).
- Programm `autoneg` mit Kompositionswurzel `apps/autoneg/composition.cpp` (auch von den E2E-Tests genutzt), Optionen `--config`/`--cache`, `qt.conf` im Entwicklungsbau (Windows).
- Tests: U-UI-01…05, K-14 für IEditRepository/IRollRepository/ICacheStore (Fakes und JSON-Adapter), E2E mit Qt Test (offscreen, künstliche Negative als TIFF), `M8_*` für Dienste.
- Probezug mit echten Scans (Windows, eigene Fenster): Rolle öffnet, Vorschau und Miniaturen erscheinen.
- Unit-Laufzeit Debug nacheinander 59,4 s (Vorgabe < 1 min, knapp; U-PIP-13 18,5 s, Bildgrößen vom Szenario vorgegeben).

Offen nach M8 (K-M8-11): Weißabgleich-Pipette, Kurven-Werkzeug (Tonwerte und Kurven), Basis übernehmen/sperren (E-06/E-07), Flat-Field-Kalibrierung (E-08), Messbereich anzeigen (E-04), einheitlicher Kontaktabzug in E2E (E-35), Drucken (E-37, braucht Drucker), schreibgeschützter Ordner (E-40), hohe Pixeldichte (E-47), Leistung (E-49, M9), Detailansicht mit ROI. Gleiche Scans mit identischem Inhalt teilen sich die FrameId.

### M9 – Ergebnis

- Gemeinsame Kompositionswurzel `apps/shared` (`autoneg::app::Composition`, ohne Qt) für GUI, Kommandozeile und Tests; Benutzerverzeichnisse nach Architektur 8.
- `autoneg-cli`: `info`, `detect`, `export` (Optionen wie im Exportdialog, `--preset`), `contact-sheet` (PDF, nur mit Qt); UTF-8-Manifest unter Windows.
- `SpdLogger` (adapter_spdlog) mit eigener rotierender Senke (Unicode-Pfade unter Windows); Protokoll `autoneg.log` im Cache-Verzeichnis.
- Leistung (D-17): `IComputeBackend::colorTransform` (Farbumrechnung datenparallel, bitgleich), LibRaw mit OpenMP (Feature `raw-parallel`, nicht unter TSan), Freigabe der Quellen nach jedem Exportbild.
- Behoben (je zuerst per Test reproduziert): Ersetzen unter Windows bei kurz geöffneter Zieldatei (B-29); Lecks der Qt-Instanz in Tests (B-30); Datenrennen in Little CMS beim gleichzeitigen Anlegen von Transformationen (B-35, Sperre im Adapter).
- Sanitizer: Unterdrückungen nur für Fremdcode – TSan `std::ctype<char>::narrow` (B-32), LSan `libomp`/Qt-Schriftcache im Worker (`tests/lsan.supp`, B-34). K-16-Treiber begrenzt offene Jobs, Watchdog zählt nur Fortschritt (B-37).
- Nachweise (23.10.2026): windows-clang Debug + Release, linux-clang, linux-gcc, linux-clang-asan je 307/307; linux-clang-tsan 263/263 (ohne GUI). K-16 über 600 s unter TSan bestanden (627 s, 74 253 Befehle, 24 789 Miniaturen, keine Meldung).
- Tests: K-17 (CLI = Anwendung, Pixel bitgleich), K-16 (Stress, Watchdog, Konsistenz), K-20 (Protokoll, Rotation, Umlaute), `M9_*` (Backend, Datenhaltung, CLI-Aufruffehler).

Leistungsmessung (K-18/E-49, `tests/tools/bench`, Release, Entwicklerrechner mit 32 Hardware-Threads – nicht der Referenzrechner mit 8 Kernen):

| Messung | Ergebnis | Ziel |
|---|---|---|
| Vorschau nach Regler, 95. Perzentil (61 MP / 100 MP) | 9,3 / 9,2 ms | ≤ 100 ms |
| Bild öffnen bis Vorschau (61-MP-RAW / 100-MP-TIFF) | 0,86 / 1,03 s | ≤ 3 s |
| Export volle Auflösung 100 MP (TIFF 16 bit) | 9,9 s | ≤ 10 s |
| Export 61-MP-RAW inkl. Dekodieren | 7,3 s | – |
| Skalierung 1 → 8 Threads | 2,5 × | ≥ 5 (offen) |
| Miniaturen 36 Scans | 8,9 s | ≤ 15 s |
| Kontaktabzug 36 Felder | 29,5 s | ≤ 30 s (knapp) |
| Stapelexport 36 Bilder JPEG | 308 s | – |
| Spitzenspeicher | 5,3 GB | ≤ 6 GB |

Offen nach M9: Skalierung (serielles TIFF-Schreiben, Gleitkommapfad von Little CMS), Stapelexport rechnet Bilder nacheinander, Werte auf dem Referenzrechner prüfen; Lücken aus K-M8-11; K-11 (Annotationen).

### Leistung nach M9 – Ergebnis

Auftrag des Nutzers (23.10.2026): Stapelexport und Kontaktabzug parallel, Leistung deutlich verbessern (auch über SIMD), GPU erst später.

- Stapelexport und Kontaktabzug rechnen mehrere Bilder/Felder gleichzeitig (`JobScheduler::parallelFor`, `MemoryBudget`, `IRenderer::info`); Budget standardmäßig 40 % des Arbeitsspeichers (K-M10-01, -02, -04).
- Farbumrechnung für Matrix-Kurven-Profile in geschlossener Form mit Highway statt Little CMS, beim Anlegen gegen Little CMS geprüft (D-18).
- `IComputeBackend::quantize`: F32 → U8/U16 parallel mit SIMD; der Schreiber übernimmt Ganzzahlen ohne Umwandlung (K-M10-03).
- Miniaturen halten das Speicherbudget ein (B-38, K-M10-05).
- Tests: `M10_*` (Export, Kontaktabzug, Miniaturen, `parallelFor`, Budget, Matrix-Kurven- und Quantisierungs-Kernel gegen die Referenz auf jeder SIMD-Stufe, Schreiber, Little CMS); E-30 mit 36 Bildern (T-18).
- Nachweise (23.10.2026): windows-clang Debug 322/322; Linux siehe unten.

Leistungsmessung (Release, Entwicklerrechner 32 Hardware-Threads, 32 GB; Budget 12,8 GB):

| Messung | nach M9 | jetzt | Ziel |
|---|---|---|---|
| Export 61-MP-RAW inkl. Dekodieren | 7,3 s | 3,5 s | – |
| Export 1 Bild, Quelle dekodiert | 4,8 s | 0,98 s | – |
| Export 1 Bild, 1 Thread | 15,3 s | 1,5 s | – |
| Export 100 MP (TIFF 16 bit) | 9,9 s | 2,2 s | ≤ 10 s |
| Stapelexport 36 Bilder (JPEG) | 308 s | 43 s | – |
| Kontaktabzug 36 Felder | 29,5 s | 5,3 s | ≤ 30 s |
| Miniaturen 36 Scans | 8,9 s | 5,3 s | ≤ 15 s |
| Vorschau P95 (61 / 100 MP) | 9,3 / 9,2 ms | 10,4 / 11,8 ms | ≤ 100 ms |
| Spitzenspeicher des Prozesses | 5,3 GB (seriell) | 9,5 GB (parallel, im Budget) | Budget |

Skalierung 1 → 8 Threads beim Einzelexport jetzt 1,5× – der Rechenanteil ist so klein geworden, dass das RAW-Dekodieren und das Schreiben überwiegen; im Stapel überlappen sie über mehrere Bilder. Offen: RAW-Dekodierung (2,5 s je 61-MP-Bild), Farbumrechnung und Quantisierung direkt in den Kacheln (weniger Speicher je Bild), Messung auf dem Referenzrechner.

### Auslieferung Windows und Handbuch

- Installer: CMake-Ziel `installer` im Release (`cmake --build --preset windows-release --target installer`): `cmake --install` nach `build/Release_Win/autoneg/stage`, Inno Setup nach `build/Release_Win/installer/AutoNeg-<Version>-Setup-x64.exe`; unter Linux CPack STGZ `build/Release_Linux/installer/AutoNeg-<Version>-Linux.sh` (K-M10-18). Inno Setup: `winget install JRSoftware.InnoSetup`.
- Installationsregeln: `cmake/AutoNegInstall.cmake` (Windows und Linux).
- Geprüft (23.10.2026): stille Installation für den eigenen Benutzer, `autoneg-cli` export und contact-sheet ohne Entwicklungsumgebung im PATH, Start der Oberfläche mit Rolle, stille Deinstallation ohne Rückstände.
- Handbuch: `docs/handbuch/handbuch.tex` (K-M10-07); setzen mit `pdflatex handbuch.tex` (zweimal). Abschnitt „Einschränkungen“ nennt die Bedienelemente ohne Funktion (Weißabgleich-Pipette, Messbereich anzeigen, Auto-Tonwerte).

### Import, Filmtyp und Ansichten (25.10.2026)

- Neue Rollen starten ohne Filmtyp und zeigen die Scans unverändert; Import-Bildschirm mit Pflichtwahl des Filmtyps, Übersicht und Bildansicht mit Umschalter am linken Rand, Bedienelemente nach Filmtyp (K-M10-08).
- Miniaturen in festen Zellen eingepasst (B-41).
- Kommandozeile `--film color|bw|slide`.
- Tests: `M10_ImportScreenThenViewsAndFilmTypes`, `M10_ImportCancelClosesRoll`, `M10_ThumbnailFitsIntoCell`, Erkennung ohne Filmtyp; E2E über den Import-Bildschirm (T-19).
- Beobachtung: Die Bildfelderkennung findet bei 12 von 13 echten Scans aus `Testing/Data/102MSDCF-2` kein Bildfeld; ohne Basis wird ein Farbnegativ fast vollständig cyan. Behoben am 30.10.2026 (K-M10-10): 36/36 erkannt, automatische Tonwertgrenzen je Kanal, Zuschnitt 1 % innen. Prüfwerkzeug `tests/tools/analyze` (Übersichtsbilder) und `autoneg-cli detect/export`.

### Ordnerstruktur vereinfacht (26.10.2026, Wunsch des Nutzers)

- Quellcode flach: Jedes Modul ist ein Ordner mit seinen Headern, Quelldateien und einer `CMakeLists.txt`, ohne `include/autoneg/...` und `src/` darunter (`src/model/roll.hpp`, `src/adapters/json/json_codec.cpp`). Gleiches gilt für `apps/` und die Testhilfen (`tests/mocks`, `tests/support`, `tests/reference`).
- Includes relativ zu `src/`, `apps/` bzw. `tests/`: `#include "model/roll.hpp"`, `"adapters/json/json_codec.hpp"`, `"shared/composition.hpp"`, `"mocks/ports.hpp"`. Die Architekturprüfung ordnet Header über diese Ordner zu (`includeRoots` in `tools/architecture_rules.json`, je Modul auch mehrere).
- Build-Ordner (seit 05.11.2026, K-M10-18): `build/<Bau>/autoneg` (ganzer CMake-Bau, Programm oben) und im Release `build/<Bau>/installer`; `<Bau>` = `Debug_Win`, `Release_Win`, `Debug_Linux`, `Release_Linux`. Presets `windows-debug`, `windows-release`, `linux-debug`, `linux-release` mit Ninja (eine Konfiguration je Ordner). Die Prüfbauten `linux-gcc`, `linux-asan`, `linux-tsan` liegen außerhalb von `build/` unter `~/autoneg-checks/<preset>` in WSL.

### Erkennung, Leuchttisch und Bewertung (30.10.2026)

- Erkennung an echten Scans 36/36 (K-M10-10), automatische Tonwertgrenzen je Kanal, Negativ ohne Basis bleibt der Scan (K-M10-11).
- Oberfläche (K-M10-12): Leuchttisch/Entwickeln als Reiter am linken Rand, Export und Kontaktabzug rechts im Leuchttisch, Bildauswahl beim Import, Sterne und Verwerfen am Filmstreifen, Einstellungen mit einem Klick auf Auswahl/alle, Beschnittwarnung entfernt.
- Tests: `M10_ImportWithoutDeselectedScans`, `M10_LightTableTabsRatingApplyAllAndExport`, `M10_NegativeWithoutBaseStaysScan`, `M10_ResultAfterShutdownIsDropped` (B-42), `M10_StarsAndExcludedScansRoundTrip`, `M10_ExcludedScansAreSkipped`.

### Teil-Automatiken, Rückgängig je Ansicht, Bearbeitungsoptionen (05.11.2026)

- K-M10-13: Auto-Bildfeld/-Basis/Tonwerte einzeln, Autokonvertierung, Filmvorgaben für Tonwerte, Rückgängig je Bild bzw. Leuchttisch, Bearbeitungsoptionen kopieren/übernehmen (Automatiken neu berechnet), Messbereich anzeigen, Reiter Zuschnitt und Retusche. B-43 (Miniatur-Cache).
- Tests: `M10_UndoScopesFrameAndLightTable`, `M10_EachAutomaticWritesOnlyItsPart`; E-25 angepasst (T-23).
- Offen: `K_01_ProbeAllOwnScans` erwartet ≥ 400 RAW-Dateien in `Testing/Data`, dort liegen derzeit 387 (Testdaten geändert).

### Konvertieren, Erkennungshinweise, Fenster (05.11.2026)

- K-M10-14: Schritt autoneg.convert, Schalter mit Zustand (hellblau), Format-/Lagehinweis und Qualitätsbewertung der Bildfelderkennung, Fenster einzeln und automatisch anordnen, Erkennung mit Stapel-Priorität und Quellfreigabe.
- Tests: `M10_DetectionQualityAndHint`, `M10_NegativeWithoutConvertStaysScan`; Anpassungen T-24.

### Aufräumen und Reflexion (05.11.2026)

- K-M10-18: `autoneg-cli` entfernt (Komposition jetzt `apps/autoneg/composition.*`, Lasttest K-16 in `tests/component/stress`), Build-Struktur `build/<Bau>/autoneg` + `installer`, Installer als CMake-Ziel, entfernt: `build_installer.ps1`, `tools/visual_check`, `tests/tools/render_pfm`, `prototypes/oe01-benchmark`.
- K-M10-17 (Basis je Kanal/Farbton, Vorschau nach Zuschnitt), K-M10-19 (Pipette, Modus der Autokonvertierung, Messbereich, Grenzen beim Laden).
- Tests neu: T-26, T-28. Windows Debug: 343/343. Linux Debug, Release, GCC, ASan: je 343/343, TSan (ohne GUI) 289/289. Installer Windows und Linux gebaut; die Linux-Oberfläche wurde nicht von Hand bedient.
- Planung: Lastenheft 0.6, Architektur 0.4 und Handbuch als `.tex` aktualisiert (nicht gesetzt, kein LaTeX installiert).
- Reflexion: `../Planning/reflexion_autoneg.tex` (Fehler, Schwächen, Testbewertung, Verbesserungsliste zum Ankreuzen).

### Verbesserungsliste umgesetzt (06.11.2026)

- Entscheidungen des Nutzers zu allen 21 Punkten der Reflexion: K-M10-20, K-M10-21, D-19 (Qt/LibRaw unter Linux dynamisch, Triplet `x64-linux-lgpl`), D-20 (Bewertung der Erkennung → 1.1), T-29.
- Leistung (61 MP, typische Bearbeitung): Pipeline-Export 20,4 → 6,6 s, Export mit Dekodierung 21,2 → 9,1 s, Vorschau p95 499 → 208 ms (Ziel 100 ms weiter verfehlt).
- Linux Release mit neuem Triplet: 305/305 (ohne GUI) + 48/48 E2E offscreen, Installer `.sh` installiert und startet.

### Bedienung, Film-Farbprofil, OpenCV, Retusche (06.11.2026)

- K-M10-22: Import ändert ohne Zutun nichts mehr; Zoom 2–800 % (Strg+Rad/Plus/Minus, Regler und Prozentfeld unten), Ziehen mit wählbarer Taste, Reiterkreuze, Fortschrittsbreite, „Schatten“.
- D-22: Film-Farbprofil („Unbearbeitet“, „Neutral“, eigene, dauerhaft) statt Farbausgleich je Kanal; Regler mit Zahl am Ende von „Licht und Farbe“ (RGB/CMY), Gamma je Kanal in `autoneg.densityrange`.
- D-21: OpenCV im `CpuBackend` (GaussianBlur, warpAffine, resize AREA, bilateralFilter, Non-Local Means „Stark“); Lichter/Schatten bleibt eigen. Messwerkzeug `tests/tools/cvcompare`. Neue Regel in `CLAUDE.md`: Standardfunktionen vor Eigenbau, keine versteckte Automatik.
- K-M10-23: Staubretusche mit Formen (Kreis, Pinsel, Radierer, Liste mit Name/Haken), Fehlersuche Black-/Top-Hat + `cv::inpaint` (16 Bit, B-47).
- D-23: Farbgenauigkeit des Bildschirms als LF-UI-11 für Version 1.1.
- Klarstellung: „Neutral“ (Standard) gleicht wieder automatisch je Kanal aus, „Unbearbeitet“ ohne (LF-KON-06 erfüllt).
- K-M10-25: Drehen führt Zuschnitt/Retusche mit (Fehler), Hochkant-Vorschau, Zoom ab Einpassen, sofortiges Zoomen/Verschieben (skaliertes letztes Bild, Rechnen nach 150 ms Ruhe), Verschieben rechts, volle Auflösung vorladen (Detail 6 s → ~0,1 s).
- K-M10-24: Sitzungsprotokoll im Debug-Bau (`<Zwischenspeicher>/logs`, eine Datei je Sitzung, nie gelöscht; Aufträge, Befehle, Rendern, Speichern, Bedienung mit Zeit und Thread). **Bei Fehlersuche zuerst das neueste Sitzungsprotokoll lesen** (Windows: `%LOCALAPPDATA%\AutoNeg\logs`, Linux: `~/.cache/autoneg/logs`).
- Tests: T-30, T-31. Windows Debug 375/375 (inkl. visual). Linux noch nicht gebaut (nur auf Ansage des Nutzers).

### Neuer Rechner, Windows-Release mit Installer (10.12.2026)

- Ablage jetzt `C:\Development\Analog Scan\AnalogScan` (Repository), Testbilder `C:\Development\Analog Scan\TestImages` (148 ARW in `100MSDCF`…`103MSDCF`, dazu `Hasselblad Test Raw` mit 3FR/HEIC), Planung in `planning/` im Repository. Neu: `CLAUDE.md` (Regeln), `BUILDING.md` + `tools/setup/install_tools_*` (Werkzeuge), `planning/abweichungen_planung.txt` (neu angelegt, alte Liste nicht vorhanden).
- Umgebung: VS 2022 Build Tools 17.14.45 (MSVC 14.44.35207), LLVM 23.1.3 unter `%USERPROFILE%\Tools\LLVM` (ohne Admin), Ninja (winget), CMake 4.4.2, Python 3.13 (Miniforge), Inno Setup 6, vcpkg `C:\vcpkg` auf Baseline-Commit `664933b8`.
- Behoben bzw. umgangen: B-49 (Leerzeichen im Pfad → `-DVCPKG_INSTALLED_DIR=C:/vcpkg/installed-autoneg`), B-50 (libjxl, Overlay-Port `cmake/ports/libjxl`).
- Ergebnis `windows-release`: Build ohne Fehler; Tests 373 bestanden, 2 übersprungen (`K_01_DecodeAllOwnScansOnRequest` nur auf Anforderung, `E2E.M10_DebugSessionLog` nur im Debug-Bau), **2 fehlgeschlagen wegen Testdaten**: `K_01_ProbeAllOwnScans` (148 statt ≥ 300 RAW-Dateien), `K_01_FullDecodePerCamera` (`Fuji RAW/MSCF0358.RAF` fehlt). Installer `build/Release_Win/installer/AutoNeg-1.0.0-Setup-x64.exe` (18 MB) erzeugt, nicht installiert/erprobt.

### S/W ohne Farbstich, Graustufen, Original-Fenster, Auto-Basis-Bereiche (10.12.2026)

- **Fehler S/W-Farbstich behoben** (LF-KON-03, K-M3-14): Basis und Tonwertgrenzen wurden je Kanal auf dem farbigen Scan gemessen, die Pipeline mischt aber vor der Basiskorrektur zu Grau → Division färbte wieder ein. Jetzt misst `AnalysisService` (Automatik und `measureBase`) bei S/W auf dem mit den `bwmix`-Gewichten gemischten Bild (`grayMixed`). Farbnegativ unverändert (Test `M11_ColorKeepsPerChannelCorrection`).
- Neuer Schritt `autoneg.grayscale` (Rang 210, nach Schärfen, nur S/W, wirkt nur konvertiert); Häkchen „Ergebnis in Graustufen“ unter „Konvertieren“ (auch bei Autokonvertierung sichtbar); Konvertieren/Autokonvertierung setzen es automatisch. Schrittliste 21 → 22 (`step_ids.txt`).
- Fenster „Original“ (`ui/original_view.*`) rechts neben dem Filmstreifen: Scan nur mit Lage, über den Miniaturdienst (512 px, Plattencache).
- Auto-Basis: `findBaseZone` (Streifen zwischen Bildkante und Perforation bzw. Steg zum Nachbarbild), `BaseMeter::measureZone`, Pixelmaske `BaseMask` (verwendet/verworfen) für alle Messungen. Wahl unter Auto-Basis → „Optionen …“ (Einstellungen `baseArea`, `baseAreaExplain`); Rückfall anderer Bereich → ganzer Filmrand → Schätzung, mit Hinweisen. Anzeige „Messbereich anzeigen“: Rechteck + grüne/rote Pixel + abschaltbare Erklärung. Filmbasis-Eintrag hat jetzt `source` = perforation/betweenFrames/rebate/estimate.
- Echte Scans (`autoneg_analyze`, erweitert um beide Bereiche und Kontrollbilder): Perforationsstreifen passt zur Messung im ganzen Rand, verwirft deutlich weniger Pixel. Steg-Fehler gefunden und behoben: angeschnittene Nachbarbilder stehen im Klassenbild als Filmrand → Streifen endet jetzt dort, wo ein Kanal deutlich dichter wird; überlappende Bilder (kein Steg, MAT05202) → Plausibilitätsprüfung gegen den Perforationsstreifen (±15 % je Kanal), sonst Rückfall mit Hinweis.
- Nebenbei gefunden und behoben (nötig für die Pixelanzeige): Bei Vierteldrehung/Spiegeln lagen gezogenes Messrechteck und angezeigter Messbereich falsch (Analyse im ungedrehten Scan, Fläche in der Lage). `orientRect`/`unorientRect`/`orientImage` in `ui/canvas_tools`.
- Bekannt, nicht behoben: Bildfelderkennung bei einigen Scans falsch (MAT05198 Unterkante; MAT05097/MAT05140 sind Positive, Feld halbiert) – dann misst jede Basis-Variante falsch. Messbereich der Automatik in entzerrten, Pixelmaske in Quellkoordinaten (bei Schräglage leicht versetzt).

## Entscheidungen

| Nr | Datum | Entscheidung |
|---|---|---|
| D-01 | 19.10.2026 | C++23 statt C++20; kein `std::flat_map` |
| D-02 | 19.10.2026 | Nur clang (Windows clang-cl, Linux clang); GCC als zusätzlicher Build; Linux-Kompatibilität ist Hauptanforderung |
| D-03 | 19.10.2026 | GPU/Vulkan erst in 1.1; in 1.0 nur Backend-Abstraktion, Tests mit Attrappen-Backend |
| D-04 | 19.10.2026 | KI-Inferenz in 1.0 nur Schnittstelle (bestätigt) |
| D-05 | 19.10.2026 | Quellcode im Repository `AnalogScan/` |
| D-06 | 19.10.2026 | Python-Testwerkzeuge immer zulässig |
| D-07/D-10 | 19.10.2026 | Fujifilm-RAW vorhanden (X-E5), TIFF folgt ggf. |
| D-08 | 19.10.2026 | Keine CI; Prüfungen lokal (Build + CTest, Linux in WSL) |
| D-09 | 19.10.2026 | Keine Lizenz-/Copyright-Kopfzeile |
| D-11 | 19.10.2026 | Neues Modul `autoneg_base` (Error, Expected, Vektortypen) |
| D-12 | 19.10.2026 | Neuer Adapter `autoneg_adapter_tbb` mit Port `ITaskExecutor` |
| A-01…A-07 | 19.10.2026 | Architekturanpassungen genehmigt (Wertetypen nach image, TBB hinter Port, eigener JsonValue, Basismodul, steps→ports, ports→layout, Ergänzung fehlender Typen) |

| D-13 | 22.10.2026 | OE-01 entschieden: Google Highway + oneTBB |
| D-14 | 22.10.2026 | Sichtprüfung echter Scans bis M4 über Python `rawpy` (`tools/visual_check`) |
| T-07 | 22.10.2026 | Toleranz 2e-6 für Punktprogramme mit exp10 |
| L-05 | 22.10.2026 | Multigrade-Kennwerte aus Ilford MULTIGRADE IV RC DeLuxe |
| A-09…A-12 | 19.10.2026 | genehmigt: ui → Kernmodule, Adapterregeln (TBB in adapter_tbb und backend_cpu, OS-Header nur in Adaptern), Drittbibliotheken unter Windows mit vcpkg-Standard-Toolchain, statische Module |
| K-M1-01…14 | 19.10.2026 | Abweichungen von den Klassendiagrammen in M1 (Details in `abweichungen_planung.txt`, Abschnitt G) |
| D-15 | 23.10.2026 | Weiterarbeit bis M9 ohne Meilenstein-OK; eigene Entscheidungen als ENTWICKLER |
| D-16 | 23.10.2026 | Qt 6.11.2 (vcpkg, reduzierte Features), Option `AUTONEG_WITH_GUI`, TSan ohne GUI (ENTWICKLER) |
| D-17 | 23.10.2026 | Farbumrechnung datenparallel im Backend, LibRaw mit OpenMP (ENTWICKLER) |
| D-18 | 23.10.2026 | Matrix-Kurven-Farbumrechnung in geschlossener Form mit SIMD (ENTWICKLER) |
| D-19 | 06.11.2026 | Qt und LibRaw unter Linux dynamisch (Triplet `x64-linux-lgpl`) |
| D-20 | 06.11.2026 | Bewertung der Bildfelderkennung nur im Debug-Bau, Anforderung für 1.1 |
| D-21 | 06.11.2026 | OpenCV-Standardfunktionen im CpuBackend, wo schneller; Rauschminderung wählbar |
| D-22 | 06.11.2026 | Film-Farbprofil statt automatischem Farbausgleich je Kanal |
| D-23 | 06.11.2026 | Farbgenauigkeit des Bildschirms (LF-UI-11) für Version 1.1 |

## Offene Fragen an den Nutzer

1. Annotationen (L-06) – spätestens für M5. Einordnung der Testordner siehe Tabelle (nach Sichtprüfung M3, bitte bestätigen).
2. Zustimmung zu K-M3-01…15, T-10, T-11.

## Plattformabhängiger Code (auf dem anderen System prüfen)

- `cmake/triplets/*` und `tests/CMakeLists.txt` (taskset): nur Linux/TSan. `x64-linux-lgpl` (D-19): Qt und LibRaw als `.so`; `cmake/AutoNegInstall.cmake` legt unter Linux alles nach `lib/autoneg` (RPATH `$ORIGIN`), `bin/autoneg` ist ein Verweis.
- `tests/e2e/visual_test.cpp`: braucht einen Bildschirm (Linux: `DISPLAY`/`WAYLAND_DISPLAY`, sonst übersprungen).
- `src/backends/cpu/cpu_backend.cpp` (D-21): OpenCV wählt seine SIMD-Pfade je Rechner und hat einen eigenen Threadpool (Windows/Linux verschieden); Ergebnisse je Rechner threadunabhängig gleich (CpuBackendOpenCv-Tests), zwischen Rechnern nur innerhalb der Toleranzen. Unter Linux noch nicht geprüft.
- `src/backends/cpu/kernels_hwy.cpp`: Highway-Zielauswahl zur Laufzeit; auf beiden Systemen AVX2 + EMU128 getestet (Rechner ohne AVX-512).
- `src/pipeline/source_provider.cpp`: std::shared_future / Threads (U-PIP-16 auf beiden Systemen grün).

- `cmake/AutoNegWarnings.cmake`: getrennte Warnungs-Zweige für clang-cl und clang/GCC – nach jeder Änderung beide Systeme bauen (beide am 19.10.2026 grün).
- `cmake/AutoNegTest.cmake`: gtest wird unter Windows als DLL, unter Linux statisch gelinkt; unterschiedliches Verhalten siehe B-07.
- `src/image/storage.hpp`: `AlignedAllocator` nutzt `operator new(size, align_val_t)` – auf beiden Systemen getestet (U-IMG-03).
- `src/base/hash.cpp`: plattformunabhängige Prüfsumme (feste Bytereihenfolge); Referenzwert im Test auf beiden Systemen gleich.
- `src/adapters/libraw/libraw_decoder.cpp`: Windows öffnet mit `wstring` (Umlaute im Pfad, z. B. „Marius Götz“), Linux mit UTF-8.
- `src/adapters/oiio/oiio_image_io.cpp`: Umbenennen über vorhandene Datei (`std::filesystem::rename`) – Windows ersetzt per MoveFileEx, Linux per rename(2); Contract-Test K-14 auf beiden Systemen.
- `tests/component/adapters/oiio_test.cpp`: `std::system` mit unterschiedlicher Quotierung (cmd.exe vs. sh).
- `tests/component/adapters/libraw_test.cpp`: `_dupenv_s` unter Windows statt `getenv`.
- `src/adapters/json/atomic_file_writer.cpp`: Windows CreateFileW/FlushFileBuffers/ReplaceFileW bzw. MoveFileExW, Linux open/fsync/rename/fsync(Ordner) – auf beiden Systemen geprüft (U-DAT-06).
- `src/adapters/json/json_sidecar_store.cpp`: Prozesskennung, Rechnername, Lebenszeichen (OpenProcess/WaitForSingleObject bzw. kill(pid, 0)); Änderungszeit über `clock_cast` (U-DAT-13, U-DAT-10).
- `src/adapters/tbb/tbb_task_executor.cpp`: Arena-Prioritäten und global_control; Verhalten unter TSan geprüft.
- `tools/visual_check/visual_check.py`: ruft das Linux-Programm aus Windows über `wsl` auf (WSL-Pfade); unter Linux direkt mit dem Programmpfad.
- `src/model/roll.hpp`: `Frame::path`/`Roll::folder` sind `std::filesystem::path` – Pfadtrennzeichen und Kodierung (Umlaute, z. B. „Marius Götz“) ab M4/M6 auf beiden Systemen prüfen.
- `src/adapters/qtprint/qt_document_renderer.cpp`: `QtGuiSession` setzt nur unter Linux ohne Anzeige `QT_QPA_PLATFORM=offscreen`; Pfade über `fromStdU16String` (B-22).
- `tests/component/adapters/qtprint_test.cpp`, `tests/unit/ui/ui_test.cpp`, `tests/e2e/e2e_test.cpp`: Umgebungsvariablen über `_putenv_s`/`setenv`; Qt-Plugins unter Windows über `QT_PLUGIN_PATH` (Qt als DLL), unter Linux statisch eingebunden (`qt_import_plugins`).
- `apps/autoneg/CMakeLists.txt`: `qt.conf` nur bei Qt als DLL (Windows); `WIN32_EXECUTABLE`.
- `src/ui/gui_application.cpp`: Benutzerverzeichnisse über `QStandardPaths` (%APPDATA% bzw. ~/.config).
- `src/adapters/json/json_config_store.cpp`: Vorlagennamen als UTF-8-Pfad (`u8path`), Windows-unzulässige Zeichen kodiert.
- `src/application/roll_service.cpp`: Änderungszeit über `clock_cast`, Dateiendungen ohne Beachtung der Groß-/Kleinschreibung.
- `apps/shared/composition.cpp`: Benutzerverzeichnisse über `%APPDATA%`/`%LOCALAPPDATA%` (UTF-16, `_wdupenv_s`) bzw. `XDG_*`/`HOME`.
- `apps/shared/utf8.manifest`: nur Windows (Codepage UTF-8 für argv); unter Linux sind Argumente ohnehin UTF-8.
- `src/adapters/spdlog/spd_logger.cpp`: Datei über `std::ofstream(std::filesystem::path)`; Zeilenende CR LF unter Windows.
- `src/adapters/json/atomic_file_writer.cpp`: Wiederholversuch nur unter Windows (B-29).
- `tests/tools/bench/bench.cpp`: Spitzenspeicher über `GetProcessMemoryInfo` bzw. `getrusage`.
- `vcpkg.json` Feature `raw-parallel`: OpenMP-Laufzeit vcomp (Windows) bzw. libgomp/libomp (Linux).
- `src/adapters/tbb/system_memory.cpp`: Arbeitsspeicher über `GlobalMemoryStatusEx` bzw. `sysconf(_SC_PHYS_PAGES)` (Standard-Speicherbudget).
- `tests/tools/bench/bench.cpp`: aktueller Speicher über `WorkingSetSize` bzw. `/proc/self/statm`.
- `cmake/AutoNegInstall.cmake`, `installer/windows/*`: nur Windows (Linux-Pakete folgen).
