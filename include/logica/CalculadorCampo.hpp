#ifndef CALCULADORCAMPO_HPP
#define CALCULADORCAMPO_HPP

#include <string>
#include <vector>

#include "geometria/fisica/BiotSavartSolver.hpp"
#include "geometria/Segmento.hpp"
#include "logica/ParametrosSimulacion.hpp"

struct ResultadoPunto {
    bool valido;        // false = hubo un error (ver mensaje)
    bool excluido;      // true = punto demasiado cerca del conductor (RF10)
    Vector3D campo;     // T
    double magnitud;    // T
    std::string mensaje;
};

struct PuntoCampo {
    Vector3D posicion;  // m
    Vector3D campo;     // T
    bool valido;        // false = excluido; no se dibuja (RF10)
};

struct ComparacionEspira {
    bool disponible;
    double analitico;            // T
    double numerico;             // T
    double diferencia;           // T (numerico - analitico)
    double diferenciaRelativa;   // sin unidad
    std::string mensaje;
};

// Une la interfaz (M4) con la geometria (M2) y el solver (M1).
class CalculadorCampo {
   public:
    ResultadoPunto calcularEnPunto(const ParametrosSimulacion& p, Vector3D punto) const;

    // Calcula B en una malla sobre el plano elegido. Retorna false si hubo un error.
    bool calcularMalla(const ParametrosSimulacion& p, std::vector<PuntoCampo>& salida,
                       std::string& mensaje) const;

    double campoAnaliticoCentroEspira(const ParametrosSimulacion& p) const;
    ComparacionEspira compararCentroEspira(const ParametrosSimulacion& p) const;

    std::vector<Segmento> generarSegmentos(const ParametrosSimulacion& p) const;

   private:
    BiotSavartSolver solver;
};

#endif
