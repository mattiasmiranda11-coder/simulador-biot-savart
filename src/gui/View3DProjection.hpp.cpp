#pragma once

#include <QPointF>
#include "fisica/Vector3D.hpp"

struct PuntoProyectado3D {
    QPointF pantallaPx{0.0, 0.0};
    double profundidad = 0.0; // Mayor o menor según convención; útil para ordenar por profundidad
};

class View3DProjection {
public:
    View3DProjection();

    // Restablece a una vista isométrica clásica y zoom unitario
    void restablecerIsometrica();

    // Ajustes absolutos o incrementales de rotación (en grados) y zoom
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

    // Rota un Vector3D en R3 según yaw (eje Z) y pitch (eje X/horizontal)
    Vector3D rotarPunto(const Vector3D& punto) const;

    // Proyecta un punto 3D (en metros) a coordenadas de pantalla (en píxeles)
    PuntoProyectado3D proyectarPunto(const Vector3D& punto) const;

    // Proyecta un vector 3D (como un segmento dl o un vector de campo B) anclado en un origen 3D:
    // devuelve el punto de inicio y fin en píxeles de pantalla.
    void proyectarVectorDesde(const Vector3D& origen3D,
                              const Vector3D& vector3D,
                              double escalaVector,
                              QPointF& inicioPx,
                              QPointF& finPx,
                              double& profundidadMedia) const;

private:
    double yawDeg_ = 45.0;       // Rotación azimutal (grados)
    double pitchDeg_ = 35.264;   // Inclinación (~35.264° corresponde a isométrica clásica)
    double zoom_ = 1.0;          // Factor de zoom (> 0)
    double escalaBase_ = 120.0;  // Píxeles por metro base
    QPointF centroPx_{400.0, 300.0};
};