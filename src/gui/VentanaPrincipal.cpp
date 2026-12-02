#include "gui/VentanaPrincipal.hpp"
#include "gui/ControlPanel.hpp"
#include "gui/PointInspectorWidget.hpp"
#include "gui/CanvasProvisional.hpp"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QMessageBox>
#include <QWidget>

VentanaPrincipal::VentanaPrincipal(QWidget *parent)
    : QMainWindow(parent),
      panelControl_(nullptr),
      inspector_(nullptr),
      canvas_(nullptr) {
    configurarInterfaz();
    conectarSenales();
    setWindowTitle("MagneSim - Simulador de Campo Magnético (Biot-Savart)");
    resize(1100, 720);
    onCalcularSolicitado();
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

    connect(panelControl_, &ControlPanel::parametrosCambiados,
            this, &VentanaPrincipal::onCalcularSolicitado);

    connect(inspector_, &PointInspectorWidget::coordenadaConsultada,
            this, &VentanaPrincipal::onPuntoConsultado);

    connect(canvas_, &CanvasProvisional::puntoSeleccionado,
            this, &VentanaPrincipal::onPuntoSeleccionadoEnMapa);
}

void VentanaPrincipal::onCalcularSolicitado() {
    ParametrosSimulacion params = panelControl_->obtenerParametros();
    ResultadoCalculo res = escena_.recalcular(params);

    if (!res.exito) {
        statusBar()->showMessage(QString::fromStdString("Error: " + res.mensajeError));
        return;
    }

    canvas_->actualizarEscena(escena_);

    double x = inspector_->obtenerX();
    double y = inspector_->obtenerY();
    double z = inspector_->obtenerZ();
    onPuntoConsultado(x, y, z);

    statusBar()->showMessage(
        QString("Simulación actualizada: %1/%2 puntos válidos")
            .arg(escena_.puntosValidos())
            .arg(escena_.totalPuntos()));
}

void VentanaPrincipal::onPuntoConsultado(double x, double y, double z) {
    auto campo = escena_.evaluarPunto(x, y, z);
    if (campo.has_value()) {
        inspector_->mostrarCampo(campo->x, campo->y, campo->z);
    } else {
        inspector_->mostrarSingularidad();
    }
}

void VentanaPrincipal::onPuntoSeleccionadoEnMapa(double x, double y, double z) {
    inspector_->establecerCoordenadas(x, y, z);
    onPuntoConsultado(x, y, z);
}
