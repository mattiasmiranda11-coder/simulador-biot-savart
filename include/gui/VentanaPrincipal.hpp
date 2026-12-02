#ifndef VENTANA_PRINCIPAL_HPP
#define VENTANA_PRINCIPAL_HPP

#include <QMainWindow>
#include <vector>

#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

class ControlPanel;
class PointInspectorWidget;
class CanvasProvisional;

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT

public:
    explicit VentanaPrincipal(QWidget *parent = nullptr);

private slots:
    void onCalcularSolicitado(ParametrosSimulacion parametros);
    void onParametrosModificados();

private:
    void configurarInterfaz();
    void conectarSenales();

    CalculadorCampo calculador_;
    ParametrosSimulacion parametrosActuales_;
    std::vector<PuntoCampo> mallaActual_;
    ControlPanel *panelControl_;
    PointInspectorWidget *inspector_;
    CanvasProvisional *canvas_;
};

#endif // VENTANA_PRINCIPAL_HPP
