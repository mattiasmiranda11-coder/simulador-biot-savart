#include "logica/ParametrosSimulacion.hpp"

ParametrosSimulacion parametrosEjemplo(TipoConductor tipo) {
    ParametrosSimulacion p;
    p.tipo = tipo;
    p.corriente = 10.0;
    p.longitud = 2.0;
    p.radio = 0.10;
    p.numeroVueltas = 1;
    p.plano = PLANO_XY;
    p.limite = 1.5;
    p.puntosPorLado = 25;

    if (tipo == ESPIRA_CIRCULAR) {
        p.corriente = 5.0;
        p.plano = PLANO_XZ;
        p.limite = 0.30;
    }
    if (tipo == BOBINA) {
        p.corriente = 2.0;
        p.radio = 0.05;
        p.longitud = 0.50;
        p.numeroVueltas = 50;
        p.plano = PLANO_XZ;
        p.limite = 0.40;
    }
    return p;
}

int segmentosPorDefecto(const ParametrosSimulacion& p) {
    if (p.tipo == CABLE_RECTO) {
        return 1000;
    }
    if (p.tipo == ESPIRA_CIRCULAR) {
        return 360;
    }
    // Bobina: los segmentos se reparten entre todas las vueltas.
    int n = p.numeroVueltas * 72;
    if (n < 72) {
        n = 72;
    }
    return n;
}
