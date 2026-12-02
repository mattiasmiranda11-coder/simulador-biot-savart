#include "logica/EscenaCampo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

Primitiva::Primitiva()
    : tipo(PRIM_LINEA), x1(0), y1(0), x2(0), y2(0), r(0), g(0), b(0), grosor(1.0),
      relleno(false), alineacion(0), tamano(10) {}

namespace {

std::string formatear(const char* formato, double valor) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), formato, valor);
    return std::string(buffer);
}

void colorEscala(double t, int& r, int& g, int& b) {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    double h = (1.0 - t) * 240.0 / 60.0;
    double x = 1.0 - std::fabs(std::fmod(h, 2.0) - 1.0);
    double rr = 0, gg = 0, bb = 0;
    if (h < 1) { rr = 1; gg = x; }
    else if (h < 2) { rr = x; gg = 1; }
    else if (h < 3) { gg = 1; bb = x; }
    else { gg = x; bb = 1; }
    r = static_cast<int>(rr * 220);
    g = static_cast<int>(gg * 200);
    b = static_cast<int>(bb * 230);
}

Primitiva linea(double x1, double y1, double x2, double y2, int r, int g, int b, double grosor) {
    Primitiva p;
    p.tipo = PRIM_LINEA;
    p.x1 = x1; p.y1 = y1; p.x2 = x2; p.y2 = y2;
    p.r = r; p.g = g; p.b = b; p.grosor = grosor;
    return p;
}

Primitiva circulo(double x, double y, double radio, int r, int g, int b, double grosor, bool relleno) {
    Primitiva p;
    p.tipo = PRIM_CIRCULO;
    p.x1 = x; p.y1 = y; p.x2 = radio;
    p.r = r; p.g = g; p.b = b; p.grosor = grosor; p.relleno = relleno;
    return p;
}

Primitiva rectangulo(double x, double y, double ancho, double alto, int r, int g, int b,
                     double grosor, bool relleno) {
    Primitiva p;
    p.tipo = PRIM_RECTANGULO;
    p.x1 = x; p.y1 = y; p.x2 = ancho; p.y2 = alto;
    p.r = r; p.g = g; p.b = b; p.grosor = grosor; p.relleno = relleno;
    return p;
}

Primitiva texto(const std::string& t, double x, double y, int alineacion, int tamano, int r = 40,
                int g = 40, int b = 40) {
    Primitiva p;
    p.tipo = PRIM_TEXTO;
    p.x1 = x; p.y1 = y; p.texto = t; p.alineacion = alineacion; p.tamano = tamano;
    p.r = r; p.g = g; p.b = b;
    return p;
}

const char* nombreTipo(TipoConductor t) {
    if (t == CABLE_RECTO) return "Conductor recto";
    if (t == ESPIRA_CIRCULAR) return "Espira circular";
    return "Bobina";
}

// Ejes del plano: horizontal / vertical, y como se interpreta cada componente de B.
//   saliente = componente de B que sale hacia quien mira (h x v).
void ejesDelPlano(PlanoSimulacion plano, const Vector3D& pos, const Vector3D& B, double& a, double& b,
                  double& h, double& v, double& saliente) {
    if (plano == PLANO_XY) {
        a = pos.x; b = pos.y; h = B.x; v = B.y; saliente = B.z;
    } else if (plano == PLANO_XZ) {
        a = pos.x; b = pos.z; h = B.x; v = B.z; saliente = -B.y;
    } else {
        a = pos.y; b = pos.z; h = B.y; v = B.z; saliente = B.x;
    }
}
}  // namespace

void EscenaCampo::agregarSimbolo(std::vector<Primitiva>& v, double x, double y, double radio,
                                 bool saliente, int r, int g, int b, double grosor) const {
    v.push_back(circulo(x, y, radio, r, g, b, grosor, false));
    if (saliente) {
        v.push_back(circulo(x, y, radio * 0.28, r, g, b, grosor, true));  // punto: sale hacia ti
    } else {
        double d = radio * 0.65;                                          // cruz: entra al plano
        v.push_back(linea(x - d, y - d, x + d, y + d, r, g, b, grosor));
        v.push_back(linea(x - d, y + d, x + d, y - d, r, g, b, grosor));
    }
}

