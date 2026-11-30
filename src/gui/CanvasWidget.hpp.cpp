#pragma once

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>
#include <optional>
#include <utility>
#include <vector>

// Ajustar rutas de include según la estructura final de include/ y src/ del repo
#include "fisica/Vector3D.hpp"
#include "geometria/Segmento.hpp"

enum class PlanoObservacion {
    XY,
    XZ,
    YZ
};

struct MuestraCampo2D {
    Vector3D posicion;                  // Punto físico (x, y, z) en metros
    std::optional<Vector3D> campo;      // std::nullopt si fue excluido por proximidad al conductor
};

class CanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit CanvasWidget(QWidget* parent = nullptr);

    void setPlanoObservacion(PlanoObservacion plano);
    PlanoObservacion planoObservacion() const { return plano_; }

    // Límites físicos en metros para los dos ejes del plano activo:
    // XY -> (minX, maxX, minY, maxY)
    // XZ -> (minX, maxX, minZ, maxZ)
    // YZ -> (minY, maxY, minZ, maxZ)
    void setLimitesFisicos(double minU, double maxU, double minV, double maxV);

    void setSegmentosConductor(const std::vector<Segmento>& segmentos, double corriente);
    void setMuestrasCampo(const std::vector<MuestraCampo2D>& muestras);
    void limpiarEscena();

    // Transformaciones de coordenadas:
    // "u" = eje horizontal del plano, "v" = eje vertical del plano (en metros)
    QPointF mundoAPantalla(double u, double v) const;
    std::pair<double, double> pantallaAMundo(const QPointF& px) const;

    // Extrae las coordenadas (u, v) del plano activo desde un Vector3D
    std::pair<double, double> proyectarAlPlano(const Vector3D& p) const;

    double escalaPixelesPorMetro() const { return escala_; }
    QRectF areaDibujo() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void recalcularTransformacion();
    void dibujarFondoYEjes(QPainter& painter) const;
    void dibujarConductor2D(QPainter& painter) const;

    PlanoObservacion plano_ = PlanoObservacion::XY;

    double minU_ = -1.0;
    double maxU_ =  1.0;
    double minV_ = -1.0;
    double maxV_ =  1.0;

    int margenPx_ = 48;
    double escala_ = 100.0;      // píxeles por metro (escala uniforme)
    QPointF origenPx_{0.0, 0.0}; // posición en píxeles del origen físico (u=0, v=0)

    double corriente_ = 0.0;
    std::vector<Segmento> segmentos_;
    std::vector<MuestraCampo2D> muestras_;
};