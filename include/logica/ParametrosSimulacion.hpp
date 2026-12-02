#ifndef PARAMETROSSIMULACION_HPP
#define PARAMETROSSIMULACION_HPP

// Datos que el panel de control (M4) entrega al resto del programa.
// No depende de Qt: asi se puede probar sin interfaz.

enum TipoConductor { CABLE_RECTO = 0, ESPIRA_CIRCULAR = 1, BOBINA = 2 };
enum PlanoSimulacion { PLANO_XY = 0, PLANO_XZ = 1, PLANO_YZ = 2 };

struct ParametrosSimulacion {
    TipoConductor tipo;
    double corriente;       // A. El signo indica el sentido (RF2)
    double longitud;        // m. Cable recto y bobina
    double radio;           // m. Espira y bobina
    int numeroVueltas;      // Solo bobina
    PlanoSimulacion plano; // Plano donde se calcula la malla (RF3)
    double limite;          // m. El plano va de -limite a +limite
    int puntosPorLado;      // Resolucion de la malla
};

ParametrosSimulacion parametrosEjemplo(TipoConductor tipo);

int segmentosPorDefecto(const ParametrosSimulacion& p);

#endif
