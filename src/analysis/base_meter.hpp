#pragma once

#include "analysis/region_map.hpp"
#include "base/error.hpp"
#include "base/geometry.hpp"
#include "image/image_buffer.hpp"
#include "model/values.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace autoneg::analysis {

/// Herkunft eines Basiswerts (LF-BAS-01, -04, -05).
enum class BaseMethod
{
    Rebate,     ///< automatisch im Filmrand gemessen
    Manual,     ///< Messrechteck bzw. Pipette
    Roll,       ///< aus einem anderen Bild der Rolle
    Preset,     ///< gespeicherter, benannter Basiswert
    Statistical ///< aus dem Bildinhalt geschätzt
};

/// Bereich, in dem die Auto-Basis misst (LF-BAS-01, Wahl des Anwenders, Nutzerwunsch 10.12.2026).
enum class BaseArea
{
    Perforation,   ///< Filmrand zwischen Perforation (bzw. Filmkante) und Bildfeld
    BetweenFrames, ///< Steg zwischen zwei Bildfeldern
    Rebate         ///< ganzer Filmrand (Rückfall)
};

/// Pixel einer Basismessung für die Anzeige (LF-BAS-03): je Pixel des Messbilds (Quellkoordinaten,
/// zeilenweise) None, Used oder Rejected.
struct BaseMask
{
    enum : std::uint8_t
    {
        None = 0,    ///< nicht im Messbereich bzw. Perforation, Bild, Leuchtfläche
        Used = 1,    ///< geht in die Basis ein
        Rejected = 2 ///< im Messbereich, aber als Ausreißer verworfen (Staub, Beschriftung, Lichtleck)
    };
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> labels;

    [[nodiscard]] bool empty() const noexcept { return labels.empty(); }
};

/// Gemessene Filmbasis (Architektur 9.7).
struct BaseMeasurement
{
    base::Vec3 transmission; ///< Transmission je Kanal (linear, Quellwerte)
    base::Vec3 spread;       ///< robuste Streuung je Kanal (MAD × 1,4826)
    int samples = 0;
    double rejected = 0.0; ///< Anteil der als Ausreißer verworfenen Messpunkte (0–1)
    BaseMethod method = BaseMethod::Rebate;
    /// Messbereich als Rechteck (normiert; bei Automatik im entzerrten Scan wie
    /// FrameDetection::frame); leer, wenn es keinen gibt.
    model::NormRect area{0, 0, 0, 0};
    BaseMask mask; ///< welche Pixel gemessen bzw. verworfen wurden (Anzeige)
};

/// Messstreifen der Auto-Basis neben dem Bildfeld (LF-BAS-01), im entzerrten Scan normiert.
///
/// Von jeder Bildfeldkante aus wird je Zeile bzw. Spalte gezählt, wie weit nach außen Filmrand
/// liegt. Die Seiten mit Perforation erkennt man an stark schwankenden Längen (Loch oder Steg
/// zwischen den Löchern); ohne Perforation (Rollfilm) gelten die Seiten als Filmrand, an denen
/// seltener ein Nachbarbild beginnt. Der Streifen reicht von der Bildkante bis vor die
/// Perforation bzw. bis vor das Nachbarbild, über die mittleren 80 % der Kante. Von den beiden
/// passenden Seiten gilt die mit der größeren Fläche. Kein Ergebnis, wenn der Streifen schmaler
/// als 3 Pixel ist.
/// Mit img (Analysebild, Quellkoordinaten) endet der Streifen zusätzlich dort, wo es quer zum
/// Streifen deutlich dunkler wird: ein am Scanrand angeschnittenes Nachbarbild gilt im
/// Klassenbild als Filmrand, ist aber belichtet.
[[nodiscard]] std::optional<model::NormRect> findBaseZone(const RegionMap& m, const model::NormRect& frame,
                                                          BaseArea area, const image::ImageBuffer* img = nullptr);

/// Basismessung im unbelichteten Filmrand (LF-BAS-01, -02, -04).
///
/// Robust gegen Randbeschriftung, DX-Code, Perforation, Staub und Lichtlecks: Perforation
/// und Leuchtfläche gehören nicht zur Klasse Rebate; Pixel nahe einer Klassengrenze werden
/// verworfen; danach Ausreißer über Median und MAD der Luminanz (3 σ), Ergebnis der Median
/// je Kanal.
class BaseMeter
{
public:
    [[nodiscard]] base::Expected<BaseMeasurement> measure(const image::ImageBuffer& img,
                                                          const RegionMap& m) const;
    /// Wie measure, aber nur im Streifen zone (entzerrt normiert, siehe findBaseZone).
    [[nodiscard]] base::Expected<BaseMeasurement> measureZone(const image::ImageBuffer& img, const RegionMap& m,
                                                              const model::NormRect& zone) const;
    /// Robuster Mittelwert im Rechteck (normiert auf das Quellbild), Methode Manual.
    [[nodiscard]] base::Expected<BaseMeasurement> measureRect(const image::ImageBuffer& img,
                                                              const model::NormRect& r) const;
};

/// Statistische Basisschätzung ohne Filmrand (LF-BAS-05 c): die am wenigsten dichten Stellen
/// eines Negativs liegen nahe der Basis. Blockmittel 8 × 8, je Kanal das 99,5-%-Perzentil.
class BaseEstimator
{
public:
    [[nodiscard]] BaseMeasurement estimate(const image::ImageBuffer& img) const;
};

} // namespace autoneg::analysis
