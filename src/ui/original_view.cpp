#include "ui/original_view.hpp"

#include <QtGui/QPainter>
#include <QtGui/QPaintEvent>

#include <utility>

namespace autoneg::ui {

OriginalView::OriginalView(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("originalView"));
    setToolTip(tr("Der unveränderte Scan zum Vergleich: so sah das Negativ vor der Bearbeitung aus"));
    setMinimumSize(120, 80);
}

void OriginalView::expect(const model::FrameId& frame)
{
    if (frame == frame_) {
        return;
    }
    frame_ = frame;
    image_ = {};
    failed_ = false;
    update();
}

void OriginalView::setImage(const model::FrameId& frame, QImage img)
{
    if (frame != frame_) {
        return; // Ergebnis zu einem anderen Bild
    }
    failed_ = img.isNull();
    image_ = std::move(img);
    update();
}

void OriginalView::paintEvent(QPaintEvent* /*e*/)
{
    QPainter p(this);
    p.fillRect(rect(), palette().color(QPalette::Window).darker(115));
    if (image_.isNull()) {
        p.setPen(palette().color(QPalette::PlaceholderText));
        p.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap,
                   failed_ ? tr("Original nicht verfügbar") : tr("Original wird geladen …"));
        return;
    }
    // ganzes Bild einpassen, Seitenverhältnis bleibt
    const QSizeF s = QSizeF(image_.size()).scaled(QSizeF(size()) - QSizeF(8, 8), Qt::KeepAspectRatio);
    const QRectF target(QPointF((width() - s.width()) / 2.0, (height() - s.height()) / 2.0), s);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(target, image_);
}

} // namespace autoneg::ui
