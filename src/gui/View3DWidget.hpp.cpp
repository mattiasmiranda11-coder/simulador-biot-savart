#pragma once

#include <QMouseEvent>
#include <QPoint>
#include <QPointF>
#include <QPushButton>
#include <QWheelEvent>
#include <QWidget>
#include <vector>

#include "ArrowRenderer.hpp"
#include "View3DProjection.hpp"
#include "fisica/Vector3D.hpp"
#include "geometria/Segmento.hpp"
#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

class View3DWidget : public QWidget {
    Q_OBJECT

public:
    explicit View3DWidget(QWidget *parent = nullptr);

    void setDatos(const ParametrosSimulacion &parametros,
                  const std::vector<PuntoCampo> &malla,
                  const std::vector<Segmento> &segmentos);
    void limpiarEscena();

    View3DProjection &proyeccion() { return proyeccion_; }
    const View3DProjection &proyeccion() const { return proyeccion_; }

public slots:
    void restablecerVista();
    void acercar();
    void alejar();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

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

    void dibujarFlechaPantalla(QPainter &painter,
                               const QPointF &inicioPx,
                               const QPointF &finPx,
                               const QColor &color) const;

    View3DProjection proyeccion_;
    ParametrosSimulacion parametros_;
    std::vector<PuntoCampo> malla_;
    std::vector<Segmento> segmentos_;

    bool arrastrando_ = false;
    QPoint ultimoMousePx_;
    QPushButton *btnReset_ = nullptr;
};