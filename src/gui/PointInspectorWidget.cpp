#include "gui/PointInspectorWidget.hpp"

#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <string>

namespace {
QString txt(const char *s) {
    return QString::fromUtf8(s);
}

QString enTesla(double valor) {
    return QString::number(valor, 'e', 4) + QString(" T");
}

QDoubleSpinBox *crearCoordenada(QWidget *padre) {
    QDoubleSpinBox *spin = new QDoubleSpinBox(padre);
    spin->setRange(-1000.0, 1000.0);
    spin->setDecimals(4);
    spin->setSingleStep(0.01);
    spin->setSuffix(QString(" m"));
    return spin;
}
}  // namespace

PointInspectorWidget::PointInspectorWidget(QWidget *parent)
    : QWidget(parent), parametros(parametrosEjemplo(CABLE_RECTO)), hayParametros(false) {
    xSpin = crearCoordenada(this);
    ySpin = crearCoordenada(this);
    zSpin = crearCoordenada(this);
    zSpin->setValue(0.05);  // punto de partida: sobre el origen, fuera del conductor

    inspeccionarButton = new QPushButton(txt("Inspeccionar"), this);
    compararButton = new QPushButton(txt("Comparar en el centro"), this);
    inspeccionarButton->setEnabled(false);
    compararButton->setEnabled(false);

    bxLabel = new QLabel(this);
    byLabel = new QLabel(this);
    bzLabel = new QLabel(this);
    magnitudLabel = new QLabel(this);
    estadoLabel = new QLabel(txt("Presione Calcular en el panel de control"), this);
    analiticoLabel = new QLabel(this);
    numericoLabel = new QLabel(this);
    diferenciaLabel = new QLabel(this);
    estadoComparacionLabel = new QLabel(this);

    QGroupBox *grupoPunto = new QGroupBox(txt("Inspector de puntos"), this);
    QGridLayout *gridPunto = new QGridLayout();
    gridPunto->addWidget(new QLabel(txt("x:"), this), 0, 0);
    gridPunto->addWidget(xSpin, 0, 1);
    gridPunto->addWidget(new QLabel(txt("y:"), this), 1, 0);
    gridPunto->addWidget(ySpin, 1, 1);
    gridPunto->addWidget(new QLabel(txt("z:"), this), 2, 0);
    gridPunto->addWidget(zSpin, 2, 1);
    gridPunto->addWidget(inspeccionarButton, 3, 0, 1, 2);
    gridPunto->addWidget(new QLabel(txt("Bx:"), this), 4, 0);
    gridPunto->addWidget(bxLabel, 4, 1);
    gridPunto->addWidget(new QLabel(txt("By:"), this), 5, 0);
    gridPunto->addWidget(byLabel, 5, 1);
    gridPunto->addWidget(new QLabel(txt("Bz:"), this), 6, 0);
    gridPunto->addWidget(bzLabel, 6, 1);
    gridPunto->addWidget(new QLabel(txt("|B|:"), this), 7, 0);
    gridPunto->addWidget(magnitudLabel, 7, 1);
    gridPunto->addWidget(estadoLabel, 8, 0, 1, 2);
    grupoPunto->setLayout(gridPunto);

    QGroupBox *grupoComparacion = new QGroupBox(txt("Comparación con la fórmula (espira)"), this);
    QGridLayout *gridComp = new QGridLayout();
    gridComp->addWidget(compararButton, 0, 0, 1, 2);
    gridComp->addWidget(new QLabel(txt("Analítico:"), this), 1, 0);
    gridComp->addWidget(analiticoLabel, 1, 1);
    gridComp->addWidget(new QLabel(txt("Numérico:"), this), 2, 0);
    gridComp->addWidget(numericoLabel, 2, 1);
    gridComp->addWidget(new QLabel(txt("Diferencia:"), this), 3, 0);
    gridComp->addWidget(diferenciaLabel, 3, 1);
    gridComp->addWidget(estadoComparacionLabel, 4, 0, 1, 2);
    grupoComparacion->setLayout(gridComp);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->addWidget(grupoPunto);
    principal->addWidget(grupoComparacion);

    QObject::connect(xSpin, SIGNAL(valueChanged(double)), this, SLOT(coordenadaModificada()));
    QObject::connect(ySpin, SIGNAL(valueChanged(double)), this, SLOT(coordenadaModificada()));
    QObject::connect(zSpin, SIGNAL(valueChanged(double)), this, SLOT(coordenadaModificada()));
    QObject::connect(inspeccionarButton, SIGNAL(clicked()), this, SLOT(inspeccionar()));
    QObject::connect(compararButton, SIGNAL(clicked()), this, SLOT(compararConFormula()));
}

