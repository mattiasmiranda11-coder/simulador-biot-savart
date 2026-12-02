#include "gui/VentanaPrincipal.hpp"

#include "CanvasWidget.hpp"
#include "View3DWidget.hpp"
#include "gui/ControlPanel.hpp"
#include "gui/PointInspectorWidget.hpp"

#include <QHBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <exception>
#include <string>
#include <utility>
#include <vector>

namespace {
PlanoObservacion planoDeObservacion(PlanoSimulacion plano) {
    switch (plano) {
        case PLANO_XY:
            return PlanoObservacion::XY;
        case PLANO_XZ:
            return PlanoObservacion::XZ;
        case PLANO_YZ:
            return PlanoObservacion::YZ;
    }
    return PlanoObservacion::XY;
}
}  // namespace

VentanaPrincipal::VentanaPrincipal(QWidget *parent)
    : QMainWindow(parent),
      panelControl_(nullptr),
      inspector_(nullptr),
      canvas2D_(nullptr),
      vista3D_(nullptr) {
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

    auto *pestanasVista = new QTabWidget(contenedorCentral);
    canvas2D_ = new CanvasWidget(pestanasVista);
    vista3D_ = new View3DWidget(pestanasVista);
    pestanasVista->addTab(canvas2D_, "Campo 2D");
    pestanasVista->addTab(vista3D_, "Vista 3D");

    auto *splitter = new QSplitter(Qt::Horizontal, contenedorCentral);
    splitter->addWidget(panelIzquierdo);
    splitter->addWidget(pestanasVista);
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
    std::vector<PuntoCampo> malla;
    std::string mensaje;
    if (!calculador_.calcularMalla(parametros, malla, mensaje)) {
        statusBar()->showMessage(QString::fromStdString("Error: " + mensaje));
        return;
    }

    std::vector<Segmento> segmentos;
    try {
        segmentos = calculador_.generarSegmentos(parametros);
    } catch (const std::exception &error) {
        statusBar()->showMessage(QString::fromStdString(
            "Error generando conductor: " + std::string(error.what())));
        return;
    }

    std::vector<MuestraCampo2D> muestras;
    muestras.reserve(malla.size());
    for (const PuntoCampo &punto : malla) {
        MuestraCampo2D muestra;
        muestra.posicion = punto.posicion;
        if (punto.valido) {
            muestra.campo = punto.campo;
        }
        muestras.push_back(std::move(muestra));
    }

    const double limite = parametros.limite;
    canvas2D_->setPlanoObservacion(planoDeObservacion(parametros.plano));
    canvas2D_->setLimitesFisicos(-limite, limite, -limite, limite);
    canvas2D_->setSegmentosConductor(segmentos, parametros.corriente);
    canvas2D_->setMuestrasCampo(muestras);
    vista3D_->setDatosSimulacion(segmentos, parametros.corriente, limite, muestras);
    inspector_->setParametros(parametros);
    panelControl_->marcarCalculado();

    const auto puntosValidos = std::count_if(
        malla.begin(), malla.end(), [](const PuntoCampo &punto) { return punto.valido; });
    statusBar()->showMessage(
        QString("Simulación actualizada: %1/%2 puntos válidos")
            .arg(static_cast<qulonglong>(puntosValidos))
            .arg(static_cast<qulonglong>(malla.size())));
}

void VentanaPrincipal::onParametrosModificados() {
    inspector_->parametrosDesactualizados();
    statusBar()->showMessage("Parámetros modificados: presione Calcular");
}
