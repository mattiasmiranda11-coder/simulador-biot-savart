#include "ArrowRenderer.hpp"

#include <QFont>
#include <QLinearGradient>
#include <QPen>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

ArrowRenderer::ArrowRenderer(const EstiloFlecha& estilo)
    : estilo_(estilo) {}

void ArrowRenderer::descomponerEnPlano(PlanoFlecha plano, const Vector3D& campo,
                                       double& bu, double& bv, double& bNormal) {
    switch (plano) {
        case PlanoFlecha::XY:
            bu = campo.x;
            bv = campo.y;
            bNormal = campo.z;
            break;
        case PlanoFlecha::XZ:
            bu = campo.x;
            bv = campo.z;
            bNormal = campo.y;
            break;
        case PlanoFlecha::YZ:
            bu = campo.y;
            bv = campo.z;
            bNormal = campo.x;
            break;
    }
}

QColor ArrowRenderer::colorPorMagnitud(double magnitud, double minMag, double maxMag) {
    if (!std::isfinite(magnitud) || magnitud <= 0.0) {
        return QColor(70, 130, 220);
    }

    double t = 0.0;
    if (maxMag > minMag && std::isfinite(maxMag - minMag)) {
        // Escala logarítmica suave ayuda mucho en campos tipo Biot-Savart (decaimiento ~1/r^2 o 1/r^3)
        const double eps = 1e-30;
        const double logMin = std::log10(std::max(minMag, eps));
        const double logMax = std::log10(std::max(maxMag, minMag + eps));
        const double logVal = std::log10(std::max(magnitud, eps));
        if (logMax > logMin) {
            t = std::clamp((logVal - logMin) / (logMax - logMin), 0.0, 1.0);
        }
    } else {
        t = 0.5;
    }

    // Gradiente de 4 tramos: azul (0.0) -> cian (0.33) -> amarillo (0.67) -> rojo (1.0)
    QColor c0(56, 128, 255);
    QColor c1(0, 212, 200);
    QColor c2(250, 204, 21);
    QColor c3(239, 68, 68);

    auto lerpColor = [](const QColor& a, const QColor& b, double alpha) -> QColor {
        alpha = std::clamp(alpha, 0.0, 1.0);
        return QColor(
            static_cast<int>(std::round(a.red()   + alpha * (b.red()   - a.red()))),
            static_cast<int>(std::round(a.green() + alpha * (b.green() - a.green()))),
            static_cast<int>(std::round(a.blue()  + alpha * (b.blue()  - a.blue())))
        );
    };

    if (t < 1.0 / 3.0) {
        return lerpColor(c0, c1, t * 3.0);
    }
    if (t < 2.0 / 3.0) {
        return lerpColor(c1, c2, (t - 1.0 / 3.0) * 3.0);
    }
    return lerpColor(c2, c3, (t - 2.0 / 3.0) * 3.0);
}

void ArrowRenderer::dibujarSimboloNormal(QPainter& painter,
                                         const QPointF& centroPx,
                                         bool saliente,
                                         const QColor& color) const {
    const double radio = 5.5;
    painter.save();
    painter.setPen(QPen(color, 1.6));
    painter.setBrush(QColor(24, 28, 36, 210));
    painter.drawEllipse(centroPx, radio, radio);

    if (saliente) {
        // Campo saliente del plano (hacia el observador): punto central
        painter.setBrush(color);
        painter.drawEllipse(centroPx, 2.0, 2.0);
    } else {
        // Campo entrante al plano (lejos del observador): aspa en X
        const double d = radio * 0.58;
        painter.drawLine(QPointF(centroPx.x() - d, centroPx.y() - d),
                         QPointF(centroPx.x() + d, centroPx.y() + d));
        painter.drawLine(QPointF(centroPx.x() - d, centroPx.y() + d),
                         QPointF(centroPx.x() + d, centroPx.y() - d));
    }
    painter.restore();
}

