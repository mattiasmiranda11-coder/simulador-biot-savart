#ifndef VENTANA_PRINCIPAL_HPP
#define VENTANA_PRINCIPAL_HPP

#include <QMainWindow>

#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

class ControlPanel;
class PointInspectorWidget;
class CanvasWidget;
class View3DWidget;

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
    ControlPanel *panelControl_;
    PointInspectorWidget *inspector_;
    CanvasWidget *canvas2D_;
    View3DWidget *vista3D_;
};

#endif // VENTANA_PRINCIPAL_HPP
