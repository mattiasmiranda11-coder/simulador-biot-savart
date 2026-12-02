#include "CanvasWidget.hpp"

#include <QBrush>
#include <QColor>
#include <QFont>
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

void CanvasWidget::setMostrarCampoInterno(bool mostrar) {
    mostrarCampoInterno_ = mostrar;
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

    const double escalaX = rect.width() / anchoFisico;
    const double escalaY = rect.height() / altoFisico;
    escala_ = std::max(1e-6, std::min(escalaX, escalaY));

    const double centroFisicoU = 0.5 * (minU_ + maxU_);
    const double centroFisicoV = 0.5 * (minV_ + maxV_);

    origenPx_.setX(rect.center().x() - centroFisicoU * escala_);
    origenPx_.setY(rect.center().y() + centroFisicoV * escala_);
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
    if (mostrarCampoInterno_) {
        dibujarCampo2D(painter);
    }
}

void CanvasWidget::dibujarFondoYEjes(QPainter& painter) const {
    const QRectF area = areaDibujo();

    painter.setPen(QPen(QColor(70, 80, 95), 1));
    painter.setBrush(QColor(30, 35, 45));
    painter.drawRect(area);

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

    QString etiqU = "X (m)";
    QString etiqV = "Y (m)";
    QString nombrePlano = "XY (z = 0)";
    if (plano_ == PlanoObservacion::XZ) {
        etiqU = "X (m)";
        etiqV = "Z (m)";
        nombrePlano = "XZ (y = 0)";
    } else if (plano_ == PlanoObservacion::YZ) {
        etiqU = "Y (m)";
        etiqV = "Z (m)";
        nombrePlano = "YZ (x = 0)";
    }

    painter.setPen(QColor(210, 220, 235));
    QFont fuente = painter.font();
    fuente.setPointSize(9);
    painter.setFont(fuente);

    painter.drawText(QPointF(area.right() - 55, area.bottom() + 18), etiqU);
    painter.drawText(QPointF(8, area.top() + 10), etiqV);

    const double limiteMax = std::max(std::abs(maxU_), std::abs(maxV_));
    const QString encabezado = QString::fromUtf8("Plano ") + nombrePlano +
                               QString::fromUtf8("   límite ±") +
                               QString::number(limiteMax, 'g', 3) + QString::fromUtf8(" m");
    painter.drawText(QPointF(area.left(), 24.0), encabezado);
}

void CanvasWidget::dibujarConductor2D(QPainter& painter) const {
    if (segmentos_.empty()) return;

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

        const QPointF pInicio = mundoAPantalla(uCentro - 0.5 * du, vCentro - 0.5 * dv);
        const QPointF pFin    = mundoAPantalla(uCentro + 0.5 * du, vCentro + 0.5 * dv);

        painter.drawLine(pInicio, pFin);
    }
}

void CanvasWidget::dibujarCampo2D(QPainter& painter) const {
    if (muestras_.empty()) return;

    std::vector<double> magnitudes;
    magnitudes.reserve(muestras_.size());
    for (const auto& m : muestras_) {
        if (m.campo.has_value() && m.campo->finito()) {
            const double mag = m.campo->norma();
            if (mag > 0.0) {
                magnitudes.push_back(mag);
            }
        }
    }
    if (magnitudes.empty()) return;

    std::sort(magnitudes.begin(), magnitudes.end());
    const double minMag = magnitudes[static_cast<size_t>(0.02 * static_cast<double>(magnitudes.size() - 1))];
    double maxMag = magnitudes[static_cast<size_t>(0.98 * static_cast<double>(magnitudes.size() - 1))];
    if (maxMag <= minMag) {
        maxMag = minMag * 10.0;
    }

    PlanoFlecha planoFlecha = PlanoFlecha::XY;
    if (plano_ == PlanoObservacion::XZ) {
        planoFlecha = PlanoFlecha::XZ;
    } else if (plano_ == PlanoObservacion::YZ) {
        planoFlecha = PlanoFlecha::YZ;
    }

    // Estimación automática del espaciado de grilla para evitar solapamientos
    const int nAprox = std::max(2, static_cast<int>(std::round(std::sqrt(static_cast<double>(muestras_.size())))));
    const double pasoMetros = (maxU_ - minU_) / static_cast<double>(nAprox - 1);
    const double celdaPx = std::max(12.0, pasoMetros * escala_);

    ArrowRenderer rendererLocal = arrowRenderer_;
    EstiloFlecha estilo = rendererLocal.estilo();
    estilo.longitudMinPx = 0.40 * celdaPx;
    estilo.longitudMaxPx = 0.85 * celdaPx;
    estilo.altoCabezaPx  = std::min(8.0, 0.35 * celdaPx);
    estilo.anchoCabezaPx = 0.8 * estilo.altoCabezaPx;
    estilo.grosorTrazoPx = 1.6;
    rendererLocal.setEstilo(estilo);

    for (const auto& m : muestras_) {
        if (!m.campo.has_value() || !m.campo->finito()) continue;
        const auto [u, v] = proyectarAlPlano(m.posicion);
        const QPointF pPx = mundoAPantalla(u, v);
        rendererLocal.dibujarFlecha(painter, pPx, planoFlecha, *m.campo, minMag, maxMag);
    }

    const QRectF cajaLeyenda(width() - 236.0, 3.0, 230.0, 44.0);
    rendererLocal.dibujarLeyenda(painter, cajaLeyenda, minMag, maxMag);
}
