// Unit-Tests der Analyse (Architektur 9.7): Bildfeld, Bereiche, Schräglage, Basis,
// Tonwertgrenzen, Neutralisierung, Histogramm. IVision ist durch FakeVision ersetzt,
// Testbilder sind synthetisch (tests/support/synthetic.hpp).

#include "analysis/base_meter.hpp"
#include "analysis/frame_detector.hpp"
#include "analysis/planes.hpp"
#include "analysis/tone.hpp"
#include "mocks/fake_vision.hpp"
#include "support/color_metrics.hpp"
#include "support/synthetic.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>

namespace autoneg::analysis {
namespace {

using model::FilmType;
namespace t = autoneg::testing;

/// Abweichung der vier Kanten in Pixeln.
double worstEdge(const model::NormRect& a, const model::NormRect& b, int w, int h)
{
    return std::max({std::abs(a.x - b.x) * w, std::abs(a.y - b.y) * h, std::abs(a.x + a.w - b.x - b.w) * w,
                     std::abs(a.y + a.h - b.y - b.h) * h});
}

t::NegativeSpec spec(FilmType film = FilmType::ColorNegative)
{
    t::NegativeSpec s;
    s.width = 600;
    s.height = 400;
    s.film = film;
    return s;
}

/// Konvertierung wie autoneg.filmbase + autoneg.density + autoneg.densityrange (Negativ, R = 2).
image::ImageBuffer convert(const image::ImageBuffer& scan, const base::Vec3& base, const DensityRange& r)
{
    const auto& s = scan.spec();
    const double b[3] = {base.x, base.y, base.z};
    const double lo[3] = {r.dMin.x, r.dMin.y, r.dMin.z};
    const double hi[3] = {r.dMax.x, r.dMax.y, r.dMax.z};
    return t::imageFrom(s.width, s.height, 3, [&](int x, int y, int c) {
        const auto k = static_cast<std::size_t>(c);
        const double v = scan.host()[(static_cast<std::size_t>(y) * static_cast<std::size_t>(s.width) +
                                      static_cast<std::size_t>(x)) *
                                         3 +
                                     k];
        const double d = -std::log10(std::max(v / b[k], 1e-9));
        const double n = (d - lo[k]) / std::max(hi[k] - lo[k], 1e-4);
        return static_cast<float>((std::pow(10.0, 2.0 * (n - 1.0)) - 0.01) / 0.99);
    });
}

image::ImageBuffer densityOf(const image::ImageBuffer& scan, const base::Vec3& base)
{
    const auto& s = scan.spec();
    const double b[3] = {base.x, base.y, base.z};
    return t::imageFrom(s.width, s.height, 3, [&](int x, int y, int c) {
        const auto k = static_cast<std::size_t>(c);
        const double v = scan.host()[(static_cast<std::size_t>(y) * static_cast<std::size_t>(s.width) +
                                      static_cast<std::size_t>(x)) *
                                         3 +
                                     k];
        return static_cast<float>(-std::log10(std::max(v / b[k], 1e-9)));
    });
}

class Analysis : public ::testing::Test
{
protected:
    mocks::FakeVision vision;
    FrameDetector detector{vision};
    SkewEstimator skew{vision};
};

// LF-GEO-01
TEST_F(Analysis, U_ANA_01_FrameOnSyntheticNegative)
{
    for (const FilmType f : {FilmType::ColorNegative, FilmType::BwNegative, FilmType::Slide}) {
        SCOPED_TRACE(static_cast<int>(f));
        const auto s = spec(f);
        const t::SyntheticScan scan = t::makeNegative(s);
        const auto d = detector.detect(scan.scan, f);
        ASSERT_TRUE(d.has_value()) << d.error().message;
        EXPECT_LE(worstEdge(d->frame, scan.truth.frame, s.width, s.height), 1.0)
            << d->frame.x << " " << d->frame.y << " " << d->frame.w << " " << d->frame.h;
        EXPECT_NEAR(d->angleDeg, 0.0, 0.1);
        EXPECT_GT(d->confidence, 0.5);
    }
}

// K-M10-14 (Wunsch des Nutzers): Bewertung der Erkennung mit Gründen; ein Lage-Hinweis, der
// nicht passt, wird genannt und mindert die Bewertung
TEST_F(Analysis, M10_DetectionQualityAndHint)
{
    const auto s = spec(FilmType::ColorNegative);
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto plain = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(plain.has_value()) << plain.error().message;
    EXPECT_GT(plain->quality, 0.0);
    EXPECT_LE(plain->quality, 1.0);
    analysis::FrameHint portrait;
    portrait.orientation = analysis::FrameHint::Orientation::Portrait;
    const auto hinted = detector.detect(scan.scan, FilmType::ColorNegative, portrait);
    ASSERT_TRUE(hinted.has_value());
    EXPECT_LT(hinted->quality, plain->quality);
    EXPECT_TRUE(std::ranges::any_of(
        hinted->notes, [](const std::string& n) { return n.find("Lage") != std::string::npos; }));
    // Bildfeld bleibt: ein Hinweis ist keine Vorgabe
    EXPECT_LE(worstEdge(hinted->frame, scan.truth.frame, s.width, s.height), 1.0);
}

// LF-GEO-05
TEST_F(Analysis, U_ANA_02_RegionClassification)
{
    const auto s = spec();
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    const RegionMap& m = d->regions;
    EXPECT_EQ(m.classOf({0.5, 0.015}), RegionClass::Holder);    // Halter oben (4 % Höhe)
    EXPECT_EQ(m.classOf({0.5, 0.08}), RegionClass::Background); // Leuchtfläche zwischen Halter und Film
    EXPECT_EQ(m.classOf({0.05, 0.16}), RegionClass::Rebate);    // Filmrand oben, kein Loch
    EXPECT_EQ(m.classOf({0.5, 0.5}), RegionClass::Image);
    EXPECT_EQ(m.classOf({0.02, 0.5}), RegionClass::Rebate);  // Steg links neben dem Bildfeld
    EXPECT_EQ(m.classOf({0.5, 0.985}), RegionClass::Holder); // Halter unten
    ASSERT_FALSE(m.rebate().empty());
    const model::NormRect& top = m.rebate().front();
    EXPECT_NEAR(top.y, scan.truth.rebateTop.y, 1.5 / s.height);
    EXPECT_NEAR(top.y + top.h, scan.truth.rebateTop.y + scan.truth.rebateTop.h, 1.5 / s.height);
}

// Fehler aus der Reflexion (Bilder 5, 6): ein aus Perforation/Format geschätztes Bildfeld
// enthielt am Rand einen Streifen Filmrand. Unbelichtete Randzeilen/-spalten werden abgeschnitten,
// höchstens 4 % je Seite; Bildinhalt bleibt.
TEST(TrimRebateTest, M10_RebateStripeIsCut)
{
    detail::Plane t(200, 100, 0.7F); // Filmrand: Transmission der Basis
    for (int y = 10; y < 90; ++y) {
        for (int x = 20; x < 180; ++x) {
            t.at(x, y) = 0.05F + 0.3F * static_cast<float>((x + y) % 7) / 7.0F; // Bildinhalt
        }
    }
    t.at(18, 50) = 0.02F; // Staub im Filmrand: einzelne Pixel ändern nichts
    // geschätztes Bildfeld 3 px zu weit links und 2 px zu weit oben
    const detail::Box b = detail::trimRebate(t, {17.0, 8.0, 180.0, 90.0}, 0.6F, 0.04);
    EXPECT_DOUBLE_EQ(b.x0, 20.0);
    EXPECT_DOUBLE_EQ(b.y0, 10.0);
    EXPECT_DOUBLE_EQ(b.x1, 180.0); // passende Seiten bleiben
    EXPECT_DOUBLE_EQ(b.y1, 90.0);
    // höchstens 4 %: ein breiter heller Bereich wird nicht ganz weggeschnitten
    EXPECT_DOUBLE_EQ(detail::trimRebate(t, {0.0, 10.0, 180.0, 90.0}, 0.6F, 0.04).x0, 7.0);
    // Randzeile überwiegend Bildinhalt gilt als Bild
    for (int x = 17; x < 110; ++x) {
        t.at(x, 9) = 0.1F;
    }
    EXPECT_DOUBLE_EQ(detail::trimRebate(t, {20.0, 9.0, 180.0, 90.0}, 0.6F, 0.04).y0, 9.0);
}

// LF-GEO-03
TEST_F(Analysis, U_ANA_03_SkewWithinTenthDegree)
{
    for (const double angle : {-5.0, -1.2, 0.0, 3.7, 5.0}) {
        SCOPED_TRACE(angle);
        auto s = spec();
        s.angleDeg = angle;
        const t::SyntheticScan scan = t::makeNegative(s);
        if (angle == 3.7) { // SkewEstimator direkt (sonst über detect, das ihn aufruft)
            const auto est = skew.estimate(scan.scan);
            ASSERT_TRUE(est.has_value()) << est.error().message;
            EXPECT_NEAR(*est, -angle, 0.1);
        }
        const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
        ASSERT_TRUE(d.has_value()) << d.error().message;
        EXPECT_NEAR(d->angleDeg, -angle, 0.1); // Korrekturwinkel
        EXPECT_LE(worstEdge(d->frame, scan.truth.frame, s.width, s.height), 2.0);
    }
}

// K-M10-16 (Wunsch des Nutzers): schief liegender Film bis zur eingestellten Grenze (Standard
// 10°); jenseits der Grenze wird der Winkel nicht gesucht
TEST_F(Analysis, M10_SkewUpToConfiguredLimit)
{
    auto s = spec();
    s.angleDeg = 7.0;
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    EXPECT_NEAR(d->angleDeg, -7.0, 0.15);
    EXPECT_LE(worstEdge(d->frame, scan.truth.frame, s.width, s.height), 2.0);
    const auto limited = skew.estimate(scan.scan, 5.0);
    EXPECT_FALSE(limited.has_value() && std::abs(*limited + 7.0) < 0.5);
}

// K-M10-16: Film ohne Perforation (Rollfilm, Planfilm) – Erkennung nur über Belichtung und
// Kanten, auch schräg und mit Formathinweis
TEST_F(Analysis, M10_FrameWithoutPerforation)
{
    for (const double angle : {0.0, 4.0}) {
        SCOPED_TRACE(angle);
        auto s = spec();
        s.perforation = false;
        s.angleDeg = angle;
        const t::SyntheticScan scan = t::makeNegative(s);
        const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
        ASSERT_TRUE(d.has_value()) << d.error().message;
        EXPECT_NEAR(d->angleDeg, -angle, 0.15);
        EXPECT_LE(worstEdge(d->frame, scan.truth.frame, s.width, s.height), 2.0);
        // Hinweis 6×6: weicht stark ab (Bild 2:1) – Hinweis bleibt Hinweis, Bewertung nennt es
        analysis::FrameHint square;
        square.aspect = 1.0;
        const auto h = detector.detect(scan.scan, FilmType::ColorNegative, square);
        ASSERT_TRUE(h.has_value());
        EXPECT_FALSE(h->notes.empty());
    }
}

// LF-GEO-05
TEST_F(Analysis, U_ANA_04_NoFrameRecognizable)
{
    const image::ImageBuffer gray = t::imageFrom(400, 300, 3, [](int, int, int) { return 0.5F; });
    std::mt19937 rng(4);
    const image::ImageBuffer noise = t::imageFrom(
        400, 300, 3, [&](int, int, int) { return static_cast<float>(rng() % 10000) / 10000.0F; });
    for (const auto* img : {&gray, &noise}) {
        const auto d = detector.detect(*img, FilmType::ColorNegative);
        ASSERT_FALSE(d.has_value());
        EXPECT_EQ(d.error().code, base::ErrorCode::NotFound);
        EXPECT_FALSE(d.error().message.empty());
    }
}

// LF-GEO-06
TEST_F(Analysis, U_ANA_05_ThreeFramesInStrip)
{
    auto s = spec();
    s.frames = 3;
    s.frame = {0.04, 0.2, 0.28, 0.6};
    s.frameGap = 0.03;
    const t::SyntheticScan scan = t::makeNegative(s);
    ASSERT_EQ(scan.truth.frames.size(), 3U);
    const auto all = detector.detectAll(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(all.has_value()) << all.error().message;
    ASSERT_EQ(all->size(), 3U);
    for (std::size_t i = 0; i < 3; ++i) {
        EXPECT_LE(worstEdge((*all)[i].frame, scan.truth.frames[i], s.width, s.height), 1.0) << "Feld " << i;
    }
}

double worstChannel(const base::Vec3& a, const base::Vec3& b)
{
    return std::max({std::abs(a.x - b.x) / b.x, std::abs(a.y - b.y) / b.y, std::abs(a.z - b.z) / b.z});
}

// LF-BAS-01
TEST_F(Analysis, U_ANA_06_BaseFromRebate)
{
    for (const FilmType f : {FilmType::ColorNegative, FilmType::BwNegative}) {
        const auto s = spec(f);
        const t::SyntheticScan scan = t::makeNegative(s);
        const auto d = detector.detect(scan.scan, f);
        ASSERT_TRUE(d.has_value()) << d.error().message;
        const auto m = BaseMeter{}.measure(scan.scan, d->regions);
        ASSERT_TRUE(m.has_value()) << m.error().message;
        EXPECT_LE(worstChannel(m->transmission, scan.truth.base), 0.02);
        EXPECT_EQ(m->method, BaseMethod::Rebate);
        EXPECT_GT(m->samples, 1000);
    }
}

// LF-BAS-02
TEST_F(Analysis, U_ANA_07_BaseRobustAgainstDisturbances)
{
    auto s = spec();
    s.edgeText = true;
    s.dust = 60;
    s.lightLeak = true;
    s.perforation = true;
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    const auto m = BaseMeter{}.measure(scan.scan, d->regions);
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_LE(worstChannel(m->transmission, scan.truth.base), 0.02)
        << m->transmission.x << " " << m->transmission.y << " " << m->transmission.z;
}

/// Zahl der Pixel je Markierung der Anzeige (LF-BAS-03).
std::array<int, 3> maskCounts(const BaseMask& m)
{
    std::array<int, 3> n{};
    for (const std::uint8_t v : m.labels) {
        ++n[v];
    }
    return n;
}

// LF-BAS-01 (Wunsch 10.12.2026): Auto-Basis im Filmrand zwischen Perforation und Bildfeld. Der
// Streifen liegt zwischen Bildkante und Löchern, oben oder unten, und enthält kein Loch.
TEST_F(Analysis, M11_BaseZoneBetweenPerforationAndFrame)
{
    auto s = spec();
    s.perforation = true;
    s.dust = 20;
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    const auto zone = findBaseZone(d->regions, d->frame, BaseArea::Perforation, &scan.scan);
    ASSERT_TRUE(zone.has_value());
    EXPECT_GT(zone->w, zone->h) << "Streifen entlang der langen Kante";
    // Löcher liegen im äußeren Teil des Rands (15 … 55 % vom Außenrand, synthetic.cpp)
    const double tol = 1.5 / s.height;
    const model::NormRect& top = scan.truth.rebateTop;
    const model::NormRect& bottom = scan.truth.rebateBottom;
    const bool inTop = zone->y >= top.y + 0.55 * top.h - tol && zone->y + zone->h <= top.y + top.h + tol;
    const bool inBottom = zone->y >= bottom.y - tol && zone->y + zone->h <= bottom.y + 0.45 * bottom.h + tol;
    EXPECT_TRUE(inTop || inBottom) << zone->x << " " << zone->y << " " << zone->w << " " << zone->h;

    const auto m = BaseMeter{}.measureZone(scan.scan, d->regions, *zone);
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_LE(worstChannel(m->transmission, scan.truth.base), 0.02);
    EXPECT_EQ(m->area, *zone);
    ASSERT_EQ(m->mask.width, s.width);
    ASSERT_EQ(m->mask.height, s.height);
    const auto n = maskCounts(m->mask);
    EXPECT_EQ(n[BaseMask::Used], m->samples);
    EXPECT_GT(n[BaseMask::Used], 300);
    // Keine Messpunkte in einem Loch (Transmission 1)
    for (std::size_t i = 0; i < m->mask.labels.size(); ++i) {
        if (m->mask.labels[i] == BaseMask::Used) {
            ASSERT_LT(scan.scan.host()[i * 3], 0.95F) << "Pixel " << i;
        }
    }
}

// LF-BAS-01 (Wunsch 10.12.2026): Auto-Basis auf dem Steg zwischen zwei Bildfeldern.
TEST_F(Analysis, M11_BaseZoneBetweenFrames)
{
    auto s = spec();
    s.frames = 3;
    s.frame = {0.04, 0.2, 0.28, 0.6};
    s.frameGap = 0.04;
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    const auto zone = findBaseZone(d->regions, d->frame, BaseArea::BetweenFrames, &scan.scan);
    ASSERT_TRUE(zone.has_value());
    EXPECT_GT(zone->h, zone->w) << "Streifen entlang der Bildhöhe";
    const double tol = 1.5 / s.width;
    // senkrecht innerhalb der Bildhöhe, waagerecht zwischen zwei Feldern bzw. außerhalb aller Felder
    EXPECT_GE(zone->y, d->frame.y - tol);
    EXPECT_LE(zone->y + zone->h, d->frame.y + d->frame.h + tol);
    for (const model::NormRect& f : scan.truth.frames) {
        const bool overlaps = zone->x < f.x + f.w - tol && zone->x + zone->w > f.x + tol;
        EXPECT_FALSE(overlaps) << "Steg überdeckt ein Bildfeld";
    }
    const auto m = BaseMeter{}.measureZone(scan.scan, d->regions, *zone);
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_LE(worstChannel(m->transmission, scan.truth.base), 0.02);
}

// Fehler 10.12.2026 (echte Scans 102MSDCF MAT05164, 103MSDCF MAT05199): Die Nachbarbilder sind
// am Scanrand angeschnitten und stehen im Klassenbild als Filmrand (so liefert es die Erkennung
// bei diesen Scans). Der Steg-Streifen darf trotzdem nicht in ein Nachbarbild hineinreichen,
// sonst wird die Basis viel zu dicht gemessen.
TEST(BaseZoneTest, M11_StegStopsAtNeighbourLabelledAsRebate)
{
    constexpr int w = 300;
    constexpr int h = 200;
    const auto cls = [](int x, int y) {
        if (x >= 100 && x < 260 && y >= 40 && y < 160) {
            return RegionClass::Image;
        }
        // Perforation oben und unten: Löcher im äußeren Teil des Rands
        if ((y < 25 || y >= 175) && (y >= 5 && y < 195) && (x % 24) < 12) {
            return RegionClass::Background;
        }
        return RegionClass::Rebate; // auch die angeschnittenen Nachbarbilder x < 70 und x ≥ 290
    };
    std::vector<RegionClass> labels(static_cast<std::size_t>(w) * h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            labels[static_cast<std::size_t>(y) * w + static_cast<std::size_t>(x)] = cls(x, y);
        }
    }
    const RegionMap map(w, h, std::move(labels), 0.0, {model::NormRect{0, 0, 1, 40.0 / h}});
    const base::Vec3 base{0.70, 0.45, 0.30};
    // leftEnd: bis dahin reicht das linke Nachbarbild
    const auto scan = [&](int leftEnd) {
        return t::imageFrom(w, h, 3, [&, leftEnd](int x, int y, int c) {
        const double b = c == 0 ? base.x : c == 1 ? base.y : base.z;
        if (cls(x, y) == RegionClass::Background) {
            return 1.0F; // Loch
        }
        if (cls(x, y) == RegionClass::Image || x < leftEnd) {
            // belichtet: dichter als die Basis, mit Struktur
            return static_cast<float>(b * (0.15 + 0.1 * std::sin(x * 0.7 + y * 0.3)));
        }
        if (((x >= 96 && x < 100) || (x >= 260 && x < 264)) && y >= 40 && y < 160) {
            // unscharfer Übergang an der Bildkante (MAT05199): dunkler als der Steg
            return static_cast<float>(0.4 * b);
        }
        if (x >= 290) {
            // rechtes Nachbarbild (Himmel, MAT05199): nur im Blaukanal deutlich dichter
            return static_cast<float>(c == 2 ? 0.35 * b : 0.97 * b);
        }
        return static_cast<float>(b);
        });
    };
    const image::ImageBuffer img = scan(70);
    const model::NormRect frame{100.0 / w, 40.0 / h, 160.0 / w, 120.0 / h};
    const auto zone = findBaseZone(map, frame, BaseArea::BetweenFrames, &img);
    ASSERT_TRUE(zone.has_value());
    const double x0 = zone->x * w;
    const double x1 = (zone->x + zone->w) * w;
    EXPECT_TRUE((x0 >= 70.0 - 0.5 && x1 <= 100.0 + 0.5) || (x0 >= 260.0 - 0.5 && x1 <= 290.0 + 0.5))
        << "Steg " << x0 << " … " << x1;
    // links kein Steg (Nachbarbild bis an die Bildkante): rechts endet der Steg auch dort, wo
    // nur ein Kanal dichter wird
    const image::ImageBuffer noLeft = scan(98);
    const auto right = findBaseZone(map, frame, BaseArea::BetweenFrames, &noLeft);
    ASSERT_TRUE(right.has_value());
    EXPECT_GE(right->x * w, 260.0 - 0.5);
    EXPECT_LE((right->x + right->w) * w, 290.0 + 0.5) << "Steg reicht ins blaue Nachbarbild";
    const auto m = BaseMeter{}.measureZone(img, map, *zone);
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_NEAR(m->transmission.x, base.x, 1e-6);
    EXPECT_NEAR(m->transmission.z, base.z, 1e-6);
    // Perforationsseite: zwischen Bild und Löchern, ohne Loch
    const auto perf = findBaseZone(map, frame, BaseArea::Perforation, &img);
    ASSERT_TRUE(perf.has_value());
    const double y0 = perf->y * h;
    const double y1 = (perf->y + perf->h) * h;
    EXPECT_TRUE((y0 >= 25.0 - 0.5 && y1 <= 40.0 + 0.5) || (y0 >= 160.0 - 0.5 && y1 <= 175.0 + 0.5))
        << "Perforation " << y0 << " … " << y1;
}

// LF-BAS-02 (Nachfrage 10.12.2026): Der schmale Messstreifen ändert die Basis des Farbnegativs
// (und damit die Farbkorrektur je Kanal) nicht: Randbeschriftung nahe am Bild, Staub und
// Lichtleck werden auch dort verworfen; Ergebnis wie im ganzen Filmrand.
TEST_F(Analysis, M11_BaseZoneRobustAgainstDisturbances)
{
    auto s = spec();
    s.edgeText = true;
    s.dust = 60;
    s.lightLeak = true;
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    const auto all = BaseMeter{}.measure(scan.scan, d->regions);
    ASSERT_TRUE(all.has_value()) << all.error().message;
    const auto zone = findBaseZone(d->regions, d->frame, BaseArea::Perforation, &scan.scan);
    ASSERT_TRUE(zone.has_value());
    const auto m = BaseMeter{}.measureZone(scan.scan, d->regions, *zone);
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_LE(worstChannel(m->transmission, scan.truth.base), 0.02)
        << m->transmission.x << " " << m->transmission.y << " " << m->transmission.z;
    EXPECT_LE(worstChannel(m->transmission, all->transmission), 0.02);
    // Farbton (R/G, B/G) wie im ganzen Rand: das ist, was die Farbkorrektur je Kanal bestimmt
    EXPECT_NEAR(m->transmission.x / m->transmission.y, scan.truth.base.x / scan.truth.base.y, 0.02);
    EXPECT_NEAR(m->transmission.z / m->transmission.y, scan.truth.base.z / scan.truth.base.y, 0.02);
}

// LF-BAS-03: Auch die Messung im ganzen Filmrand und im Rechteck liefert Rechteck und Pixel.
TEST_F(Analysis, M11_MeasurementsReportAreaAndPixels)
{
    auto s = spec();
    s.edgeText = true;
    const t::SyntheticScan scan = t::makeNegative(s);
    const auto d = detector.detect(scan.scan, FilmType::ColorNegative);
    ASSERT_TRUE(d.has_value()) << d.error().message;
    const auto all = BaseMeter{}.measure(scan.scan, d->regions);
    ASSERT_TRUE(all.has_value()) << all.error().message;
    EXPECT_GT(all->area.w, 0.0);
    const auto n = maskCounts(all->mask);
    EXPECT_EQ(n[BaseMask::Used], all->samples);
    EXPECT_GT(n[BaseMask::Rejected], 0) << "Randbeschriftung wird verworfen und angezeigt";

    const model::NormRect r{0.032, scan.truth.rebateTop.y + 0.01, 0.025, scan.truth.rebateTop.h - 0.02};
    const auto manual = BaseMeter{}.measureRect(scan.scan, r);
    ASSERT_TRUE(manual.has_value()) << manual.error().message;
    EXPECT_EQ(manual->area, r);
    EXPECT_EQ(maskCounts(manual->mask)[BaseMask::Used], manual->samples);
}

// LF-BAS-02: Fehlfarbe im Filmrand (Lichtleck, Schleier) bei gleicher Helligkeit wie die Basis.
// Die Luminanz allein erkennt sie nicht; Ausreißer werden je Kanal und nach Farbton verworfen.
TEST_F(Analysis, M10_BaseIgnoresColorCastAtSameBrightness)
{
    const base::Vec3 truth{0.80, 0.50, 0.30};
    const double lum = 0.2627 * truth.x + 0.6780 * truth.y + 0.0593 * truth.z;
    // rötlich, gleiche Luminanz
    const double leakR = 0.95;
    const double leakB = 0.30;
    const double leakG = (lum - 0.2627 * leakR - 0.0593 * leakB) / 0.6780;
    std::mt19937 rng(7);
    std::normal_distribution<double> noise(0.0, 0.01);
    std::uniform_real_distribution<double> u(0.0, 1.0);
    std::vector<std::array<float, 3>> px(200U * 100U);
    for (auto& v : px) {
        const bool leak = u(rng) < 0.3; // 30 % des Rands betroffen
        const double n = noise(rng);
        v = {static_cast<float>((leak ? leakR : truth.x) * (1 + n)),
             static_cast<float>((leak ? leakG : truth.y) * (1 + n + noise(rng) * 0.3)),
             static_cast<float>((leak ? leakB : truth.z) * (1 + noise(rng)))};
    }
    // rechts eine Leuchtfläche (Lichtpegel), gemessen wird links
    const image::ImageBuffer img = t::imageFrom(220, 100, 3, [&](int x, int y, int c) {
        return x >= 200 ? 1.0F
                        : px[static_cast<std::size_t>(y) * 200U + static_cast<std::size_t>(x)]
                            [static_cast<std::size_t>(c)];
    });
    const auto m = BaseMeter{}.measureRect(img, model::NormRect{0.0, 0.0, 200.0 / 220.0, 1.0});
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_NEAR(m->transmission.x / truth.x, 1.0, 0.002) << m->transmission.x;
    EXPECT_NEAR(m->transmission.y / truth.y, 1.0, 0.002) << m->transmission.y;
    EXPECT_NEAR(m->transmission.z / truth.z, 1.0, 0.002) << m->transmission.z;
    EXPECT_GT(m->rejected, 0.2); // Anteil verworfener Punkte wird gemeldet
}

// LF-BAS-04
TEST_F(Analysis, U_ANA_08_ManualRectangle)
{
    auto s = spec();
    s.dust = 40;
    const t::SyntheticScan scan = t::makeNegative(s);
    // Rechteck im oberen Filmrand zwischen zwei Perforationslöchern
    const model::NormRect r{0.032, scan.truth.rebateTop.y + 0.01, 0.025, scan.truth.rebateTop.h - 0.02};
    const auto m = BaseMeter{}.measureRect(scan.scan, r);
    ASSERT_TRUE(m.has_value()) << m.error().message;
    EXPECT_NEAR(m->transmission.x, scan.truth.base.x, 1e-6);
    EXPECT_NEAR(m->transmission.y, scan.truth.base.y, 1e-6);
    EXPECT_NEAR(m->transmission.z, scan.truth.base.z, 1e-6);
    EXPECT_EQ(m->method, BaseMethod::Manual);
}

// LF-BAS-05
TEST_F(Analysis, U_ANA_09_StatisticalBaseGivesNeutralGrays)
{
    auto s = spec();
    s.rebate = false;
    s.holder = false;
    s.frame = {0.0, 0.0, 1.0, 1.0};
    const t::SyntheticScan scan = t::makeNegative(s);
    const BaseMeasurement b = BaseEstimator{}.estimate(scan.scan);
    EXPECT_EQ(b.method, BaseMethod::Statistical);
    const DensityRange r = AutoLevels{}.compute(densityOf(scan.scan, b.transmission), 0.0);
    const image::ImageBuffer out = convert(scan.scan, b.transmission, r);
    const int gw = s.width / 6;
    for (int i = 0; i < 6; ++i) {
        const base::Vec3 g = t::meanRgb(out, i * gw + gw / 4, s.height / 20, gw / 2, s.height / 10);
        EXPECT_LE(t::deltaToNeutral(g), 3.0) << "Graufeld " << i;
    }
}

// LF-KON-05
TEST(AutoLevelsTest, U_ANA_10_ClipShare)
{
    std::mt19937 rng(10);
    const image::ImageBuffer d = t::imageFrom(400, 250, 3, [&](int, int, int c) {
        return static_cast<float>(0.1 + 0.3 * c + 1.5 * static_cast<double>(rng() % 100000) / 100000.0);
    });
    for (const double clip : {0.0, 0.005, 0.02}) {
        const DensityRange r = AutoLevels{}.compute(d, clip);
        const double lo[3] = {r.dMin.x, r.dMin.y, r.dMin.z};
        const double hi[3] = {r.dMax.x, r.dMax.y, r.dMax.z};
        for (std::size_t c = 0; c < 3; ++c) {
            std::size_t out = 0;
            const auto v = d.host();
            for (std::size_t i = c; i < v.size(); i += 3) {
                out += (v[i] < lo[c] || v[i] > hi[c]) ? 1U : 0U;
            }
            EXPECT_NEAR(static_cast<double>(out) / static_cast<double>(v.size() / 3), clip, 0.001)
                << "clip " << clip << " Kanal " << c;
        }
    }
}

// LF-KON-06
TEST(AutoNeutralTest, U_ANA_11_RemovesColorCast)
{
    const base::Vec3 cast{1.25, 1.0, 0.75};
    const image::ImageBuffer positive = t::positiveImage(t::Pattern::Chart, 600, 400);
    const image::ImageBuffer tinted = t::imageFrom(600, 400, 3, [&](int x, int y, int c) {
        const double k = c == 0 ? cast.x : c == 1 ? cast.y : cast.z;
        return static_cast<float>(
            positive.host()[(static_cast<std::size_t>(y) * 600 + static_cast<std::size_t>(x)) * 3 +
                            static_cast<std::size_t>(c)] *
            k);
    });
    const base::Vec3 n = AutoNeutral{}.compute(tinted);
    const image::ImageBuffer corrected = t::imageFrom(600, 400, 3, [&](int x, int y, int c) {
        const double k = c == 0 ? n.y / n.x : c == 1 ? 1.0 : n.y / n.z;
        return static_cast<float>(
            tinted.host()[(static_cast<std::size_t>(y) * 600 + static_cast<std::size_t>(x)) * 3 +
                          static_cast<std::size_t>(c)] *
            k);
    });
    const int gw = 600 / 6;
    for (int i = 0; i < 6; ++i) {
        const base::Vec3 g = t::meanRgb(corrected, i * gw + gw / 4, 20, gw / 2, 40);
        EXPECT_LE(t::deltaToNeutral(g), 2.0) << "Graufeld " << i;
    }
}

// LF-EDT-13, LF-EDT-14
TEST(HistogramTest, U_ANA_12_HistogramAndClipShares)
{
    const image::ImageBuffer img = t::imageFrom(100, 100, 3, [](int x, int y, int) {
        const int i = y * 100 + x;
        return i < 100 ? 0.0F : i < 300 ? 1.0F : 0.5F; // 1 % schwarz, 2 % weiß
    });
    const image::Histogram h = HistogramCalculator{}.compute(img, 256);
    EXPECT_DOUBLE_EQ(h.clipLow.x, 0.01);
    EXPECT_DOUBLE_EQ(h.clipLow.z, 0.01);
    EXPECT_DOUBLE_EQ(h.clipHigh.y, 0.02);
    for (const auto& bins : h.bins) {
        ASSERT_EQ(bins.size(), 256U);
        std::uint64_t sum = 0;
        for (const auto b : bins) {
            sum += b;
        }
        EXPECT_EQ(sum, 10000U);
    }
    EXPECT_EQ(h.bins[image::Histogram::red][0], 100U);
    EXPECT_EQ(h.bins[image::Histogram::red][255], 200U);
}

} // namespace
} // namespace autoneg::analysis