void ArrowRenderer::dibujarFlecha(QPainter& painter,
                                  const QPointF& origenPx,
                                  PlanoFlecha plano,
                                  const Vector3D& campo,
                                  double minMag,
                                  double maxMag) const {
    if (!campo.finito()) return;

    const double magTotal = campo.norma();
    if (magTotal <= 1e-30) return;

    double bu = 0.0, bv = 0.0, bNormal = 0.0;
    descomponerEnPlano(plano, campo, bu, bv, bNormal);

    // En pantalla Qt, el eje v positivo apunta hacia arriba (-Y en píxeles)
    const double duPx = bu;
    const double dvPx = -bv;
    const double magEnPlano = std::hypot(bu, bv);

    const QColor color = colorPorMagnitud(magTotal, minMag, maxMag);
    const double razonNormal = std::abs(bNormal) / magTotal;
    const bool tieneNormalRelevante = (razonNormal >= estilo_.umbralNormalRelativo);

    // Si la componente en el plano es despreciable frente a la componente normal,
    // dibujamos únicamente el símbolo normal centrado en el punto.
    if (magEnPlano <= 1e-30 || (tieneNormalRelevante && magEnPlano < 0.25 * std::abs(bNormal))) {
        dibujarSimboloNormal(painter, origenPx, bNormal > 0.0, color);
        return;
    }

    // Orientación 2D en píxeles calculada con atan2
    const double anguloRad = std::atan2(dvPx, duPx);

    double fracRel = 0.5;
    if (maxMag > minMag) {
        fracRel = std::clamp((magTotal - minMag) / (maxMag - minMag), 0.0, 1.0);
    }
    const double largo = std::clamp(
        estilo_.longitudMinPx + fracRel * (estilo_.longitudMaxPx - estilo_.longitudMinPx),
        estilo_.longitudMinPx,
        estilo_.longitudMaxPx
    );

    const double dirX = std::cos(anguloRad);
    const double dirY = std::sin(anguloRad);

    // Centramos la flecha alrededor del punto de muestreo para evitar solapamientos
    const QPointF inicio(origenPx.x() - 0.5 * largo * dirX,
                         origenPx.y() - 0.5 * largo * dirY);
    const QPointF fin(origenPx.x() + 0.5 * largo * dirX,
                      origenPx.y() + 0.5 * largo * dirY);

    const double angAla = std::atan2(0.5 * estilo_.anchoCabezaPx, estilo_.altoCabezaPx);
    const QPointF ala1(
        fin.x() - estilo_.altoCabezaPx * std::cos(anguloRad - angAla),
        fin.y() - estilo_.altoCabezaPx * std::sin(anguloRad - angAla)
    );
    const QPointF ala2(
        fin.x() - estilo_.altoCabezaPx * std::cos(anguloRad + angAla),
        fin.y() - estilo_.altoCabezaPx * std::sin(anguloRad + angAla)
    );

    painter.save();
    painter.setPen(QPen(color, estilo_.grosorTrazoPx, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);

    painter.drawLine(inicio, fin);

    QPolygonF cabeza;
    cabeza << fin << ala1 << ala2;
    painter.drawPolygon(cabeza);

    // Si además existe componente normal apreciable, añadimos indicador en el origen
    if (tieneNormalRelevante) {
        dibujarSimboloNormal(painter, origenPx, bNormal > 0.0, color);
    }

    painter.restore();
}

void ArrowRenderer::dibujarLeyenda(QPainter& painter,
                                  const QRectF& rectLeyenda,
                                  double minMag,
                                  double maxMag) const {
    painter.save();

    painter.setPen(QPen(QColor(80, 92, 110), 1));
    painter.setBrush(QColor(28, 33, 42, 230));
    painter.drawRoundedRect(rectLeyenda, 6.0, 6.0);

    const QRectF barra(rectLeyenda.left() + 12.0,
                       rectLeyenda.top() + 26.0,
                       rectLeyenda.width() - 24.0,
                       12.0);

    QLinearGradient grad(barra.topLeft(), barra.topRight());
    grad.setColorAt(0.00, colorPorMagnitud(1.0, 0.0, 10.0));
    grad.setColorAt(0.33, colorPorMagnitud(3.3, 0.0, 10.0));
    grad.setColorAt(0.67, colorPorMagnitud(6.7, 0.0, 10.0));
    grad.setColorAt(1.00, colorPorMagnitud(10.0, 0.0, 10.0));

    painter.setPen(QPen(QColor(120, 130, 145), 1));
    painter.setBrush(grad);
    painter.drawRect(barra);

    painter.setPen(QColor(220, 228, 240));
    QFont f = painter.font();
    f.setPointSize(8);
    painter.setFont(f);
    painter.drawText(QPointF(rectLeyenda.left() + 12.0, rectLeyenda.top() + 16.0),
                     "|B| Magnitud del campo (T)");

    painter.drawText(QPointF(barra.left(), barra.bottom() + 14.0),
                     QString::number(minMag, 'e', 2));
    painter.drawText(QPointF(barra.right() - 56.0, barra.bottom() + 14.0),
                     QString::number(maxMag, 'e', 2));

    painter.restore();
}