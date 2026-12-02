#include "ArrowRenderer.hpp"

#include <QFont>
#include <QPen>
#include <QPolygonF>
#include <QString>
#include <algorithm>
#include <cmath>

ArrowRenderer::ArrowRenderer(const EstiloFlecha& estilo) : estilo_(estilo) {}

void ArrowRenderer::descomponerEnPlano(PlanoFlecha plano, const Vector3D& campo,
                                       double& bu, double& bv, double& bNormal) {
    switch (plano) {
        case PlanoFlecha::XY: bu = campo.x; bv = campo.y; bNormal = campo.z; break;
        case PlanoFlecha::XZ: bu = campo.x; bv = campo.z; bNormal = campo.y; break;
        case PlanoFlecha::YZ: bu = campo.y; bv = campo.z; bNormal = campo.x; break;
    }
}

QColor ArrowRenderer::colorPorMagnitud(double magnitud, double minMag, double maxMag) {
    if (!std::isfinite(magnitud) || magnitud <= 0.0) return QColor(56, 128, 255);
    double t = 0.5;
    if (maxMag > minMag && minMag > 0.0 && std::isfinite(maxMag - minMag)) {
        const double lo = std::log10(minMag);
        const double hi = std::log10(maxMag);
        if (hi > lo) t = std::clamp((std::log10(std::clamp(magnitud, minMag, maxMag)) - lo) / (hi - lo), 0.0, 1.0);
    }
    const QColor colors[] = {QColor(56, 128, 255), QColor(0, 212, 200), QColor(250, 204, 21), QColor(239, 68, 68)};
    const double scaled = t * 3.0;
    const int segment = std::min(2, static_cast<int>(scaled));
    const double alpha = scaled - segment;
    const QColor& a = colors[segment];
    const QColor& b = colors[segment + 1];
    return QColor(static_cast<int>(std::round(a.red() + alpha * (b.red() - a.red()))),
                  static_cast<int>(std::round(a.green() + alpha * (b.green() - a.green()))),
                  static_cast<int>(std::round(a.blue() + alpha * (b.blue() - a.blue()))));
}

void ArrowRenderer::dibujarSimboloNormal(QPainter& painter, const QPointF& centro, bool saliente,
                                         const QColor& color) const {
    constexpr double radio = 5.5;
    painter.save();
    painter.setPen(QPen(color, 1.6));
    painter.setBrush(QColor(24, 28, 36, 210));
    painter.drawEllipse(centro, radio, radio);
    if (saliente) {
        painter.setBrush(color);
        painter.drawEllipse(centro, 2.0, 2.0);
    } else {
        const double d = radio * 0.58;
        painter.drawLine(centro + QPointF(-d, -d), centro + QPointF(d, d));
        painter.drawLine(centro + QPointF(-d, d), centro + QPointF(d, -d));
    }
    painter.restore();
}

void ArrowRenderer::dibujarFlecha(QPainter& painter, const QPointF& origen, PlanoFlecha plano,
                                  const Vector3D& campo, double minMag, double maxMag) const {
    if (!campo.finito()) return;
    const double mag = campo.norma();
    if (mag <= 1e-30) return;
    double bu = 0.0, bv = 0.0, bn = 0.0;
    descomponerEnPlano(plano, campo, bu, bv, bn);
    const QColor color = colorPorMagnitud(mag, minMag, maxMag);
    const double inPlane = std::hypot(bu, bv);
    const bool normalRelevant = std::abs(bn) / mag >= estilo_.umbralNormalRelativo;
    if (inPlane <= 1e-30 || (normalRelevant && inPlane < 0.25 * std::abs(bn))) {
        dibujarSimboloNormal(painter, origen, bn > 0.0, color);
        return;
    }
    const double angle = std::atan2(-bv, bu);
    double relative = maxMag > minMag ? std::clamp((mag - minMag) / (maxMag - minMag), 0.0, 1.0) : 0.5;
    const double length = std::clamp(estilo_.longitudMinPx + relative * (estilo_.longitudMaxPx - estilo_.longitudMinPx),
                                     estilo_.longitudMinPx, estilo_.longitudMaxPx);
    const QPointF direction(std::cos(angle), std::sin(angle));
    const QPointF start = origen - direction * (0.5 * length);
    const QPointF end = origen + direction * (0.5 * length);
    const double wing = std::atan2(0.5 * estilo_.anchoCabezaPx, estilo_.altoCabezaPx);
    const QPointF wing1(end.x() - estilo_.altoCabezaPx * std::cos(angle - wing), end.y() - estilo_.altoCabezaPx * std::sin(angle - wing));
    const QPointF wing2(end.x() - estilo_.altoCabezaPx * std::cos(angle + wing), end.y() - estilo_.altoCabezaPx * std::sin(angle + wing));
    painter.save();
    painter.setPen(QPen(color, estilo_.grosorTrazoPx, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);
    painter.drawLine(start, end);
    QPolygonF head;
    head << end << wing1 << wing2;
    painter.drawPolygon(head);
    if (normalRelevant) dibujarSimboloNormal(painter, origen, bn > 0.0, color);
    painter.restore();
}

void ArrowRenderer::dibujarLeyenda(QPainter& painter, const QRectF& rect, double minMag, double maxMag) const {
    if (minMag <= 0.0 || maxMag <= 0.0) return;
    if (maxMag <= minMag) maxMag = minMag * 10.0;
    painter.save();
    painter.setPen(QPen(QColor(80, 92, 110), 1));
    painter.setBrush(QColor(28, 33, 42, 235));
    painter.drawRoundedRect(rect, 6.0, 6.0);
    QFont font = painter.font();
    font.setPointSize(8);
    painter.setFont(font);
    painter.setPen(QColor(220, 228, 240));
    painter.drawText(QPointF(rect.left() + 8.0, rect.top() + 13.0), QString::fromUtf8("|B| (T), escala log"));
    const double x = rect.left() + 8.0, y = rect.top() + 18.0;
    const double width = std::max(10.0, rect.width() - 16.0), height = 9.0;
    constexpr int strips = 48;
    for (int i = 0; i < strips; ++i) {
        const double t = (static_cast<double>(i) + 0.5) / strips;
        const double value = minMag * std::pow(maxMag / minMag, t);
        painter.fillRect(QRectF(x + width * i / strips, y, width / strips + 1.0, height), colorPorMagnitud(value, minMag, maxMag));
    }
    painter.setPen(QPen(QColor(120, 130, 145), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(x, y, width, height));
    painter.setPen(QColor(220, 228, 240));
    painter.drawText(QPointF(x, y + height + 12.0), QString::number(minMag, 'e', 2));
    painter.drawText(QPointF(x + width - 52.0, y + height + 12.0), QString::number(maxMag, 'e', 2));
    painter.restore();
}