void EscenaCampo::agregarEjes(std::vector<Primitiva>& v, const ParametrosSimulacion& p,
                              const Vista& vista) const {
    const char* nombreH = (p.plano == PLANO_YZ) ? "y (m)" : "x (m)";
    const char* nombreV = (p.plano == PLANO_XY) ? "y (m)" : "z (m)";

    v.push_back(linea(vista.cx - vista.mitad, vista.cy, vista.cx + vista.mitad, vista.cy, 200, 200, 205, 1));
    v.push_back(linea(vista.cx, vista.cy - vista.mitad, vista.cx, vista.cy + vista.mitad, 200, 200, 205, 1));
    v.push_back(rectangulo(vista.cx - vista.mitad, vista.cy - vista.mitad, 2 * vista.mitad,
                           2 * vista.mitad, 120, 120, 130, 1.5, false));

    double yTexto = vista.cy + vista.mitad + 24;
    v.push_back(texto(formatear("%.3g", -p.limite), vista.cx - vista.mitad, yTexto, 1, 9));
    v.push_back(texto("0", vista.cx, yTexto, 1, 9));
    v.push_back(texto(formatear("%.3g", p.limite), vista.cx + vista.mitad, yTexto, 1, 9));
    v.push_back(texto(nombreH, vista.cx + vista.mitad, yTexto + 17, 2, 10));

    double xTexto = vista.cx - vista.mitad - 16;
    v.push_back(texto(formatear("%.3g", p.limite), xTexto, vista.cy - vista.mitad + 4, 2, 9));
    v.push_back(texto("0", xTexto, vista.cy, 2, 9));
    v.push_back(texto(formatear("%.3g", -p.limite), xTexto, vista.cy + vista.mitad - 4, 2, 9));
    v.push_back(texto(nombreV, vista.cx - vista.mitad, vista.cy - vista.mitad - 16, 0, 10));
}

void EscenaCampo::agregarPuntos(std::vector<Primitiva>& v, const ParametrosSimulacion& p,
                                const std::vector<PuntoCampo>& malla, const Vista& vista,
                                double lado, double& logMin, double& logMax) const {
    // Rango de colores: percentiles 2 % y 98 % de log10|B| (cerca del conductor B se dispara).
    std::vector<double> logs;
    for (size_t i = 0; i < malla.size(); i++) {
        if (malla[i].valido) {
            double m = malla[i].campo.norma();
            if (m > 0.0) {
                logs.push_back(std::log10(m));
            }
        }
    }
    if (logs.empty()) {
        logMin = 0.0;
        logMax = 1.0;
        return;
    }
    std::sort(logs.begin(), logs.end());
    logMin = logs[static_cast<size_t>(0.02 * (logs.size() - 1))];
    logMax = logs[static_cast<size_t>(0.98 * (logs.size() - 1))];
    if (logMax - logMin < 1e-9) {
        logMax = logMin + 1.0;
    }

    double celda = lado / (p.puntosPorLado - 1);
    double largo = 0.78 * celda;
    double radioSimbolo = 0.30 * celda;
    if (radioSimbolo < 3.0) radioSimbolo = 3.0;

    for (size_t i = 0; i < malla.size(); i++) {
        if (!malla[i].valido) {
            continue;
        }
        double a, b, h, vv, saliente;
        ejesDelPlano(p.plano, malla[i].posicion, malla[i].campo, a, b, h, vv, saliente);
        double px = vista.cx + a * vista.escala;
        double py = vista.cy - b * vista.escala;

        double total = malla[i].campo.norma();
        if (total <= 0.0) {
            continue;
        }
        int r, g, bl;
        colorEscala((std::log10(total) - logMin) / (logMax - logMin), r, g, bl);

        double enPlano = std::sqrt(h * h + vv * vv);
        if (enPlano > 0.2 * total) {
            double ux = h / enPlano;
            double uy = -vv / enPlano;  // la y de pantalla crece hacia abajo
            double x1 = px - ux * largo / 2, y1 = py - uy * largo / 2;
            double x2 = px + ux * largo / 2, y2 = py + uy * largo / 2;
            v.push_back(linea(x1, y1, x2, y2, r, g, bl, 1.6));

            double cab = 0.40 * largo;
            Primitiva punta;
            punta.tipo = PRIM_POLIGONO;
            punta.r = r; punta.g = g; punta.b = bl; punta.relleno = true; punta.grosor = 1.0;
            punta.puntos.push_back(x2);
            punta.puntos.push_back(y2);
            punta.puntos.push_back(x2 - ux * cab - uy * cab * 0.5);
            punta.puntos.push_back(y2 - uy * cab + ux * cab * 0.5);
            punta.puntos.push_back(x2 - ux * cab + uy * cab * 0.5);
            punta.puntos.push_back(y2 - uy * cab - ux * cab * 0.5);
            v.push_back(punta);
        } else {
            agregarSimbolo(v, px, py, radioSimbolo, saliente > 0.0, r, g, bl, 1.5);
        }
    }
}

