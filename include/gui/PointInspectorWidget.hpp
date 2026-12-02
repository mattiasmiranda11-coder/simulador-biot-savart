#ifndef POINTINSPECTORWIDGET_HPP
#define POINTINSPECTORWIDGET_HPP

#include <QWidget>

#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

class QDoubleSpinBox;
class QPushButton;
class QLabel;

// T3.2.2 - Inspector de puntos: el usuario ingresa (x, y, z) y ve B (RF7),
// y puede comparar con la formula analitica de la espira (RF11).
class PointInspectorWidget : public QWidget {
    Q_OBJECT

   public:
    explicit PointInspectorWidget(QWidget *parent = nullptr);

   public slots:
    // Se llama cuando el usuario presiona Calcular en el panel de control.
    void setParametros(ParametrosSimulacion parametros);
    // Se llama cuando el usuario cambia los parametros sin presionar Calcular.
    void parametrosDesactualizados();

   private slots:
    void inspeccionar();
    void coordenadaModificada();
    void compararConFormula();

   private:
    void limpiarResultados();

    QDoubleSpinBox *xSpin;
    QDoubleSpinBox *ySpin;
    QDoubleSpinBox *zSpin;
    QPushButton *inspeccionarButton;
    QPushButton *compararButton;
    QLabel *bxLabel;
    QLabel *byLabel;
    QLabel *bzLabel;
    QLabel *magnitudLabel;
    QLabel *estadoLabel;
    QLabel *analiticoLabel;
    QLabel *numericoLabel;
    QLabel *diferenciaLabel;
    QLabel *estadoComparacionLabel;

    CalculadorCampo calculador;
    ParametrosSimulacion parametros;
    bool hayParametros;
};

#endif
