#include "gui/CanvasProvisional.hpp"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <QString>

#include "logica/EscenaCampo.hpp"

namespace {
void dibujar(QPainter &painter, const Primitiva &f) {
    QColor color(f.r, f.g, f.b);

    if (f.tipo == PRIM_TEXTO) {
        QFont fuente = painter.font();
        fuente.setPointSize(f.tamano);
        painter.setFont(fuente);
        painter.setPen(color);
        QString texto = QString::fromUtf8(f.texto.c_str());
        if (f.alineacion == 1) {
            painter.drawText(QRectF(f.x1 - 250, f.y1 - 10, 500, 20), Qt::AlignCenter, texto);
        } else if (f.alineacion == 2) {
            painter.drawText(QRectF(f.x1 - 300, f.y1 - 10, 300, 20),
                             Qt::AlignRight | Qt::AlignVCenter, texto);
        } else {
            painter.drawText(QRectF(f.x1, f.y1 - 10, 300, 20), Qt::AlignLeft | Qt::AlignVCenter,
                             texto);
        }
        return;
    }

    painter.setPen(QPen(color, f.grosor));
    if (f.relleno) {
        painter.setBrush(QBrush(color));
    } else {
        painter.setBrush(Qt::NoBrush);
    }

    if (f.tipo == PRIM_LINEA) {
        painter.drawLine(QPointF(f.x1, f.y1), QPointF(f.x2, f.y2));
    } else if (f.tipo == PRIM_CIRCULO) {
        painter.drawEllipse(QPointF(f.x1, f.y1), f.x2, f.x2);
    } else if (f.tipo == PRIM_RECTANGULO) {
        painter.drawRect(QRectF(f.x1, f.y1, f.x2, f.y2));
    } else if (f.tipo == PRIM_POLIGONO) {
        QPolygonF poligono;
        for (size_t i = 0; i + 1 < f.puntos.size(); i += 2) {
            poligono << QPointF(f.puntos[i], f.puntos[i + 1]);
        }
        painter.drawPolygon(poligono);
    }
}
}  // namespace

CanvasProvisional::CanvasProvisional(QWidget *parent)
    : QWidget(parent), parametrosActuales(parametrosEjemplo(CABLE_RECTO)) {
    setMinimumSize(520, 420);
}

void CanvasProvisional::setDatos(const ParametrosSimulacion &parametros,
                                 const std::vector<PuntoCampo> &malla) {
    parametrosActuales = parametros;
    mallaActual = malla;
    update();
}

void CanvasProvisional::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    EscenaCampo escena;
    std::vector<Primitiva> figuras =
        escena.construir(parametrosActuales, mallaActual, width(), height());
    for (size_t i = 0; i < figuras.size(); i++) {
        dibujar(painter, figuras[i]);
    }
}
