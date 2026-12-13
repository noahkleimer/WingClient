#pragma once
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>

// Logo: weisses/dunkles "W" auf gruenem Quadrat (Fenster-Icon, AppImage-Icon, Seitenleiste)
inline QPixmap logoPixmap(int px) {
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    const double s = px / 36.0;
    p.scale(s, s);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#30b45c"));
    p.drawRoundedRect(QRectF(0, 0, 36, 36), 8, 8);
    p.setPen(QPen(QColor("#07140c"), 3.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    QPainterPath w;
    w.moveTo(8.5, 11); w.lineTo(13.5, 25.5); w.lineTo(18, 15); w.lineTo(22.5, 25.5); w.lineTo(27.5, 11);
    p.drawPath(w);
    return pm;
}
