#include "CanvasWidget.hpp"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QResizeEvent>
#include <algorithm>
#include <cmath>

CanvasWidget::CanvasWidget(QWidget* parent)
    : QWidget(parent) {
    setMinimumSize(480, 360);
    setAutoFillBackground(false);
    recalcularTransformacion();
}

void CanvasWidget::setPlanoObservacion(PlanoObservacion plano) {
    if (plano_ == plano) return;
    plano_ = plano;
    recalcularTransformacion();
    update();
}

void CanvasWidget::setLimitesFisicos(double minU, double maxU, double minV, double maxV) {
    if (minU > maxU) std::swap(minU, maxU);
    if (minV > maxV) std::swap(minV, maxV);

    // Evitar rango degenerado de ancho/alto cero
    if (std::abs(maxU - minU) < 1e-9) {
        minU -= 0.5;
        maxU += 0.5;
    }
    if (std::abs(maxV - minV) < 1e-9) {
        minV -= 0.5;
        maxV += 0.5;
    }

    minU_ = minU;
    maxU_ = maxU;
    minV_ = minV;
    maxV_ = maxV;

    recalcularTransformacion();
    update();
}

void CanvasWidget::setSegmentosConductor(const std::vector<Segmento>& segmentos, double corriente) {
    segmentos_ = segmentos;
    corriente_ = corriente;
    update();
}

void CanvasWidget::setMuestrasCampo(const std::vector<MuestraCampo2D>& muestras) {
    muestras_ = muestras;
    update();
}

void CanvasWidget::limpiarEscena() {
    segmentos_.clear();
    muestras_.clear();
    corriente_ = 0.0;
    update();
}

QRectF CanvasWidget::areaDibujo() const {
    const double w = std::max(1.0, static_cast<double>(width() - 2 * margenPx_));
    const double h = std::max(1.0, static_cast<double>(height() - 2 * margenPx_));
    return QRectF(margenPx_, margenPx_, w, h);
}

void CanvasWidget::recalcularTransformacion() {
    const QRectF rect = areaDibujo();
    const double anchoFisico = std::max(1e-9, maxU_ - minU_);
    const double altoFisico  = std::max(1e-9, maxV_ - minV_);

    // Escala uniforme para mantener proporción geométrica y ángulos reales
    const double escalaX = rect.width() / anchoFisico;
    const double escalaY = rect.height() / altoFisico;
    escala_ = std::max(1e-6, std::min(escalaX, escalaY));

    const double centroFisicoU = 0.5 * (minU_ + maxU_);
    const double centroFisicoV = 0.5 * (minV_ + maxV_);

    // En Qt, Y crece hacia abajo; en coordenadas físicas V crece hacia arriba
    const double centroPxX = rect.center().x();
    const double centroPxY = rect.center().y();

    origenPx_.setX(centroPxX - centroFisicoU * escala_);
    origenPx_.setY(centroPxY + centroFisicoV * escala_);
}

QPointF CanvasWidget::mundoAPantalla(double u, double v) const {
    const double px = origenPx_.x() + u * escala_;
    const double py = origenPx_.y() - v * escala_;
    return QPointF(px, py);
}

std::pair<double, double> CanvasWidget::pantallaAMundo(const QPointF& px) const {
    const double u = (px.x() - origenPx_.x()) / escala_;
    const double v = (origenPx_.y() - px.y()) / escala_;
    return {u, v};
}

std::pair<double, double> CanvasWidget::proyectarAlPlano(const Vector3D& p) const {
    // Si Vector3D usa getters como p.getX(), cambiar aquí (.x / .y / .z)
    switch (plano_) {
        case PlanoObservacion::XY: return {p.x, p.y};
        case PlanoObservacion::XZ: return {p.x, p.z};
        case PlanoObservacion::YZ: return {p.y, p.z};
    }
    return {p.x, p.y};
}

void CanvasWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    recalcularTransformacion();
}

void CanvasWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.fillRect(rect(), QColor(24, 28, 36));

    dibujarFondoYEjes(painter);
    dibujarConductor2D(painter);

    // T3.1.2 (ArrowRenderer) y T3.1.3 (View3DProjection) se integrarán aquí
}

void CanvasWidget::dibujarFondoYEjes(QPainter& painter) const {
    const QRectF area = areaDibujo();

    // Marco del área de simulación
    painter.setPen(QPen(QColor(70, 80, 95), 1));
    painter.setBrush(QColor(30, 35, 45));
    painter.drawRect(area);

    // Ejes coordenados físicos u = 0 y v = 0 si caen dentro del rango visible
    const QPointF pOrigen = mundoAPantalla(0.0, 0.0);
    painter.setPen(QPen(QColor(110, 125, 145), 1, Qt::DashLine));

    if (pOrigen.x() >= area.left() && pOrigen.x() <= area.right()) {
        painter.drawLine(QPointF(pOrigen.x(), area.top()),
                         QPointF(pOrigen.x(), area.bottom()));
    }
    if (pOrigen.y() >= area.top() && pOrigen.y() <= area.bottom()) {
        painter.drawLine(QPointF(area.left(), pOrigen.y()),
                         QPointF(area.right(), pOrigen.y()));
    }

    // Etiquetas de ejes según el plano
    QString etiqU = "X (m)";
    QString etiqV = "Y (m)";
    if (plano_ == PlanoObservacion::XZ) {
        etiqU = "X (m)";
        etiqV = "Z (m)";
    } else if (plano_ == PlanoObservacion::YZ) {
        etiqU = "Y (m)";
        etiqV = "Z (m)";
    }

    painter.setPen(QColor(210, 220, 235));
    QFont fuente = painter.font();
    fuente.setPointSize(9);
    painter.setFont(fuente);

    painter.drawText(QPointF(area.right() - 55, area.bottom() + 18), etiqU);
    painter.drawText(QPointF(8, area.top() + 10), etiqV);
}

void CanvasWidget::dibujarConductor2D(QPainter& painter) const {
    if (segmentos_.empty()) return;

    // Color según el signo de la corriente (RF2)
    QColor colorConductor = QColor(245, 166, 35);
    if (corriente_ < 0.0) {
        colorConductor = QColor(80, 180, 255);
    } else if (std::abs(corriente_) < 1e-12) {
        colorConductor = QColor(160, 170, 185);
    }

    painter.setPen(QPen(colorConductor, 3.0, Qt::SolidLine, Qt::RoundCap));

    for (const auto& seg : segmentos_) {
        const auto [uCentro, vCentro] = proyectarAlPlano(seg.centro);
        const auto [du, dv]         = proyectarAlPlano(seg.dl);

        // Segmento aproximado alrededor de su punto medio: centro - dl/2 a centro + dl/2
        const QPointF pInicio = mundoAPantalla(uCentro - 0.5 * du, vCentro - 0.5 * dv);
        const QPointF pFin    = mundoAPantalla(uCentro + 0.5 * du, vCentro + 0.5 * dv);

        painter.drawLine(pInicio, pFin);
    }
}