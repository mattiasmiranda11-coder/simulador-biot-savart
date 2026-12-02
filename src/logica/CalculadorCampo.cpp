#include "logica/CalculadorCampo.hpp"

#include <cmath>
#include <exception>
#include <optional>

#include "geometria/Bobina.hpp"
#include "geometria/CableRecto.hpp"
#include "geometria/EspiraCircular.hpp"
#include "logica/ValidadorParametros.hpp"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

std::vector<Segmento> CalculadorCampo::generarSegmentos(const ParametrosSimulacion& p) const {
    int n = segmentosPorDefecto(p);
    if (p.tipo == CABLE_RECTO) {
        CableRecto cable(p.corriente, p.longitud, n);
        return cable.generarSegmentos(n);
    }
    if (p.tipo == ESPIRA_CIRCULAR) {
        EspiraCircular espira(p.corriente, p.radio, n);
        return espira.generarSegmentos(n);
    }
    Bobina bobina(p.corriente, p.radio, p.longitud, p.numeroVueltas, n);
    return bobina.generarSegmentos(n);
}

ResultadoPunto CalculadorCampo::calcularEnPunto(const ParametrosSimulacion& p,
                                                Vector3D punto) const {
    ResultadoPunto r;
    r.valido = false;
    r.excluido = false;
    r.magnitud = 0.0;

    ValidadorParametros validador;
    std::vector<std::string> errores = validador.validar(p);
    if (errores.empty()) {
        errores = validador.validarPunto(punto.x, punto.y, punto.z);
    }
    if (!errores.empty()) {
        r.mensaje = errores[0];
        return r;
    }

    try {
        std::vector<Segmento> segmentos = generarSegmentos(p);
        std::optional<Vector3D> B = solver.calcularCampo(segmentos, p.corriente, punto);
        r.valido = true;
        if (!B.has_value()) {
            r.excluido = true;
            r.mensaje = "Punto demasiado cerca del conductor: no se calcula";
            return r;
        }
        r.campo = B.value();
        r.magnitud = r.campo.norma();
    } catch (const std::exception& e) {
        r.valido = false;
        r.mensaje = std::string("Error del solver: ") + e.what();
    }
    return r;
}

bool CalculadorCampo::calcularMalla(const ParametrosSimulacion& p,
                                    std::vector<PuntoCampo>& salida,
                                    std::string& mensaje) const {
    salida.clear();
    mensaje = "";

    ValidadorParametros validador;
    std::vector<std::string> errores = validador.validar(p);
    if (!errores.empty()) {
        mensaje = errores[0];
        return false;
    }

    try {
        std::vector<Segmento> segmentos = generarSegmentos(p);
        int n = p.puntosPorLado;
        double paso = 2.0 * p.limite / (n - 1);

        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                double a = -p.limite + i * paso;
                double b = -p.limite + j * paso;

                PuntoCampo pc;
                if (p.plano == PLANO_XY) {
                    pc.posicion.x = a; pc.posicion.y = b; pc.posicion.z = 0.0;
                } else if (p.plano == PLANO_XZ) {
                    pc.posicion.x = a; pc.posicion.y = 0.0; pc.posicion.z = b;
                } else {
                    pc.posicion.x = 0.0; pc.posicion.y = a; pc.posicion.z = b;
                }

                std::optional<Vector3D> B =
                    solver.calcularCampo(segmentos, p.corriente, pc.posicion);
                pc.valido = B.has_value();
                if (pc.valido) {
                    pc.campo = B.value();
                }
                salida.push_back(pc);
            }
        }
    } catch (const std::exception& e) {
        salida.clear();
        mensaje = std::string("Error del solver: ") + e.what();
        return false;
    }
    return true;
}

// B en el centro de una espira: mu0 * I / (2R). Positivo en +z para I > 0.
double CalculadorCampo::campoAnaliticoCentroEspira(const ParametrosSimulacion& p) const {
    double mu0 = 4.0 * M_PI * 1e-7;
    return mu0 * p.corriente / (2.0 * p.radio);
}

ComparacionEspira CalculadorCampo::compararCentroEspira(const ParametrosSimulacion& p) const {
    ComparacionEspira c;
    c.disponible = false;
    c.analitico = 0.0;
    c.numerico = 0.0;
    c.diferencia = 0.0;
    c.diferenciaRelativa = 0.0;

    if (p.tipo != ESPIRA_CIRCULAR) {
        c.mensaje = "La comparacion analitica solo esta disponible para la espira circular";
        return c;
    }

    Vector3D centro;
    ResultadoPunto r = calcularEnPunto(p, centro);
    if (!r.valido || r.excluido) {
        c.mensaje = r.mensaje;
        return c;
    }

    c.disponible = true;
    c.analitico = campoAnaliticoCentroEspira(p);
    c.numerico = r.campo.z;
    c.diferencia = c.numerico - c.analitico;
    c.diferenciaRelativa = std::fabs(c.diferencia) / std::fabs(c.analitico);
    return c;
}
