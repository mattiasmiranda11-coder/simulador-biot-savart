#pragma once

#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>
#include <optional>
#include <utility>
#include <vector>

#include "ArrowRenderer.hpp"
#include "geometria/Segmento.hpp"
#include "geometria/fisica/Vector3D.hpp"

enum class PlanoObservacion {
    XY,
    XZ,
    YZ
};

struct MuestraCampo2D {
    Vector3D posicion;
    std::optional<Vector3D> campo;
};

class CanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit CanvasWidget(QWidget* parent = nullptr);

    void setPlanoObservacion(PlanoObservacion plano);
    PlanoObservacion planoObservacion() const { return plano_; }

    void setLimitesFisicos(double minU, double maxU, double minV, double maxV);

    void setSegmentosConductor(const std::vector<Segmento>& segmentos, double corriente);
    void setMuestrasCampo(const std::vector<MuestraCampo2D>& muestras);
    void setMostrarCampoInterno(bool mostrar);
    void limpiarEscena();

    QPointF mundoAPantalla(double u, double v) const;
    std::pair<double, double> pantallaAMundo(const QPointF& px) const;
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
    void dibujarCampo2D(QPainter& painter) const;

    PlanoObservacion plano_ = PlanoObservacion::XY;

    double minU_ = -1.0;
    double maxU_ =  1.0;
    double minV_ = -1.0;
    double maxV_ =  1.0;

    int margenPx_ = 48;
    double escala_ = 100.0;
    QPointF origenPx_{0.0, 0.0};

    double corriente_ = 0.0;
    bool mostrarCampoInterno_ = true;
    std::vector<Segmento> segmentos_;
    std::vector<MuestraCampo2D> muestras_;
    ArrowRenderer arrowRenderer_;
};
