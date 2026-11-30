#ifndef CANVASINTEGRADO_HPP
#define CANVASINTEGRADO_HPP

#include <QPainter>  // antes que CanvasWidget.hpp, que usa QPainter sin incluirlo
#include <QWidget>
#include <vector>

#include "ArrowRenderer.hpp"  // Tomas
#include "CanvasWidget.hpp"   // Tomas
#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

// Une el CanvasWidget de Tomas (fondo, ejes, conductor) con su ArrowRenderer (flechas y leyenda).
// Su paintEvent aun no llama al ArrowRenderer ("se integrara aqui"); esta clase lo hace desde
// fuera, usando solo la interfaz publica de CanvasWidget. Cuando Tomas lo integre, esta clase
// se puede borrar y VentanaPrincipal usa CanvasWidget directamente.
class CanvasIntegrado : public CanvasWidget {
   public:
    explicit CanvasIntegrado(QWidget *parent = nullptr);

    void setDatos(const ParametrosSimulacion &parametros, const std::vector<PuntoCampo> &malla,
                  const std::vector<Segmento> &segmentos);

   protected:
    void paintEvent(QPaintEvent *evento) override;

   private:
    void dibujarLeyendaPropia(QPainter &painter, double minMag, double maxMag) const;
    void dibujarEtiquetaPlano(QPainter &painter) const;

    ParametrosSimulacion parametrosActuales;
    std::vector<PuntoCampo> mallaActual;
    ArrowRenderer flechas;
};

#endif
