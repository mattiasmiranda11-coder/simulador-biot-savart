#include "gui/VentanaPrincipal.hpp"
#include "gui/ControlPanel.hpp"
#include "gui/PointInspectorWidget.hpp"
#include "gui/CanvasProvisional.hpp"

#include <QHBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QWidget>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

VentanaPrincipal::VentanaPrincipal(QWidget *parent)
    : QMainWindow(parent),
      parametrosActuales_(parametrosEjemplo(CABLE_RECTO)),
      panelControl_(nullptr),
      inspector_(nullptr),
      canvas_(nullptr) {
    configurarInterfaz();
    conectarSenales();
    setWindowTitle("MagneSim - Simulador de Campo Magnético (Biot-Savart)");
    resize(1100, 720);
    onCalcularSolicitado(panelControl_->parametrosActuales());
}

void VentanaPrincipal::configurarInterfaz() {
    auto *contenedorCentral = new QWidget(this);
    auto *layoutPrincipal = new QHBoxLayout(contenedorCentral);
    layoutPrincipal->setContentsMargins(8, 8, 8, 8);
    layoutPrincipal->setSpacing(8);

    auto *panelIzquierdo = new QWidget(contenedorCentral);
    panelIzquierdo->setMaximumWidth(360);
    auto *layoutIzquierdo = new QVBoxLayout(panelIzquierdo);
    layoutIzquierdo->setContentsMargins(0, 0, 0, 0);
    layoutIzquierdo->setSpacing(8);

    panelControl_ = new ControlPanel(panelIzquierdo);
    inspector_ = new PointInspectorWidget(panelIzquierdo);

    layoutIzquierdo->addWidget(panelControl_);
    layoutIzquierdo->addWidget(inspector_);
    layoutIzquierdo->addStretch();

    canvas_ = new CanvasProvisional(contenedorCentral);

    auto *splitter = new QSplitter(Qt::Horizontal, contenedorCentral);
    splitter->addWidget(panelIzquierdo);
    splitter->addWidget(canvas_);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    layoutPrincipal->addWidget(splitter);
    setCentralWidget(contenedorCentral);

    statusBar()->showMessage("Listo");
}

void VentanaPrincipal::conectarSenales() {
    connect(panelControl_, &ControlPanel::calcularSolicitado,
            this, &VentanaPrincipal::onCalcularSolicitado);

    connect(panelControl_, &ControlPanel::parametrosModificados,
            this, &VentanaPrincipal::onParametrosModificados);
}

void VentanaPrincipal::onCalcularSolicitado(ParametrosSimulacion parametros) {
    std::vector<PuntoCampo> nuevaMalla;
    std::string mensaje;
    if (!calculador_.calcularMalla(parametros, nuevaMalla, mensaje)) {
        statusBar()->showMessage(QString::fromStdString("Error: " + mensaje));
        return;
    }

    parametrosActuales_ = parametros;
    mallaActual_ = std::move(nuevaMalla);
    canvas_->setDatos(parametrosActuales_, mallaActual_);
    inspector_->setParametros(parametrosActuales_);
    panelControl_->marcarCalculado();

    const auto puntosValidos = std::count_if(mallaActual_.begin(), mallaActual_.end(),
                                             [](const PuntoCampo &punto) { return punto.valido; });

    statusBar()->showMessage(
        QString("Simulación actualizada: %1/%2 puntos válidos")
            .arg(static_cast<qulonglong>(puntosValidos))
            .arg(static_cast<qulonglong>(mallaActual_.size())));
}

void VentanaPrincipal::onParametrosModificados() {
    inspector_->parametrosDesactualizados();
    statusBar()->showMessage("Parámetros modificados: presione Calcular");
}
