#pragma once

#include "model/ids.hpp"

#include <QtGui/QImage>
#include <QtWidgets/QWidget>

namespace autoneg::ui {

/// Fenster „Original“ (Wunsch 10.12.2026, zu LF-UI-01/LF-KON-08): zeigt dauerhaft den
/// unveränderten Scan des aktuellen Bilds, ganz und ungeschnitten, nur in seine Lage gedreht.
/// Das Bild kommt fertig verkleinert vom MainWindow (Vorschaudienst der Miniaturen).
class OriginalView final : public QWidget
{
    Q_OBJECT

public:
    explicit OriginalView(QWidget* parent = nullptr);
    /// Erwartetes Bild: nur Ergebnisse für frame werden angenommen (ältere Aufträge verwerfen).
    void expect(const model::FrameId& frame);
    /// Ergebnis eines Auftrags; leeres Bild: konnte nicht berechnet werden.
    void setImage(const model::FrameId& frame, QImage img);
    [[nodiscard]] const QImage& image() const { return image_; }
    [[nodiscard]] QSize sizeHint() const override { return {260, 180}; }

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    model::FrameId frame_;
    QImage image_;
    bool failed_ = false;
};

} // namespace autoneg::ui