void PointInspectorWidget::limpiarResultados() {
    bxLabel->setText(txt("-"));
    byLabel->setText(txt("-"));
    bzLabel->setText(txt("-"));
    magnitudLabel->setText(txt("-"));
}

void PointInspectorWidget::setParametros(ParametrosSimulacion nuevos) {
    parametros = nuevos;
    hayParametros = true;
    inspeccionarButton->setEnabled(true);
    compararButton->setEnabled(nuevos.tipo == ESPIRA_CIRCULAR);
    limpiarResultados();
    analiticoLabel->setText(txt("-"));
    numericoLabel->setText(txt("-"));
    diferenciaLabel->setText(txt("-"));
    estadoComparacionLabel->setText(nuevos.tipo == ESPIRA_CIRCULAR
                                        ? txt("")
                                        : txt("Solo disponible para la espira circular"));
    estadoLabel->setText(txt("Listo para inspeccionar"));
}

// Si cambia el punto, el resultado que se ve ya no corresponde a el: se borra.
void PointInspectorWidget::coordenadaModificada() {
    if (!hayParametros || !inspeccionarButton->isEnabled()) {
        return;
    }
    limpiarResultados();
    estadoLabel->setText(txt("Presione Inspeccionar"));
}

// Los resultados dependen de la ultima simulacion: si cambian los parametros, se bloquea
// hasta que el usuario presione Calcular de nuevo.
void PointInspectorWidget::parametrosDesactualizados() {
    inspeccionarButton->setEnabled(false);
    compararButton->setEnabled(false);
    limpiarResultados();
    analiticoLabel->setText(txt("-"));
    numericoLabel->setText(txt("-"));
    diferenciaLabel->setText(txt("-"));
    estadoComparacionLabel->setText(txt(""));
    estadoLabel->setText(txt("Parámetros modificados: presione Calcular"));
}

void PointInspectorWidget::inspeccionar() {
    if (!hayParametros) {
        return;
    }

    Vector3D punto;
    punto.x = xSpin->value();
    punto.y = ySpin->value();
    punto.z = zSpin->value();

    ResultadoPunto r = calculador.calcularEnPunto(parametros, punto);
    if (!r.valido || r.excluido) {
        limpiarResultados();
        estadoLabel->setText(QString::fromStdString(r.mensaje));
        return;
    }

    bxLabel->setText(enTesla(r.campo.x));
    byLabel->setText(enTesla(r.campo.y));
    bzLabel->setText(enTesla(r.campo.z));
    magnitudLabel->setText(enTesla(r.magnitud));
    estadoLabel->setText(txt("Campo calculado"));
}

void PointInspectorWidget::compararConFormula() {
    if (!hayParametros) {
        return;
    }

    ComparacionEspira c = calculador.compararCentroEspira(parametros);
    if (!c.disponible) {
        estadoComparacionLabel->setText(QString::fromStdString(c.mensaje));
        return;
    }

    analiticoLabel->setText(enTesla(c.analitico));
    numericoLabel->setText(enTesla(c.numerico));
    diferenciaLabel->setText(enTesla(c.diferencia) + QString(" (") +
                             QString::number(c.diferenciaRelativa * 100.0, 'e', 2) +
                             QString(" %)"));
    estadoComparacionLabel->setText(txt("Comparación en el centro de la espira"));
}
