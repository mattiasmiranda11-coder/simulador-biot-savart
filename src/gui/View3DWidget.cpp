#include "View3DWidget.hpp"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QString>
#include <algorithm>
#include <cmath>

View3DWidget::View3DWidget(QWidget* parent)
    : QWidget(parent) {
    setMinimumSize(480, 360);
    proyeccion_.setCentroPantalla(QPointF(width() * 0.5, height() * 0.5));

    btnReset_ = new QPushButton(QString::fromUtf8("Vista isométrica"), this);
    btnReset_->move(12, 12);
    btnReset_->adjustSize();
    connect(btnReset_, &QPushButton::clicked, this, &View3DWidget::restablecerVista);
}

void View3DWidget::setDatosSimulacion(const std::vector<Segmento>& segmentos,
                                      double corriente,
                                      double limiteEscena,
                                      const std::vector<MuestraCampo2D>& muestras) {
    segmentos_ = segmentos;
    corriente_ = corriente;
    limiteEscena_ = (limiteEscena > 1e-6) ? limiteEscena : 1.0;
    muestras_ = muestras;

    const double ladoPx = std::max(120.0, static_cast<double>(std::min(width(), height())) - 96.0);
    proyeccion_.setEscalaBase(ladoPx / (2.2 * limiteEscena_));
    update();
}

void View3DWidget::limpiarEscena() {
    segmentos_.clear();
    muestras_.clear();
    corriente_ = 0.0;
    update();
}

void View3DWidget::restablecerVista() {
    proyeccion_.restablecerIsometrica();
    update();
}

void View3DWidget::acercar() {
    proyeccion_.ajustarZoom(1.2);
    update();
}

void View3DWidget::alejar() {
    proyeccion_.ajustarZoom(1.0 / 1.2);
    update();
}

void View3DWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    proyeccion_.setCentroPantalla(QPointF(width() * 0.5, height() * 0.5));
    const double ladoPx = std::max(120.0, static_cast<double>(std::min(width(), height())) - 96.0);
    proyeccion_.setEscalaBase(ladoPx / (2.2 * limiteEscena_));
}

