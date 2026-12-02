#pragma once

#include <QPointF>
#include "geometria/fisica/Vector3D.hpp"

struct PuntoProyectado3D {
    QPointF pantallaPx{0.0, 0.0};
    double profundidad = 0.0;
};

class View3DProjection {
public:
    View3DProjection();

    void restablecerIsometrica();

    void setRotacionGrados(double yawDeg, double pitchDeg);
    void rotarGrados(double deltaYawDeg, double deltaPitchDeg);

    void setZoom(double zoom);
    void ajustarZoom(double factor);

    void setCentroPantalla(const QPointF& centroPx);
    void setEscalaBase(double pixelesPorMetro);

    double yawGrados() const { return yawDeg_; }
    double pitchGrados() const { return pitchDeg_; }
    double zoom() const { return zoom_; }
    double escalaEfectiva() const { return escalaBase_ * zoom_; }
    QPointF centroPantalla() const { return centroPx_; }

    Vector3D rotarPunto(const Vector3D& punto) const;
    PuntoProyectado3D proyectarPunto(const Vector3D& punto) const;

    void proyectarVectorDesde(const Vector3D& origen3D,
                              const Vector3D& vector3D,
                              double escalaVector,
                              QPointF& inicioPx,
                              QPointF& finPx,
                              double& profundidadMedia) const;

private:
    double yawDeg_ = 45.0;
    double pitchDeg_ = 35.26438968;
    double zoom_ = 1.0;
    double escalaBase_ = 120.0;
    QPointF centroPx_{400.0, 300.0};
};
