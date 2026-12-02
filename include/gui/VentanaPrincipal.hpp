#ifndef VENTANA_PRINCIPAL_HPP
#define VENTANA_PRINCIPAL_HPP

#include <QMainWindow>
#include "logica/EscenaCampo.hpp"

class ControlPanel;
class PointInspectorWidget;
class CanvasProvisional;

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT

public:
    explicit VentanaPrincipal(QWidget *parent = nullptr);

private slots:
    void onCalcularSolicitado();
    void onPuntoConsultado(double x, double y, double z);
    void onPuntoSeleccionadoEnMapa(double x, double y, double z);

private:
    void configurarInterfaz();
    void conectarSenales();

    EscenaCampo escena_;
    ControlPanel *panelControl_;
    PointInspectorWidget *inspector_;
    CanvasProvisional *canvas_;
};

#endif // VENTANA_PRINCIPAL_HPP