void EscenaCampo::agregarConductor(std::vector<Primitiva>& v, const ParametrosSimulacion& p,
                                   const Vista& vista) const {
    const int R = 235, G = 110, B = 0;
    double s = vista.escala;
    double cx = vista.cx, cy = vista.cy;
    double marca = 7.0;

    if (p.tipo == CABLE_RECTO) {
        // Cable sobre el eje X, centrado, con corriente hacia +X.
        if (p.plano == PLANO_YZ) {
            agregarSimbolo(v, cx, cy, marca, p.corriente > 0.0, R, G, B, 2.5);
        } else {
            double medio = p.longitud / 2.0 * s;
            if (medio > vista.mitad) medio = vista.mitad;
            v.push_back(linea(cx - medio, cy, cx + medio, cy, R, G, B, 4.0));
        }
    } else if (p.tipo == ESPIRA_CIRCULAR) {
        // Espira en el plano XY, antihoraria (con I > 0).
        double radio = p.radio * s;
        if (p.plano == PLANO_XY) {
            v.push_back(circulo(cx, cy, radio, R, G, B, 4.0, false));
        } else {
            bool sentidoPositivo = p.corriente > 0.0;
            agregarSimbolo(v, cx + radio, cy, marca, !sentidoPositivo, R, G, B, 2.5);
            agregarSimbolo(v, cx - radio, cy, marca, sentidoPositivo, R, G, B, 2.5);
        }
    } else {
        // Bobina: helice sobre el eje Z, de -L/2 a +L/2.
        double radio = p.radio * s;
        if (p.plano == PLANO_XY) {
            v.push_back(circulo(cx, cy, radio, R, G, B, 4.0, false));
        } else {
            double medio = p.longitud / 2.0 * s;
            v.push_back(rectangulo(cx - radio, cy - medio, 2 * radio, 2 * medio, R, G, B, 1.5, false));
            int paso = (p.numeroVueltas + 39) / 40;  // como maximo ~40 marcas
            bool sentidoPositivo = p.corriente > 0.0;
            for (int k = 0; k < p.numeroVueltas; k += paso) {
                double z = -p.longitud / 2.0 + (k + 0.5) * p.longitud / p.numeroVueltas;
                double py = cy - z * s;
                agregarSimbolo(v, cx + radio, py, 4.0, !sentidoPositivo, R, G, B, 1.8);
                agregarSimbolo(v, cx - radio, py, 4.0, sentidoPositivo, R, G, B, 1.8);
            }
        }
    }
}

