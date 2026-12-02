#pragma once

#include <QColor>
#include <QPainter>
#include <QPointF>
#include <QRectF>

#include "geometria/fisica/Vector3D.hpp"

enum class PlanoFlecha {
    XY,
    XZ,
    YZ
};

struct EstiloFlecha {
    double longitudBasePx = 22.0;
    double longitudMinPx  = 8.0;
    double longitudMaxPx  = 42.0;
    double anchoCabezaPx  = 6.5;
    double altoCabezaPx   = 8.0;
    double grosorTrazoPx  = 2.0;
    double umbralNormalRelativo = 0.25;
};

class ArrowRenderer {
public:
    explicit ArrowRenderer(const EstiloFlecha& estilo = EstiloFlecha{});

    void setEstilo(const EstiloFlecha& estilo) { estilo_ = estilo; }
    const EstiloFlecha& estilo() const { return estilo_; }

    static void descomponerEnPlano(PlanoFlecha plano, const Vector3D& campo,
                                   double& bu, double& bv, double& bNormal);

    static QColor colorPorMagnitud(double magnitud, double minMag, double maxMag);

    void dibujarFlecha(QPainter& painter,
                       const QPointF& origenPx,
                       PlanoFlecha plano,
                       const Vector3D& campo,
                       double minMag,
                       double maxMag) const;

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
