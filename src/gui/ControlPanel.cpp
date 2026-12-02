#include "gui/ControlPanel.hpp"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QString>
#include <QVBoxLayout>
#include <string>
#include <vector>

#include "logica/ValidadorParametros.hpp"

namespace {
QString txt(const char *s) {
    return QString::fromUtf8(s);
}
}  // namespace

ControlPanel::ControlPanel(QWidget *parent) : QWidget(parent), cargando(false) {
    geometriaCombo = new QComboBox(this);
    geometriaCombo->addItem(txt("Conductor recto"));
    geometriaCombo->addItem(txt("Espira circular"));
    geometriaCombo->addItem(txt("Bobina"));

    corrienteSpin = new QDoubleSpinBox(this);
    corrienteSpin->setRange(-10000.0, 10000.0);
    corrienteSpin->setDecimals(2);
    corrienteSpin->setSingleStep(0.5);
    corrienteSpin->setSuffix(txt(" A"));

    longitudSpin = new QDoubleSpinBox(this);
    longitudSpin->setRange(0.005, 1000.0);
    longitudSpin->setDecimals(3);
    longitudSpin->setSingleStep(0.1);
    longitudSpin->setSuffix(txt(" m"));

    radioSpin = new QDoubleSpinBox(this);
    radioSpin->setRange(0.005, 1000.0);
    radioSpin->setDecimals(3);
    radioSpin->setSingleStep(0.01);
    radioSpin->setSuffix(txt(" m"));

    vueltasSpin = new QSpinBox(this);
    vueltasSpin->setRange(1, 1000);

    planoCombo = new QComboBox(this);
    planoCombo->addItem(txt("Plano XY (z = 0)"));
    planoCombo->addItem(txt("Plano XZ (y = 0)"));
    planoCombo->addItem(txt("Plano YZ (x = 0)"));

    limiteSpin = new QDoubleSpinBox(this);
    limiteSpin->setRange(0.005, 1000.0);
    limiteSpin->setDecimals(3);
    limiteSpin->setSingleStep(0.1);
    limiteSpin->setSuffix(txt(" m"));

    longitudLabel = new QLabel(txt("Longitud:"), this);
    radioLabel = new QLabel(txt("Radio:"), this);
    vueltasLabel = new QLabel(txt("Vueltas:"), this);

    avisoLabel = new QLabel(this);
    calcularButton = new QPushButton(txt("Calcular"), this);
    restablecerButton = new QPushButton(txt("Restablecer ejemplo"), this);

    QGridLayout *grid = new QGridLayout();
    grid->addWidget(new QLabel(txt("Geometría:"), this), 0, 0);
    grid->addWidget(geometriaCombo, 0, 1);
    grid->addWidget(new QLabel(txt("Corriente:"), this), 1, 0);
    grid->addWidget(corrienteSpin, 1, 1);
    grid->addWidget(longitudLabel, 2, 0);
    grid->addWidget(longitudSpin, 2, 1);
    grid->addWidget(radioLabel, 3, 0);
    grid->addWidget(radioSpin, 3, 1);
    grid->addWidget(vueltasLabel, 4, 0);
    grid->addWidget(vueltasSpin, 4, 1);
    grid->addWidget(new QLabel(txt("Plano de observación:"), this), 5, 0);
    grid->addWidget(planoCombo, 5, 1);
    grid->addWidget(new QLabel(txt("Límite del plano (±):"), this), 6, 0);
    grid->addWidget(limiteSpin, 6, 1);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->addLayout(grid);
    principal->addWidget(avisoLabel);
    principal->addWidget(calcularButton);
    principal->addWidget(restablecerButton);

    QObject::connect(geometriaCombo, SIGNAL(currentIndexChanged(int)), this,
                     SLOT(cambioGeometria(int)));
    QObject::connect(corrienteSpin, SIGNAL(valueChanged(double)), this, SLOT(parametroModificado()));
    QObject::connect(longitudSpin, SIGNAL(valueChanged(double)), this, SLOT(parametroModificado()));
    QObject::connect(radioSpin, SIGNAL(valueChanged(double)), this, SLOT(parametroModificado()));
    QObject::connect(vueltasSpin, SIGNAL(valueChanged(int)), this, SLOT(parametroModificado()));
    QObject::connect(planoCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(parametroModificado()));
    QObject::connect(limiteSpin, SIGNAL(valueChanged(double)), this, SLOT(parametroModificado()));
    QObject::connect(calcularButton, SIGNAL(clicked()), this, SLOT(botonCalcularPresionado()));
    QObject::connect(restablecerButton, SIGNAL(clicked()), this, SLOT(restablecerEjemplo()));

    cargarValores(parametrosEjemplo(CABLE_RECTO));
    actualizarCamposVisibles();
    mostrarAvisoRecalcular(true);
}