void View3DWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton || event->button() == Qt::RightButton) {
        arrastrando_ = true;
        ultimoMousePx_ = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void View3DWidget::mouseMoveEvent(QMouseEvent* event) {
    if (arrastrando_) {
        const QPoint delta = event->pos() - ultimoMousePx_;
        ultimoMousePx_ = event->pos();

        proyeccion_.rotarGrados(delta.x() * 0.5, delta.y() * 0.5);
        update();
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void View3DWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (arrastrando_ && (event->button() == Qt::LeftButton || event->button() == Qt::RightButton)) {
        arrastrando_ = false;
        unsetCursor();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void View3DWidget::wheelEvent(QWheelEvent* event) {
    const int deltaY = event->angleDelta().y();
    if (deltaY != 0) {
        const double factor = (deltaY > 0) ? 1.12 : (1.0 / 1.12);
        proyeccion_.ajustarZoom(factor);
        update();
        event->accept();
        return;
    }
    QWidget::wheelEvent(event);
}

void View3DWidget::dibujarFlechaPantalla(QPainter& painter,
                                         const QPointF& inicioPx,
                                         const QPointF& finPx,
                                         const QColor& color) const {
    const double dx = finPx.x() - inicioPx.x();
    const double dy = finPx.y() - inicioPx.y();
    const double largo = std::hypot(dx, dy);
    if (largo < 1.5) return;

    const double angulo = std::atan2(dy, dx);
    const double tamCabeza = std::clamp(largo * 0.32, 5.0, 9.0);
    const double angAla = 0.45;

    const QPointF ala1(finPx.x() - tamCabeza * std::cos(angulo - angAla),
                       finPx.y() - tamCabeza * std::sin(angulo - angAla));
    const QPointF ala2(finPx.x() - tamCabeza * std::cos(angulo + angAla),
                       finPx.y() - tamCabeza * std::sin(angulo + angAla));

    painter.save();
    painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);
    painter.drawLine(inicioPx, finPx);

    QPolygonF cabeza;
    cabeza << finPx << ala1 << ala2;
    painter.drawPolygon(cabeza);
    painter.restore();
}

void View3DWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(20, 24, 32));

    const double ejeLen = std::max(0.25, limiteEscena_ * 0.6);
    auto dibujarEje = [&](const Vector3D& dir, const QColor& col, const QString& etiq) {
        QPointF p0, p1;
        double prof = 0.0;
        proyeccion_.proyectarVectorDesde({0.0, 0.0, 0.0}, dir, ejeLen, p0, p1, prof);
        painter.setPen(QPen(col, 1.6, Qt::DashLine));
        painter.drawLine(p0, p1);
        painter.setPen(col);
        painter.drawText(p1 + QPointF(4, -4), etiq);
    };

    dibujarEje({1.0, 0.0, 0.0}, QColor(240, 90, 90), "X");
    dibujarEje({0.0, 1.0, 0.0}, QColor(90, 220, 120), "Y");
    dibujarEje({0.0, 0.0, 1.0}, QColor(90, 165, 255), "Z");

    std::vector<SegmentoProyectado3D> segsProj;
    segsProj.reserve(segmentos_.size());
    for (const auto& s : segmentos_) {
        const Vector3D pIni3D = s.centro - s.dl * 0.5;
        const Vector3D pFin3D = s.centro + s.dl * 0.5;
        const auto a = proyeccion_.proyectarPunto(pIni3D);
        const auto b = proyeccion_.proyectarPunto(pFin3D);
        segsProj.push_back({a.pantallaPx, b.pantallaPx, 0.5 * (a.profundidad + b.profundidad)});
    }

    std::vector<double> magnitudes;
    magnitudes.reserve(muestras_.size());
    for (const auto& m : muestras_) {
        if (!m.campo.has_value() || !m.campo->finito()) continue;
        const double mag = m.campo->norma();
        if (mag > 0.0) magnitudes.push_back(mag);
    }

    double minMag = 0.0;
    double maxMag = 0.0;
    if (!magnitudes.empty()) {
        std::sort(magnitudes.begin(), magnitudes.end());
        minMag = magnitudes[static_cast<size_t>(0.02 * static_cast<double>(magnitudes.size() - 1))];
        maxMag = magnitudes[static_cast<size_t>(0.98 * static_cast<double>(magnitudes.size() - 1))];
        if (maxMag <= minMag) maxMag = minMag * 10.0;
    }

    std::vector<FlechaProyectada3D> flechasProj;
    flechasProj.reserve(muestras_.size());

    for (const auto& m : muestras_) {
        if (!m.campo.has_value() || !m.campo->finito()) continue;
        const double mag = m.campo->norma();
        if (mag <= 1e-30) continue;

        const Vector3D dirUnit = (*m.campo) * (1.0 / mag);
        const PuntoProyectado3D origenProj = proyeccion_.proyectarPunto(m.posicion);

        double frac = 0.5;
        if (maxMag > minMag) {
            frac = std::clamp((mag - minMag) / (maxMag - minMag), 0.0, 1.0);
        }
        const double largoPx = 10.0 + frac * 18.0;

        const PuntoProyectado3D finUnitProj =
            proyeccion_.proyectarPunto(m.posicion + dirUnit * 0.1);
        double vx = finUnitProj.pantallaPx.x() - origenProj.pantallaPx.x();
        double vy = finUnitProj.pantallaPx.y() - origenProj.pantallaPx.y();
        const double vNorm = std::hypot(vx, vy);
        if (vNorm > 1e-6) {
            vx = (vx / vNorm) * largoPx;
            vy = (vy / vNorm) * largoPx;
        }

        const QPointF inicioPx(origenProj.pantallaPx.x() - 0.5 * vx,
                               origenProj.pantallaPx.y() - 0.5 * vy);
        const QPointF finPx(origenProj.pantallaPx.x() + 0.5 * vx,
                            origenProj.pantallaPx.y() + 0.5 * vy);

        flechasProj.push_back({inicioPx, finPx, mag, origenProj.profundidad});
    }

    QColor colorConductor =
        (corriente_ < 0.0) ? QColor(80, 180, 255) : QColor(245, 166, 35);
    painter.setPen(QPen(colorConductor, 3.0, Qt::SolidLine, Qt::RoundCap));
    for (const auto& sp : segsProj) {
        painter.drawLine(sp.inicioPx, sp.finPx);
    }

    for (const auto& fp : flechasProj) {
        const QColor col = ArrowRenderer::colorPorMagnitud(fp.magnitud, minMag, maxMag);
        dibujarFlechaPantalla(painter, fp.inicioPx, fp.finPx, col);
    }

    painter.setPen(QColor(195, 205, 220));
    QFont f = painter.font();
    f.setPointSize(8);
    painter.setFont(f);
    painter.drawText(12, height() - 12,
                     QString::fromUtf8("Arrastra para rotar | Rueda para zoom | Yaw: %1°  Pitch: %2°  Zoom: %3x")
                         .arg(proyeccion_.yawGrados(), 0, 'f', 1)
                         .arg(proyeccion_.pitchGrados(), 0, 'f', 1)
                         .arg(proyeccion_.zoom(), 0, 'f', 2));
}
