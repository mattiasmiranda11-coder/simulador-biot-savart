#ifndef CONTROLPANEL_HPP
#define CONTROLPANEL_HPP

#include <QWidget>

#include "logica/ParametrosSimulacion.hpp"

class QComboBox;
class QDoubleSpinBox;
class QSpinBox;
class QPushButton;
class QLabel;

// T3.2.1 - Panel de control: geometria, corriente, dimensiones, plano y boton Calcular.
class ControlPanel : public QWidget {
    Q_OBJECT

   public:
    explicit ControlPanel(QWidget *parent = nullptr);
    ParametrosSimulacion parametrosActuales() const;

   public slots:
    void restablecerEjemplo();
    void marcarCalculado();

   private slots:
    void cambioGeometria(int indice);
    void parametroModificado();
    void botonCalcularPresionado();

   signals:
    // Se emite cuando los parametros son validos y el usuario presiona Calcular.
    void calcularSolicitado(ParametrosSimulacion parametros);
    // Se emite cuando el usuario cambia algo despues del ultimo Calcular.
    void parametrosModificados();

   private:
    void actualizarCamposVisibles();
    void cargarValores(const ParametrosSimulacion &p);
    void mostrarAvisoRecalcular(bool mostrar);

    QComboBox *geometriaCombo;
    QDoubleSpinBox *corrienteSpin;
    QDoubleSpinBox *longitudSpin;
    QDoubleSpinBox *radioSpin;
    QSpinBox *vueltasSpin;
    QComboBox *planoCombo;
    QDoubleSpinBox *limiteSpin;
    QLabel *longitudLabel;
    QLabel *radioLabel;
    QLabel *vueltasLabel;
    QLabel *avisoLabel;
    QPushButton *calcularButton;
    QPushButton *restablecerButton;
    bool cargando;
};

#endif
