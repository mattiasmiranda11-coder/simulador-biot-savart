#ifndef CANVASPROVISIONAL_HPP
#define CANVASPROVISIONAL_HPP

#include <QWidget>
#include <vector>

#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

class QPaintEvent;

// Vista alternativa (2D) propia, con QPainter. Lo que se dibuja lo decide EscenaCampo (sin Qt);
// aqui solo se pinta.
class CanvasProvisional : public QWidget {
   public:
    explicit CanvasProvisional(QWidget *parent = nullptr);

    void setDatos(const ParametrosSimulacion &parametros, const std::vector<PuntoCampo> &malla);

   protected:
    void paintEvent(QPaintEvent *evento) override;

   private:
    ParametrosSimulacion parametrosActuales;
    std::vector<PuntoCampo> mallaActual;
};

#endif
