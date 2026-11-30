#include "View3DProjection.hpp"

#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {
constexpr double kGradosARadianes = M_PI / 180.0;
constexpr double kZoomMin = 0.1;
constexpr double kZoomMax = 20.0;
constexpr double kPitchMin = -89.0;
constexpr double kPitchMax = 89.0;

double normalizarAnguloGrados(double grados) {
    double r = std::fmod(grados, 360.0);
    if (r > 180.0) r -= 360.0;
    if (r < -180.0) r += 360.0;
    return r;
}
} // namespace

View3DProjection::View3DProjection() {
    restablecerIsometrica();
}

void View3DProjection::restablecerIsometrica() {
    yawDeg_ = 45.0;
    pitchDeg_ = 35.26438968; // arctan(1 / sqrt(2)) en grados
    zoom_ = 1.0;
}

void View3DProjection::setRotacionGrados(double yawDeg, double pitchDeg) {
    if (std::isfinite(yawDeg)) {
        yawDeg_ = normalizarAnguloGrados(yawDeg);
    }
    if (std::isfinite(pitchDeg)) {
        pitchDeg_ = std::clamp(pitchDeg, kPitchMin, kPitchMax);
    }
}

void View3DProjection::rotarGrados(double deltaYawDeg, double deltaPitchDeg) {
    setRotacionGrados(yawDeg_ + deltaYawDeg, pitchDeg_ + deltaPitchDeg);
}

void View3DProjection::setZoom(double zoom) {
    if (!std::isfinite(zoom)) return;
    zoom_ = std::clamp(zoom, kZoomMin, kZoomMax);
}

void View3DProjection::ajustarZoom(double factor) {
    if (!std::isfinite(factor) || factor <= 0.0) return;
    setZoom(zoom_ * factor);
}

void View3DProjection::setCentroPantalla(const QPointF& centroPx) {
    centroPx_ = centroPx;
}

void View3DProjection::setEscalaBase(double pixelesPorMetro) {
    if (std::isfinite(pixelesPorMetro) && pixelesPorMetro > 0.0) {
        escalaBase_ = pixelesPorMetro;
    }
}

Vector3D View3DProjection::rotarPunto(const Vector3D& punto) const {
    if (!punto.finito()) return {0.0, 0.0, 0.0};

    const double yaw = yawDeg_ * kGradosARadianes;
    const double pitch = pitchDeg_ * kGradosARadianes;

    const double cy = std::cos(yaw);
    const double sy = std::sin(yaw);
    const double cp = std::cos(pitch);
    const double sp = std::sin(pitch);

    // 1. Rotación alrededor del eje Z (yaw) en el plano XY
    const double x1 = punto.x * cy - punto.y * sy;
    const double y1 = punto.x * sy + punto.y * cy;
    const double z1 = punto.z;

    // 2. Rotación de inclinación (pitch) sobre el eje horizontal de vista
    const double xRot = x1;
    const double yRot = y1 * cp - z1 * sp;
    const double zRot = y1 * sp + z1 * cp;

    return {xRot, yRot, zRot};
}

PuntoProyectado3D View3DProjection::proyectarPunto(const Vector3D& punto) const {
    const Vector3D rot = rotarPunto(punto);
    const double escala = escalaEfectiva();

    // En pantalla Qt, +X va a la derecha y +Y va hacia abajo,
    // mientras que la coordenada vertical rotada (zRot) crece hacia arriba.
    const double px = centroPx_.x() + rot.x * escala;
    const double py = centroPx_.y() - rot.z * escala;

    return {QPointF(px, py), rot.y};
}

void View3DProjection::proyectarVectorDesde(const Vector3D& origen3D,
                                            const Vector3D& vector3D,
                                            double escalaVector,
                                            QPointF& inicioPx,
                                            QPointF& finPx,
                                            double& profundidadMedia) const {
    const Vector3D fin3D = origen3D + vector3D * escalaVector;

    const PuntoProyectado3D pIni = proyectarPunto(origen3D);
    const PuntoProyectado3D pFin = proyectarPunto(fin3D);

    inicioPx = pIni.pantallaPx;
    finPx = pFin.pantallaPx;
    profundidadMedia = 0.5 * (pIni.profundidad + pFin.profundidad);
}