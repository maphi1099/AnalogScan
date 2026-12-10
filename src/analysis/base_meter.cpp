#include "analysis/base_meter.hpp"

#include "planes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace autoneg::analysis {

namespace {

/// Anzeige der Messpunkte: verwendet oder als Ausreißer verworfen (LF-BAS-03).
BaseMask maskOf(const image::ImageSpec& s, const std::vector<std::size_t>& pixels, const std::vector<char>& keep)
{
    BaseMask mask;
    mask.width = s.width;
    mask.height = s.height;
    mask.labels.assign(static_cast<std::size_t>(s.width) * static_cast<std::size_t>(s.height), BaseMask::None);
    for (std::size_t k = 0; k < pixels.size(); ++k) {
        mask.labels[pixels[k]] = keep[k] != 0 ? BaseMask::Used : BaseMask::Rejected;
    }
    return mask;
}

/// Robuster Mittelwert: Ausreißer schrittweise verwerfen (höchstens 4 Durchgänge, bis sich
/// nichts mehr ändert). Ein Punkt fällt weg, wenn einer der Kanäle oder einer der Farbtöne R/G
/// und B/G mehr als 3 σ (MAD) vom Median der verbliebenen Punkte abweicht. So fallen auch
/// Fehlfarben gleicher Helligkeit (Lichtleck, Schleier) heraus. Ergebnis: Median je Kanal.
base::Expected<BaseMeasurement> robustBase(const image::ImageBuffer& img,
                                           const std::vector<std::size_t>& pixels, BaseMethod method)
{
    if (pixels.size() < 20) {
        return base::makeError(base::ErrorCode::NotFound, "Zu wenige Messpunkte im Filmrand");
    }
    const auto v = img.host();
    const auto ch = static_cast<std::size_t>(img.spec().channels);
    const auto value = [&](std::size_t i, std::size_t c) { return v[i * ch + (ch == 1 ? 0 : c)]; };
    // je Punkt fünf Merkmale: R, G, B, R/G, B/G
    constexpr std::size_t features = 5;
    std::vector<std::array<float, features>> f(pixels.size());
    for (std::size_t k = 0; k < pixels.size(); ++k) {
        const float r = value(pixels[k], 0);
        const float g = value(pixels[k], 1);
        const float b = value(pixels[k], 2);
        const float gs = std::max(g, 1e-6F);
        f[k] = {r, g, b, r / gs, b / gs};
    }
    std::vector<char> keep(pixels.size(), 1);
    std::array<detail::Robust, features> stat{};
    for (int pass = 0; pass < 4; ++pass) {
        for (std::size_t c = 0; c < features; ++c) {
            std::vector<float> col;
            col.reserve(pixels.size());
            for (std::size_t k = 0; k < pixels.size(); ++k) {
                if (keep[k] != 0) {
                    col.push_back(f[k][c]);
                }
            }
            stat[c] = detail::robust(std::move(col));
        }
        bool changed = false;
        for (std::size_t k = 0; k < pixels.size(); ++k) {
            bool in = true;
            for (std::size_t c = 0; c < features && in; ++c) {
                const double limit = 3.0 * std::max(stat[c].mad, 1e-4 * std::abs(stat[c].median) + 1e-7);
                in = std::abs(f[k][c] - stat[c].median) <= limit;
            }
            if (in != (keep[k] != 0)) {
                keep[k] = in ? 1 : 0;
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
    }
    std::array<std::vector<float>, 3> kept;
    for (std::size_t k = 0; k < pixels.size(); ++k) {
        if (keep[k] != 0) {
            for (std::size_t c = 0; c < 3; ++c) {
                kept[c].push_back(f[k][c]);
            }
        }
    }
    if (kept[0].size() < 20) {
        return base::makeError(base::ErrorCode::NotFound, "Filmrand zu stark gestört");
    }
    BaseMeasurement m;
    m.samples = static_cast<int>(kept[0].size());
    m.rejected = 1.0 - static_cast<double>(kept[0].size()) / static_cast<double>(pixels.size());
    m.method = method;
    const detail::Robust rr = detail::robust(kept[0]);
    const detail::Robust rg = detail::robust(kept[1]);
    const detail::Robust rb = detail::robust(kept[2]);
    m.transmission = {rr.median, rg.median, rb.median};
    m.spread = {rr.mad, rg.mad, rb.mad};
    m.mask = maskOf(img.spec(), pixels, keep);
    return m;
}

/// Pixel des Quellbilds in der Klasse Rebate mit Abstand zur Klassengrenze, die zusätzlich inZone
/// erfüllen (Punkt im entzerrten Klassenbild, Pixel).
std::vector<std::size_t> interiorRebate(const image::ImageBuffer& img, const RegionMap& m,
                                        const std::function<bool(base::Point2)>& inZone)
{
    const auto& s = img.spec();
    // Abstand zur Klassengrenze im Klassenbild (Unschärfe der Kanten, Antialiasing)
    constexpr int margin = 2;
    const double sx = static_cast<double>(m.width()) / s.width;
    const double sy = static_cast<double>(m.height()) / s.height;
    std::vector<std::size_t> pixels;
    for (int y = 0; y < s.height; ++y) {
        for (int x = 0; x < s.width; ++x) {
            const model::NormPoint p{(x + 0.5) / s.width, (y + 0.5) / s.height};
            if (m.classOf(p) != RegionClass::Rebate || !inZone(m.toDeskewed(p))) {
                continue;
            }
            bool interior = true;
            for (const auto& [dx, dy] :
                 {std::pair{margin, 0}, std::pair{-margin, 0}, std::pair{0, margin}, std::pair{0, -margin}}) {
                const model::NormPoint q{p.x + dx / (sx * s.width), p.y + dy / (sy * s.height)};
                interior = interior && m.classOf(q) == RegionClass::Rebate;
            }
            if (interior) {
                pixels.push_back(static_cast<std::size_t>(y) * static_cast<std::size_t>(s.width) +
                                 static_cast<std::size_t>(x));
            }
        }
    }
    return pixels;
}

/// Wert am Anteil q (0…1) der sortierten Werte; leer: 0.
int quantile(std::vector<int> v, double q)
{
    if (v.empty()) {
        return 0;
    }
    std::ranges::sort(v);
    const auto i = static_cast<std::size_t>(std::clamp(q, 0.0, 1.0) * static_cast<double>(v.size() - 1));
    return v[i];
}

/// Eine Seite des Bildfelds: je Zeile bzw. Spalte, wo der Filmrand außen beginnt und endet
/// (Abstand zur Kante in Pixeln des Klassenbilds) und ob danach ein Nachbarbild folgt.
struct Side
{
    bool horizontalEdge = true; ///< oben/unten (Linien sind Spalten) oder links/rechts (Zeilen)
    int edge = 0;               ///< erste Pixelreihe außerhalb des Bildfelds
    int dir = 1;                ///< nach außen: +1 oder −1
    int a0 = 0;                 ///< Linien a0 … a1−1 entlang der Kante
    int a1 = 0;
    std::vector<int> start; ///< erstes Filmrand-Pixel ab der Kante
    std::vector<int> end;   ///< erstes Pixel danach, das kein Filmrand ist
    int imageEnds = 0;      ///< Linien, an deren Ende ein Bildfeld beginnt

    [[nodiscard]] double variability() const
    {
        std::vector<int> run(start.size());
        for (std::size_t i = 0; i < start.size(); ++i) {
            run[i] = end[i] - start[i];
        }
        const int p50 = quantile(run, 0.5);
        return static_cast<double>(quantile(run, 0.9) - quantile(run, 0.1)) / std::max(p50, 1);
    }
    [[nodiscard]] double imageShare() const
    {
        return start.empty() ? 0.0 : static_cast<double>(imageEnds) / static_cast<double>(start.size());
    }
    /// Streifen ohne Störungen: innerhalb aller Linien (fast) durchgehend Filmrand.
    [[nodiscard]] std::optional<std::pair<int, int>> band() const
    {
        constexpr int margin = 1;
        const int from = quantile(start, 0.9) + margin;
        const int to = quantile(end, 0.1) - margin;
        if (to - from < 3) {
            return std::nullopt;
        }
        return std::pair{from, to};
    }
};

/// Wo der Streifen dichter wird (Fehler 10.12.2026): Mittelwert je Kanal des Analysebilds je
/// Abstand k ∈ [from, to) von der Kante, über die Linien, an denen k im Filmrand liegt. Der
/// unbelichtete Film ist gleichmäßig; ein belichtetes Nachbarbild, das im Klassenbild als
/// Filmrand steht, ist im Mittel deutlich dichter, beim Farbnegativ oft nur in einem Kanal
/// (z. B. Himmel: fast nur Blau). Ergebnis: erstes k, ab dem zwei Abstände in Folge in einem
/// Kanal unter 80 % des Bezugs liegen (hellster Wert nahe der Bildkante); sonst to.
int brightUntil(const Side& s, const RegionMap& m, const image::ImageBuffer& img, int from, int to)
{
    const auto& spec = img.spec();
    const auto v = img.host();
    const auto ch = static_cast<std::size_t>(spec.channels);
    if (v.empty() || to - from < 2) {
        return to;
    }
    const std::size_t channels = std::min<std::size_t>(ch, 3);
    const auto sample = [&](int a, int k, std::size_t c) {
        const double cx = s.horizontalEdge ? a + 0.5 : s.edge + s.dir * k + 0.5;
        const double cy = s.horizontalEdge ? s.edge + s.dir * k + 0.5 : a + 0.5;
        const model::NormPoint p = m.toSource({cx, cy});
        const int x = std::clamp(static_cast<int>(p.x * spec.width), 0, spec.width - 1);
        const int y = std::clamp(static_cast<int>(p.y * spec.height), 0, spec.height - 1);
        return static_cast<double>(
            v[(static_cast<std::size_t>(y) * static_cast<std::size_t>(spec.width) + static_cast<std::size_t>(x)) * ch +
              c]);
    };
    std::vector<std::array<double, 3>> profile;
    for (int k = from; k < to; ++k) {
        std::array<double, 3> sum{};
        int n = 0;
        for (std::size_t i = 0; i < s.start.size(); ++i) {
            if (k >= s.start[i] && k < s.end[i]) {
                for (std::size_t c = 0; c < channels; ++c) {
                    sum[c] += sample(s.a0 + static_cast<int>(i), k, c);
                }
                ++n;
            }
        }
        for (double& x : sum) {
            x = n > 0 ? x / n : 0.0;
        }
        profile.push_back(sum);
    }
    // Bezug: unbelichteter Film ist die hellste Stelle zwischen Bild und Nachbarbild. Höchster
    // Wert der ersten sechs Abstände je Kanal: der Übergang an der Bildkante ist noch dunkler,
    // ein schmaler Steg (echte Scans: gut 10 Pixel) schon nach wenigen Pixeln zu Ende.
    // Gesucht wird erst hinter der hellsten Stelle (dem Übergang an der Kante ausweichen).
    std::array<double, 3> ref{};
    std::size_t brightest = 0;
    double best = -1.0;
    const std::size_t head = std::min<std::size_t>(6, profile.size());
    for (std::size_t k = 0; k < head; ++k) {
        double sum = 0.0;
        for (std::size_t c = 0; c < channels; ++c) {
            ref[c] = std::max(ref[c], profile[k][c]);
            sum += profile[k][c];
        }
        if (sum > best) {
            best = sum;
            brightest = k;
        }
    }
    const auto denser = [&](std::size_t k) {
        for (std::size_t c = 0; c < channels; ++c) {
            if (profile[k][c] < 0.8 * ref[c]) {
                return true;
            }
        }
        return false;
    };
    for (std::size_t k = brightest; k + 1 < profile.size(); ++k) {
        if (denser(k) && denser(k + 1)) {
            return from + static_cast<int>(k);
        }
    }
    return to;
}

Side scanSide(const RegionMap& m, bool horizontalEdge, int edge, int dir, int a0, int a1, int maxSkip, int maxRun)
{
    Side s{horizontalEdge, edge, dir, a0, a1, {}, {}, 0};
    const auto cls = [&](int a, int k) {
        return horizontalEdge ? m.at(a, edge + dir * k) : m.at(edge + dir * k, a);
    };
    for (int a = a0; a < a1; ++a) {
        // Übergang Bildfeld → Filmrand überspringen (Kante liegt subpixelgenau dazwischen)
        int d = 0;
        while (d < maxSkip && cls(a, d) != RegionClass::Rebate) {
            ++d;
        }
        if (d >= maxSkip) {
            s.start.push_back(0);
            s.end.push_back(0);
            continue;
        }
        int e = d;
        while (e - d < maxRun && cls(a, e) == RegionClass::Rebate) {
            ++e;
        }
        if (cls(a, e) == RegionClass::Image) {
            ++s.imageEnds;
        }
        s.start.push_back(d);
        s.end.push_back(e);
    }
    return s;
}

} // namespace

std::optional<model::NormRect> findBaseZone(const RegionMap& m, const model::NormRect& frame, BaseArea area,
                                            const image::ImageBuffer* img)
{
    if (m.empty() || frame.w <= 0.0 || frame.h <= 0.0 || area == BaseArea::Rebate) {
        return std::nullopt;
    }
    const double w = m.width();
    const double h = m.height();
    const int fx0 = static_cast<int>(std::floor(frame.x * w));
    const int fx1 = static_cast<int>(std::ceil((frame.x + frame.w) * w));
    const int fy0 = static_cast<int>(std::floor(frame.y * h));
    const int fy1 = static_cast<int>(std::ceil((frame.y + frame.h) * h));
    const int fw = fx1 - fx0;
    const int fh = fy1 - fy0;
    if (fw < 10 || fh < 10) {
        return std::nullopt;
    }
    const int maxSkip = std::max(3, static_cast<int>(0.03 * std::min(fw, fh)));
    const int maxRun = std::max(4, std::min(fw, fh) / 2);
    // mittlere 80 % jeder Kante: die Ecken grenzen an Perforation bzw. Steg der anderen Seite
    const int xa0 = fx0 + fw / 10;
    const int xa1 = fx1 - fw / 10;
    const int ya0 = fy0 + fh / 10;
    const int ya1 = fy1 - fh / 10;
    const std::array<Side, 4> sides{scanSide(m, true, fy0 - 1, -1, xa0, xa1, maxSkip, maxRun),  // oben
                                    scanSide(m, true, fy1, +1, xa0, xa1, maxSkip, maxRun),      // unten
                                    scanSide(m, false, fx0 - 1, -1, ya0, ya1, maxSkip, maxRun), // links
                                    scanSide(m, false, fx1, +1, ya0, ya1, maxSkip, maxRun)};    // rechts
    // Welches Seitenpaar trägt die Perforation (bzw. die Filmkante)?
    const double varH = (sides[0].variability() + sides[1].variability()) / 2.0;
    const double varV = (sides[2].variability() + sides[3].variability()) / 2.0;
    bool perforationTopBottom = fw >= fh; // Kleinbild quer: Perforation oben und unten
    if (std::max(varH, varV) > 0.35) {
        perforationTopBottom = varH >= varV;
    } else {
        const double imgH = (sides[0].imageShare() + sides[1].imageShare()) / 2.0;
        const double imgV = (sides[2].imageShare() + sides[3].imageShare()) / 2.0;
        if (std::abs(imgH - imgV) > 0.1) {
            perforationTopBottom = imgH < imgV;
        }
    }
    const bool wantTopBottom = (area == BaseArea::Perforation) == perforationTopBottom;
    std::optional<model::NormRect> best;
    double bestArea = 0.0;
    for (std::size_t i = wantTopBottom ? 0U : 2U; i < (wantTopBottom ? 2U : 4U); ++i) {
        const Side& s = sides[i];
        auto b = s.band();
        if (b && img != nullptr) {
            // nicht in ein belichtetes Nachbarbild hinein (1 Pixel Abstand)
            b->second = std::min(b->second, brightUntil(s, m, *img, b->first, b->second) - 1);
            if (b->second - b->first < 3) {
                b.reset();
            }
        }
        if (!b) {
            continue;
        }
        // Lage des Streifens im Klassenbild
        const int p0 = s.edge + s.dir * b->first;
        const int p1 = s.edge + s.dir * b->second;
        const double lo = std::min(p0, p1) + (s.dir < 0 ? 1 : 0);
        const double hi = std::max(p0, p1) + (s.dir < 0 ? 1 : 0);
        const model::NormRect r = s.horizontalEdge ? model::NormRect{s.a0 / w, lo / h, (s.a1 - s.a0) / w, (hi - lo) / h}
                                                   : model::NormRect{lo / w, s.a0 / h, (hi - lo) / w, (s.a1 - s.a0) / h};
        const double size = (hi - lo) * (s.a1 - s.a0);
        if (size > bestArea) {
            bestArea = size;
            best = r;
        }
    }
    return best;
}

base::Expected<BaseMeasurement> BaseMeter::measure(const image::ImageBuffer& img, const RegionMap& m) const
{
    if (img.empty() || img.host().empty() || m.empty()) {
        return base::makeError(base::ErrorCode::InvalidArgument, "Basismessung ohne Bild oder Bereiche");
    }
    auto r = robustBase(img, interiorRebate(img, m, [](base::Point2) { return true; }), BaseMethod::Rebate);
    if (r && !m.rebate().empty()) {
        r->area = m.rebate().front();
    }
    return r;
}

base::Expected<BaseMeasurement> BaseMeter::measureZone(const image::ImageBuffer& img, const RegionMap& m,
                                                       const model::NormRect& zone) const
{
    if (img.empty() || img.host().empty() || m.empty()) {
        return base::makeError(base::ErrorCode::InvalidArgument, "Basismessung ohne Bild oder Bereiche");
    }
    const double x0 = zone.x * m.width();
    const double x1 = (zone.x + zone.w) * m.width();
    const double y0 = zone.y * m.height();
    const double y1 = (zone.y + zone.h) * m.height();
    auto r = robustBase(img, interiorRebate(img, m, [&](base::Point2 q) {
                            return q.x >= x0 && q.x < x1 && q.y >= y0 && q.y < y1;
                        }),
                        BaseMethod::Rebate);
    if (r) {
        r->area = zone;
    }
    return r;
}

base::Expected<BaseMeasurement> BaseMeter::measureRect(const image::ImageBuffer& img,
                                                       const model::NormRect& r) const
{
    if (img.empty() || img.host().empty()) {
        return base::makeError(base::ErrorCode::InvalidArgument, "Basismessung ohne Bild");
    }
    const auto& s = img.spec();
    const int x0 = std::clamp(static_cast<int>(std::floor(r.x * s.width)), 0, s.width);
    const int x1 = std::clamp(static_cast<int>(std::ceil((r.x + r.w) * s.width)), 0, s.width);
    const int y0 = std::clamp(static_cast<int>(std::floor(r.y * s.height)), 0, s.height);
    const int y1 = std::clamp(static_cast<int>(std::ceil((r.y + r.h) * s.height)), 0, s.height);
    // Perforationslöcher und Leuchtfläche ausschließen: Pixel ab 75 % des Lichtpegels (hellste
    // Stellen des ganzen Scans), wie bei der Bildfelderkennung
    const auto v = img.host();
    const auto ch = static_cast<std::size_t>(s.channels);
    const auto lumAt = [&](std::size_t i) {
        return ch == 1 ? v[i] : 0.2627F * v[i * ch] + 0.6780F * v[i * ch + 1] + 0.0593F * v[i * ch + 2];
    };
    std::vector<float> all;
    all.reserve(static_cast<std::size_t>(s.width) * static_cast<std::size_t>(s.height) / 16 + 1);
    for (std::size_t i = 0; i < static_cast<std::size_t>(s.width) * static_cast<std::size_t>(s.height);
         i += 16) {
        all.push_back(lumAt(i));
    }
    const double light = all.empty() ? 1.0 : detail::percentile(all, 0.998);
    std::vector<std::size_t> pixels;
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const std::size_t i =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(s.width) + static_cast<std::size_t>(x);
            if (lumAt(i) < 0.75 * light) {
                pixels.push_back(i);
            }
        }
    }
    auto m = robustBase(img, pixels, BaseMethod::Manual);
    if (m) {
        m->area = r;
    }
    return m;
}

BaseMeasurement BaseEstimator::estimate(const image::ImageBuffer& img) const
{
    BaseMeasurement m;
    m.method = BaseMethod::Statistical;
    std::array<double, 3> t{};
    std::array<double, 3> spread{};
    for (int c = 0; c < 3; ++c) {
        const detail::Plane blocks = detail::blockMean(detail::channel(img, c), 8);
        t[static_cast<std::size_t>(c)] = detail::percentile(blocks.v, 0.995);
        // Streuung der hellsten 2 % als Maß der Unsicherheit
        const double p98 = detail::percentile(blocks.v, 0.98);
        spread[static_cast<std::size_t>(c)] = t[static_cast<std::size_t>(c)] - p98;
        m.samples = static_cast<int>(blocks.v.size());
    }
    m.transmission = {t[0], t[1], t[2]};
    m.spread = {spread[0], spread[1], spread[2]};
    return m;
}

} // namespace autoneg::analysis
