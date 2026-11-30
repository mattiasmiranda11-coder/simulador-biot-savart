#ifndef VENTANAPRINCIPAL_HPP
#define VENTANAPRINCIPAL_HPP

#include <QMainWindow>
#include <vector>

#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

class CanvasIntegrado;
class CanvasProvisional;
class QTabWidget;
class ControlPanel;
class PointInspectorWidget;

// Ventana principal: panel de control e inspector a la izquierda; a la derecha, el canvas de Tomas
// (con flechas) y una vista alternativa propia.
class VentanaPrincipal : public QMainWindow {
    Q_OBJECT

   public:
    explicit VentanaPrincipal(QWidget *parent = nullptr);

    // Datos de la ultima simulacion, para el canvas (M3) y la exportacion CSV (M2).
    const std::vector<PuntoCampo> &malla() const;
    ParametrosSimulacion ultimosParametros() const;

   signals:
    // Se emite cuando la malla nueva esta lista.
    void resultadosListos();

   private slots:
    void ejecutarSimulacion(ParametrosSimulacion parametros);
    void exportarPNG();

   private:
    ControlPanel *panel;
    PointInspectorWidget *inspector;
    QTabWidget *pestanas;
    CanvasIntegrado *canvasTomas;         // canvas de Tomas + flechas (ArrowRenderer)
    CanvasProvisional *canvasProvisional; // vista alternativa propia

    CalculadorCampo calculador;
    ParametrosSimulacion parametros;
    std::vector<PuntoCampo> mallaActual;
};

#endif
