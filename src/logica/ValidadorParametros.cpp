#include "logica/ValidadorParametros.hpp"

#include <cmath>

namespace {
const double DIM_MIN = 0.005;  // m. Bajo esto el filtro de singularidad del solver (1 mm) pierde sentido
const double DIM_MAX = 1000.0;

bool dimensionValida(double v) {
    return std::isfinite(v) && v >= DIM_MIN && v <= DIM_MAX;
}
}  // namespace

std::vector<std::string> ValidadorParametros::validar(const ParametrosSimulacion& p) const {
    std::vector<std::string> errores;

    int tipo = static_cast<int>(p.tipo);
    if (tipo < 0 || tipo > 2) {
        errores.push_back("Tipo de conductor desconocido");
        return errores;
    }

    if (!std::isfinite(p.corriente) || std::fabs(p.corriente) < 1e-12 ||
        std::fabs(p.corriente) > 1e6) {
        errores.push_back("La corriente debe ser distinta de 0 y no superar 1e6 A");
    }
    if ((p.tipo == CABLE_RECTO || p.tipo == BOBINA) && !dimensionValida(p.longitud)) {
        errores.push_back("La longitud debe estar entre 0.005 y 1000 m");
    }
    if ((p.tipo == ESPIRA_CIRCULAR || p.tipo == BOBINA) && !dimensionValida(p.radio)) {
        errores.push_back("El radio debe estar entre 0.005 y 1000 m");
    }
    if (p.tipo == BOBINA && (p.numeroVueltas < 1 || p.numeroVueltas > 1000)) {
        errores.push_back("El numero de vueltas debe estar entre 1 y 1000");
    }

    int plano = static_cast<int>(p.plano);
    if (plano < 0 || plano > 2) {
        errores.push_back("Plano de observacion desconocido");
    }
    if (!dimensionValida(p.limite)) {
        errores.push_back("El limite del plano debe estar entre 0.005 y 1000 m");
    }
    if (p.puntosPorLado < 2 || p.puntosPorLado > 200) {
        errores.push_back("Los puntos por lado deben estar entre 2 y 200");
    }
    return errores;
}

std::vector<std::string> ValidadorParametros::validarPunto(double x, double y, double z) const {
    std::vector<std::string> errores;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        errores.push_back("Las coordenadas del punto deben ser numeros finitos");
    }
    return errores;
}