void EscenaCampo::agregarBarraColores(std::vector<Primitiva>& v, const Vista& vista, double logMin,
                                      double logMax) const {
    double x0 = vista.cx + vista.mitad + 38;
    double ancho = 18;
    double arriba = vista.cy - vista.mitad + 24;
    double alto = 2 * vista.mitad - 48;
    int tiras = 48;
    for (int i = 0; i < tiras; i++) {
        int r, g, b;
        colorEscala(1.0 - (i + 0.5) / tiras, r, g, b);
        v.push_back(rectangulo(x0, arriba + alto * i / tiras, ancho, alto / tiras + 1, r, g, b, 0.0, true));
    }
    v.push_back(rectangulo(x0, arriba, ancho, alto, 120, 120, 130, 1.0, false));
    v.push_back(texto("|B| (T)", x0, arriba - 22, 0, 10));
    v.push_back(texto("escala log", x0, arriba - 8, 0, 8, 110, 110, 120));
    v.push_back(texto(formatear("%.2e", std::pow(10.0, logMax)), x0 + ancho + 5, arriba + 6, 0, 9));
    v.push_back(texto(formatear("%.2e", std::pow(10.0, logMin)), x0 + ancho + 5, arriba + alto - 4, 0, 9));
}

std::vector<Primitiva> EscenaCampo::construir(const ParametrosSimulacion& p,
                                              const std::vector<PuntoCampo>& malla, double ancho,
                                              double alto) const {
    std::vector<Primitiva> v;
    v.push_back(rectangulo(0, 0, ancho, alto, 250, 250, 252, 0.0, true));

    if (malla.empty() || p.puntosPorLado < 2 || p.limite <= 0.0) {
        v.push_back(texto("Presione Calcular para ver el campo magnético", ancho / 2, alto / 2, 1, 12,
                          110, 110, 120));
        return v;
    }

    double margenIzq = 76, margenDer = 130, margenSup = 62, margenInf = 74;
    double libreAncho = ancho - margenIzq - margenDer;
    double libreAlto = alto - margenSup - margenInf;
    double lado = std::min(libreAncho, libreAlto);
    if (lado < 60.0) {
        lado = 60.0;
    }

    Vista vista;
    vista.mitad = lado / 2.0;
    vista.cx = margenIzq + libreAncho / 2.0;
    vista.cy = margenSup + libreAlto / 2.0;
    vista.escala = vista.mitad / p.limite;

    v.push_back(rectangulo(vista.cx - vista.mitad, vista.cy - vista.mitad, lado, lado, 255, 255, 255, 0.0, true));

    char linea1[160];
    char linea2[160];
    if (p.tipo == CABLE_RECTO) {
        std::snprintf(linea1, sizeof(linea1), "%s   I = %.2f A,  L = %.3g m", nombreTipo(p.tipo),
                      p.corriente, p.longitud);
    } else if (p.tipo == ESPIRA_CIRCULAR) {
        std::snprintf(linea1, sizeof(linea1), "%s   I = %.2f A,  R = %.3g m", nombreTipo(p.tipo),
                      p.corriente, p.radio);
    } else {
        std::snprintf(linea1, sizeof(linea1), "%s   I = %.2f A,  R = %.3g m,  L = %.3g m,  %d vueltas",
                      nombreTipo(p.tipo), p.corriente, p.radio, p.longitud, p.numeroVueltas);
    }
    const char* plano = (p.plano == PLANO_XY) ? "XY (z = 0)" : (p.plano == PLANO_XZ) ? "XZ (y = 0)" : "YZ (x = 0)";
    std::snprintf(linea2, sizeof(linea2), "Campo magnético B en el plano %s", plano);
    v.push_back(texto(linea1, ancho / 2, 20, 1, 12));
    v.push_back(texto(linea2, ancho / 2, 38, 1, 10, 90, 90, 100));

    double logMin = 0.0, logMax = 1.0;
    agregarEjes(v, p, vista);
    agregarPuntos(v, p, malla, vista, lado, logMin, logMax);
    agregarConductor(v, p, vista);
    agregarBarraColores(v, vista, logMin, logMax);

    v.push_back(texto("flecha: B en el plano    punto: B sale    cruz: B entra", vista.cx, alto - 8, 1, 9,
                      110, 110, 120));
    return v;
}
