#include "gui/VentanaPrincipal.hpp"

#include <QFileDialog>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QStatusBar>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>
#include <string>

#include "CanvasIntegrado.hpp"
#include "gui/CanvasProvisional.hpp"
#include "gui/ControlPanel.hpp"
#include "gui/PointInspectorWidget.hpp"

namespace {
QString txt(const char *s) {
    return QString::fromUtf8(s);
}
}  // namespace

VentanaPrincipal::VentanaPrincipal(QWidget *parent)
    : QMainWindow(parent), parametros(parametrosEjemplo(CABLE_RECTO)) {
    panel = new ControlPanel(this);
    inspector = new PointInspectorWidget(this);

    // Dos vistas del mismo resultado: el canvas de Tomas (con sus flechas) y una vista alternativa.
    canvasTomas = new CanvasIntegrado(this);
    canvasProvisional = new CanvasProvisional(this);
    pestanas = new QTabWidget(this);
    pestanas->addTab(canvasTomas, txt("Canvas 2D"));
    pestanas->addTab(canvasProvisional, txt("Vista alternativa"));
    QPushButton *exportarBoton = new QPushButton(txt("Exportar imagen (PNG)"), this);

    QVBoxLayout *columnaDerecha = new QVBoxLayout();
    columnaDerecha->addWidget(pestanas, 1);
    columnaDerecha->addWidget(exportarBoton);

    // Columna izquierda dentro de un area de scroll: si la pantalla es baja, se desplaza
    // en vez de aplastar los controles.
    QWidget *contenidoIzquierdo = new QWidget(this);
    QVBoxLayout *columnaIzquierda = new QVBoxLayout(contenidoIzquierdo);
    columnaIzquierda->addWidget(panel);
    columnaIzquierda->addWidget(inspector);
    columnaIzquierda->addStretch();

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidget(contenidoIzquierdo);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumWidth(460);

    QHBoxLayout *principal = new QHBoxLayout();
    principal->addWidget(scroll);
    principal->addLayout(columnaDerecha, 1);

    QWidget *central = new QWidget(this);
    central->setLayout(principal);
    setCentralWidget(central);

    QObject::connect(panel, SIGNAL(calcularSolicitado(ParametrosSimulacion)), this,
                     SLOT(ejecutarSimulacion(ParametrosSimulacion)));
    QObject::connect(panel, SIGNAL(calcularSolicitado(ParametrosSimulacion)), inspector,
                     SLOT(setParametros(ParametrosSimulacion)));

    QObject::connect(exportarBoton, SIGNAL(clicked()), this, SLOT(exportarPNG()));
    QObject::connect(panel, SIGNAL(parametrosModificados()), inspector,
                     SLOT(parametrosDesactualizados()));

    statusBar()->showMessage(txt("Elija una geometría y presione Calcular"));
}

const std::vector<PuntoCampo> &VentanaPrincipal::malla() const {
    return mallaActual;
}

ParametrosSimulacion VentanaPrincipal::ultimosParametros() const {
    return parametros;
}

void VentanaPrincipal::ejecutarSimulacion(ParametrosSimulacion nuevos) {
    std::string mensaje;
    std::vector<PuntoCampo> resultado;
    if (!calculador.calcularMalla(nuevos, resultado, mensaje)) {
        QMessageBox::warning(this, txt("No se pudo calcular"), QString::fromStdString(mensaje));
        statusBar()->showMessage(txt("Error al calcular"));
        return;
    }

    parametros = nuevos;
    mallaActual = resultado;
    canvasTomas->setDatos(parametros, mallaActual, calculador.generarSegmentos(parametros));
    canvasProvisional->setDatos(parametros, mallaActual);

    int validos = 0;
    for (size_t i = 0; i < mallaActual.size(); i++) {
        if (mallaActual[i].valido) {
            validos++;
        }
    }
    statusBar()->showMessage(txt("Malla calculada: ") + QString::number(validos) + txt(" de ") +
                             QString::number(static_cast<int>(mallaActual.size())) +
                             txt(" puntos válidos"));
    emit resultadosListos();
}

void VentanaPrincipal::exportarPNG() {
    QString ruta = QFileDialog::getSaveFileName(this, txt("Guardar imagen"),
                                                txt("campo_magnetico.png"),
                                                txt("Imágenes PNG (*.png)"));
    if (ruta.isEmpty()) {
        return;
    }
    if (!ruta.endsWith(QString(".png"), Qt::CaseInsensitive)) {
        ruta += QString(".png");
    }

    QPixmap imagen = pestanas->currentWidget()->grab();
    if (!imagen.save(ruta)) {
        QMessageBox::warning(this, txt("No se pudo guardar"), txt("No se pudo escribir el archivo."));
        return;
    }
    statusBar()->showMessage(txt("Imagen guardada: ") + ruta);
}
