#pragma once

#include <QMouseEvent>
#include <QPoint>
#include <QPointF>
#include <QPushButton>
#include <QWheelEvent>
#include <QWidget>
#include <vector>

#include "ArrowRenderer.hpp"
#include "CanvasWidget.hpp"
#include "View3DProjection.hpp"
#include "geometria/Segmento.hpp"
#include "geometria/fisica/Vector3D.hpp"

class View3DWidget : public QWidget {
    Q_OBJECT

public:
    explicit View3DWidget(QWidget* parent = nullptr);

    void setDatosSimulacion(const std::vector<Segmento>& segmentos,
                            double corriente,
                            double limiteEscena,
                            const std::vector<MuestraCampo2D>& muestras);
    void limpiarEscena();

    View3DProjection& proyeccion() { return proyeccion_; }
    const View3DProjection& proyeccion() const { return proyeccion_; }

public slots:
    void restablecerVista();
    void acercar();
    void alejar();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    struct FlechaProyectada3D {
        QPointF inicioPx;
        QPointF finPx;
        double magnitud = 0.0;
        double profundidad = 0.0;
    };

    struct SegmentoProyectado3D {
        QPointF inicioPx;
        QPointF finPx;
        double profundidad = 0.0;
    };

    void dibujarFlechaPantalla(QPainter& painter,
                               const QPointF& inicioPx,
                               const QPointF& finPx,
                               const QColor& color) const;

    View3DProjection proyeccion_;
    double corriente_ = 0.0;
    double limiteEscena_ = 1.0;
    std::vector<Segmento> segmentos_;
    std::vector<MuestraCampo2D> muestras_;

    bool arrastrando_ = false;
    QPoint ultimoMousePx_;
    QPushButton* btnReset_ = nullptr;
};
