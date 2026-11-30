#include "CanvasIntegrado.hpp"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <algorithm>
#include <cmath>
#include <utility>

CanvasIntegrado::CanvasIntegrado(QWidget *parent)
    : CanvasWidget(parent), parametrosActuales(parametrosEjemplo(CABLE_RECTO)) {}

void CanvasIntegrado::setDatos(const ParametrosSimulacion &parametros,
                               const std::vector<PuntoCampo> &malla,
                               const std::vector<Segmento> &segmentos) {
    parametrosActuales = parametros;
    mallaActual = malla;

    if (parametros.plano == PLANO_XY) {
        setPlanoObservacion(PlanoObservacion::XY);
    } else if (parametros.plano == PLANO_XZ) {
        setPlanoObservacion(PlanoObservacion::XZ);
    } else {
        setPlanoObservacion(PlanoObservacion::YZ);
    }
    setLimitesFisicos(-parametros.limite, parametros.limite, -parametros.limite, parametros.limite);

    setSegmentosConductor(segmentos, parametros.corriente);

    // Muestras de campo en el formato de Tomas: sin valor = punto excluido
    std::vector<MuestraCampo2D> muestras;
    for (size_t i = 0; i < malla.size(); i++) {
        MuestraCampo2D m;
        m.posicion = malla[i].posicion;
        if (malla[i].valido) {
            m.campo = malla[i].campo;
        }
        muestras.push_back(m);
    }
    setMuestrasCampo(muestras);
}

void CanvasIntegrado::paintEvent(QPaintEvent *evento) {
    CanvasWidget::paintEvent(evento);
    if (mallaActual.empty()) {
        return;
    }

    // Rango de colores: percentiles 2 % y 98 % de |B| (cerca del conductor B se dispara)
    std::vector<double> magnitudes;
    for (size_t i = 0; i < mallaActual.size(); i++) {
        if (mallaActual[i].valido) {
            double m = mallaActual[i].campo.norma();
            if (m > 0.0) {
                magnitudes.push_back(m);
            }
        }
    }
    if (magnitudes.empty()) {
        return;
    }
    std::sort(magnitudes.begin(), magnitudes.end());
    double minMag = magnitudes[static_cast<size_t>(0.02 * (magnitudes.size() - 1))];
    double maxMag = magnitudes[static_cast<size_t>(0.98 * (magnitudes.size() - 1))];
    if (maxMag <= minMag) {
        maxMag = minMag * 10.0;
    }

    // Largo de las flechas segun la separacion entre puntos de la malla, para que no se solapen
    double pasoMetros = 2.0 * parametrosActuales.limite / (parametrosActuales.puntosPorLado - 1);
    double celdaPx = pasoMetros * escalaPixelesPorMetro();
    EstiloFlecha estilo = flechas.estilo();
    estilo.longitudMinPx = 0.40 * celdaPx;
    estilo.longitudMaxPx = 0.85 * celdaPx;
    estilo.altoCabezaPx = std::min(8.0, 0.35 * celdaPx);
    estilo.anchoCabezaPx = 0.8 * estilo.altoCabezaPx;
    estilo.grosorTrazoPx = 1.6;
    flechas.setEstilo(estilo);

    PlanoFlecha plano = PlanoFlecha::XY;
    if (parametrosActuales.plano == PLANO_XZ) {
        plano = PlanoFlecha::XZ;
    } else if (parametrosActuales.plano == PLANO_YZ) {
        plano = PlanoFlecha::YZ;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (size_t i = 0; i < mallaActual.size(); i++) {
        if (!mallaActual[i].valido) {
            continue;
        }
        std::pair<double, double> uv = proyectarAlPlano(mallaActual[i].posicion);
        QPointF pantalla = mundoAPantalla(uv.first, uv.second);
        flechas.dibujarFlecha(painter, pantalla, plano, mallaActual[i].campo, minMag, maxMag);
    }
    // La leyenda de ArrowRenderer::dibujarLeyenda sale toda roja (usa valores 1..10 con una escala
    // logaritmica que parte de 0); aqui se dibuja una con la misma escala que las flechas.
    dibujarLeyendaPropia(painter, minMag, maxMag);
    dibujarEtiquetaPlano(painter);
}

void CanvasIntegrado::dibujarLeyendaPropia(QPainter &painter, double minMag, double maxMag) const {
    QRectF caja(width() - 236.0, 3.0, 230.0, 44.0);
    painter.save();
    painter.setPen(QPen(QColor(80, 92, 110), 1));
    painter.setBrush(QColor(28, 33, 42, 235));
    painter.drawRoundedRect(caja, 6.0, 6.0);

    QFont fuente = painter.font();
    fuente.setPointSize(8);
    painter.setFont(fuente);
    painter.setPen(QColor(220, 228, 240));
    painter.drawText(QPointF(caja.left() + 8.0, caja.top() + 13.0),
                     QString::fromUtf8("|B| (T), escala log"));

    double xBarra = caja.left() + 8.0;
    double yBarra = caja.top() + 18.0;
    double ancho = caja.width() - 16.0;
    double alto = 9.0;
    int tiras = 48;
    for (int i = 0; i < tiras; i++) {
        double t = (i + 0.5) / tiras;
        double valor = minMag * std::pow(maxMag / minMag, t);  // valores repartidos en escala log
        painter.fillRect(QRectF(xBarra + ancho * i / tiras, yBarra, ancho / tiras + 1.0, alto),
                         flechas.colorPorMagnitud(valor, minMag, maxMag));
    }
    painter.setPen(QPen(QColor(120, 130, 145), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(xBarra, yBarra, ancho, alto));

    painter.setPen(QColor(220, 228, 240));
    painter.drawText(QPointF(xBarra, yBarra + alto + 12.0), QString::number(minMag, 'e', 2));
    painter.drawText(QPointF(xBarra + ancho - 52.0, yBarra + alto + 12.0),
                     QString::number(maxMag, 'e', 2));
    painter.restore();
}

// Plano y limites en el margen superior izquierdo (el canvas de Tomas no muestra la escala).
void CanvasIntegrado::dibujarEtiquetaPlano(QPainter &painter) const {
    const char *nombre = "XY (z = 0)";
    if (parametrosActuales.plano == PLANO_XZ) {
        nombre = "XZ (y = 0)";
    } else if (parametrosActuales.plano == PLANO_YZ) {
        nombre = "YZ (x = 0)";
    }
    QString texto = QString::fromUtf8("Plano ") + QString::fromUtf8(nombre) +
                    QString::fromUtf8("   límite ±") +
                    QString::number(parametrosActuales.limite, 'g', 3) + QString::fromUtf8(" m");

    painter.save();
    QFont fuente = painter.font();
    fuente.setPointSize(9);
    painter.setFont(fuente);
    painter.setPen(QColor(210, 220, 235));
    painter.drawText(QPointF(areaDibujo().left(), 24.0), texto);
    painter.restore();
}