ParametrosSimulacion ControlPanel::parametrosActuales() const {
    ParametrosSimulacion p =
        parametrosEjemplo(static_cast<TipoConductor>(geometriaCombo->currentIndex()));
    p.corriente = corrienteSpin->value();
    p.longitud = longitudSpin->value();
    p.radio = radioSpin->value();
    p.numeroVueltas = vueltasSpin->value();
    p.plano = static_cast<PlanoSimulacion>(planoCombo->currentIndex());
    p.limite = limiteSpin->value();
    return p;
}

void ControlPanel::actualizarCamposVisibles() {
    int tipo = geometriaCombo->currentIndex();
    bool usaLongitud = (tipo == CABLE_RECTO || tipo == BOBINA);
    bool usaRadio = (tipo == ESPIRA_CIRCULAR || tipo == BOBINA);
    bool usaVueltas = (tipo == BOBINA);

    longitudLabel->setVisible(usaLongitud);
    longitudSpin->setVisible(usaLongitud);
    radioLabel->setVisible(usaRadio);
    radioSpin->setVisible(usaRadio);
    vueltasLabel->setVisible(usaVueltas);
    vueltasSpin->setVisible(usaVueltas);
}

// Carga valores en los campos sin que cuenten como "modificaciones del usuario".
void ControlPanel::cargarValores(const ParametrosSimulacion &p) {
    cargando = true;
    geometriaCombo->setCurrentIndex(static_cast<int>(p.tipo));
    corrienteSpin->setValue(p.corriente);
    longitudSpin->setValue(p.longitud);
    radioSpin->setValue(p.radio);
    vueltasSpin->setValue(p.numeroVueltas);
    planoCombo->setCurrentIndex(static_cast<int>(p.plano));
    limiteSpin->setValue(p.limite);
    cargando = false;
}

void ControlPanel::mostrarAvisoRecalcular(bool mostrar) {
    if (mostrar) {
        avisoLabel->setText(txt("Parámetros modificados: presione Calcular"));
    } else {
        avisoLabel->setText(txt("Resultados al día con los parámetros"));
    }
}

void ControlPanel::cambioGeometria(int indice) {
    if (cargando) {
        return;
    }
    cargarValores(parametrosEjemplo(static_cast<TipoConductor>(indice)));
    actualizarCamposVisibles();
    mostrarAvisoRecalcular(true);
    emit parametrosModificados();
}

void ControlPanel::parametroModificado() {
    if (cargando) {
        return;
    }
    mostrarAvisoRecalcular(true);
    emit parametrosModificados();
}

void ControlPanel::restablecerEjemplo() {
    TipoConductor tipo = static_cast<TipoConductor>(geometriaCombo->currentIndex());
    cargarValores(parametrosEjemplo(tipo));
    mostrarAvisoRecalcular(true);
    emit parametrosModificados();
}

void ControlPanel::marcarCalculado() {
    mostrarAvisoRecalcular(false);
}

void ControlPanel::botonCalcularPresionado() {
    ParametrosSimulacion p = parametrosActuales();

    ValidadorParametros validador;
    std::vector<std::string> errores = validador.validar(p);
    if (!errores.empty()) {
        std::string texto;
        for (size_t i = 0; i < errores.size(); i++) {
            texto += "- " + errores[i] + "\n";
        }
        QMessageBox::warning(this, txt("Parámetros inválidos"), QString::fromStdString(texto));
        return;
    }

    mostrarAvisoRecalcular(false);
    emit calcularSolicitado(p);
}
