#ifndef ESCENACAMPO_HPP
#define ESCENACAMPO_HPP

#include <string>
#include <vector>

#include "logica/CalculadorCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"

// Una figura simple a dibujar. El canvas (Qt) solo recorre la lista y la pinta;
// toda la decision de QUE dibujar esta aqui, sin Qt, para poder probarla.
enum TipoPrimitiva { PRIM_LINEA, PRIM_CIRCULO, PRIM_RECTANGULO, PRIM_POLIGONO, PRIM_TEXTO };

struct Primitiva {
    TipoPrimitiva tipo;
    double x1, y1;              // linea: inicio | circulo: centro | rectangulo: esquina | texto: posicion
    double x2, y2;              // linea: fin | circulo: x2 = radio | rectangulo: ancho, alto
    std::vector<double> puntos; // poligono: x0, y0, x1, y1, ...
    int r, g, b;                // color
    double grosor;
    bool relleno;
    std::string texto;
    int alineacion;             // texto: 0 izquierda, 1 centro, 2 derecha
    int tamano;                 // texto: tamano de letra

    Primitiva();
};

// Construye el dibujo del campo B sobre el plano de observacion:
// flechas (o simbolos punto/cruz cuando B sale o entra del plano) coloreadas por |B|,
// el conductor, los ejes y una barra de colores.
class EscenaCampo {
   public:
    std::vector<Primitiva> construir(const ParametrosSimulacion& p,
                                     const std::vector<PuntoCampo>& malla, double ancho,
                                     double alto) const;

   private:
    struct Vista {
        double cx, cy;    // centro del area de dibujo (pixeles)
        double escala;    // pixeles por metro
        double mitad;     // mitad del lado del area (pixeles)
    };

    void agregarEjes(std::vector<Primitiva>& v, const ParametrosSimulacion& p, const Vista& vista) const;
    void agregarPuntos(std::vector<Primitiva>& v, const ParametrosSimulacion& p,
                       const std::vector<PuntoCampo>& malla, const Vista& vista, double lado,
                       double& logMin, double& logMax) const;
    void agregarConductor(std::vector<Primitiva>& v, const ParametrosSimulacion& p,
                          const Vista& vista) const;
    void agregarBarraColores(std::vector<Primitiva>& v, const Vista& vista, double logMin,
                             double logMax) const;
    void agregarSimbolo(std::vector<Primitiva>& v, double x, double y, double radio, bool saliente,
                        int r, int g, int b, double grosor) const;
};

#endif
