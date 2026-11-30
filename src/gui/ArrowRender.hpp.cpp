#pragma once

#include <QColor>
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <utility>

#include "fisica/Vector3D.hpp"

enum class PlanoFlecha {
    XY,
    XZ,
    YZ
};

struct EstiloFlecha {
    double longitudBasePx = 22.0;    // Longitud visual de referencia en píxeles
    double longitudMinPx  = 8.0;     // Longitud mínima para flechas visibles
    double longitudMaxPx  = 42.0;    // Longitud máxima para no saturar el gráfico
    double anchoCabezaPx  = 6.5;     // Ancho de la punta de flecha
    double altoCabezaPx   = 8.0;     // Largo de la punta de flecha
    double grosorTrazoPx  = 2.0;     // Grosor de línea de la flecha
    double umbralNormalRelativo = 0.25; // Si |B_normal| / |B_total| supera este umbral, marca normal
};

class ArrowRenderer {
public:
    explicit ArrowRenderer(const EstiloFlecha& estilo = EstiloFlecha{});

    void setEstilo(const EstiloFlecha& estilo) { estilo_ = estilo; }
    const EstiloFlecha& estilo() const { return estilo_; }

    // Extrae (Bu, Bv, Bnormal) según el plano observado:
    // XY -> u=x, v=y, normal=z
    // XZ -> u=x, v=z, normal=y
    // YZ -> u=y, v=z, normal=x
    static void descomponerEnPlano(PlanoFlecha plano, const Vector3D& campo,
                                   double& bu, double& bv, double& bNormal);

    // Mapeo de magnitud de campo [T] a color (escala perceptual azul -> cian -> verde -> amarillo -> rojo)
    static QColor colorPorMagnitud(double magnitud, double minMag, double maxMag);

    // Dibuja una flecha 2D en coordenadas de pantalla (origenPx) con ángulo calculado vía std::atan2(dvPantalla, duPantalla).
    // Si hay componente normal relevante respecto al plano, dibuja símbolo entrante (x/cruz) o saliente (punto).
    void dibujarFlecha(QPainter& painter,
                       const QPointF& origenPx,
                       PlanoFlecha plano,
                       const Vector3D& campo,
                       double minMag,
                       double maxMag) const;

    // Dibuja una leyenda de magnitud del campo magnético [T] dentro de rectLeyenda
    void dibujarLeyenda(QPainter& painter,
                        const QRectF& rectLeyenda,
                        double minMag,
                        double maxMag) const;

private:
    void dibujarSimboloNormal(QPainter& painter,
                              const QPointF& centroPx,
                              bool saliente,
                              const QColor& color) const;

    EstiloFlecha estilo_;
};