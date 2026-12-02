// Prueba la logica de la interfaz que NO depende de Qt: validacion, calculo de campo
// en un punto, malla del plano y comparacion con la formula analitica.

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "logica/CalculadorCampo.hpp"
#include "logica/EscenaCampo.hpp"
#include "logica/ParametrosSimulacion.hpp"
#include "logica/ValidadorParametros.hpp"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

class PruebasInterfaz {
   public:
    PruebasInterfaz() : total(0), fallas(0) {}
    int ejecutar();

   private:
    int total;
    int fallas;
    ValidadorParametros validador;
    CalculadorCampo calculador;

    void comprobar(bool condicion, const string& nombre);
    double absoluto(double x);
    void probarValidacion();
    void probarEspira();
    void probarCableRecto();
    void probarBobina();
    void probarExclusion();
    void probarMalla();
    void probarEscena();
    int contar(const vector<Primitiva>& v, TipoPrimitiva tipo);
    bool todoDentro(const vector<Primitiva>& v, double ancho, double alto);
};

void PruebasInterfaz::comprobar(bool condicion, const string& nombre) {
    total++;
    if (condicion) {
        cout << "  PASA   " << nombre << endl;
    } else {
        fallas++;
        cout << "  FALLA  " << nombre << endl;
    }
}

double PruebasInterfaz::absoluto(double x) {
    if (x < 0) {
        return -x;
    }
    return x;
}

void PruebasInterfaz::probarValidacion() {
    cout << "--- Validacion de parametros (RF10) ---" << endl;
    comprobar(validador.validar(parametrosEjemplo(CABLE_RECTO)).empty(), "ejemplo cable recto es valido");
    comprobar(validador.validar(parametrosEjemplo(ESPIRA_CIRCULAR)).empty(), "ejemplo espira es valido");
    comprobar(validador.validar(parametrosEjemplo(BOBINA)).empty(), "ejemplo bobina es valido");

    ParametrosSimulacion p = parametrosEjemplo(ESPIRA_CIRCULAR);
    p.corriente = 0.0;
    comprobar(!validador.validar(p).empty(), "corriente 0 se rechaza");

    p = parametrosEjemplo(ESPIRA_CIRCULAR);
    p.corriente = std::nan("");
    comprobar(!validador.validar(p).empty(), "corriente NaN se rechaza");

    p = parametrosEjemplo(ESPIRA_CIRCULAR);
    p.radio = -1.0;
    comprobar(!validador.validar(p).empty(), "radio negativo se rechaza");

    p = parametrosEjemplo(CABLE_RECTO);
    p.longitud = 0.0;
    comprobar(!validador.validar(p).empty(), "longitud 0 se rechaza");

    p = parametrosEjemplo(BOBINA);
    p.numeroVueltas = 0;
    comprobar(!validador.validar(p).empty(), "bobina con 0 vueltas se rechaza");

    p = parametrosEjemplo(CABLE_RECTO);
    p.limite = 0.0;
    comprobar(!validador.validar(p).empty(), "limite 0 se rechaza");

    p = parametrosEjemplo(CABLE_RECTO);
    p.puntosPorLado = 1;
    comprobar(!validador.validar(p).empty(), "1 punto por lado se rechaza");

    p = parametrosEjemplo(CABLE_RECTO);
    p.radio = -5.0;  // el radio no se usa en el cable recto: no debe molestar
    comprobar(validador.validar(p).empty(), "campos que no aplican no se validan");

    comprobar(!validador.validarPunto(std::nan(""), 0.0, 0.0).empty(), "punto con NaN se rechaza");
    comprobar(validador.validarPunto(0.1, 0.2, 0.3).empty(), "punto normal es valido");
}

void PruebasInterfaz::probarEspira() {
    cout << "--- Comparacion con formula analitica: espira (RF11) ---" << endl;
    ParametrosSimulacion p = parametrosEjemplo(ESPIRA_CIRCULAR);
    ComparacionEspira c = calculador.compararCentroEspira(p);
    comprobar(c.disponible, "comparacion disponible para espira");
    double esperado = 4.0 * M_PI * 1e-7 * p.corriente / (2.0 * p.radio);
    comprobar(absoluto(c.analitico - esperado) < 1e-18, "valor analitico = mu0*I/(2R)");
    comprobar(c.diferenciaRelativa < 0.0001, "numerico coincide con analitico (tolerancia 1e-4)");
    comprobar(c.numerico > 0.0, "sentido antihorario con I>0 da B en +z");

    p.corriente = -5.0;
    c = calculador.compararCentroEspira(p);
    comprobar(c.numerico < 0.0 && c.diferenciaRelativa < 0.0001, "corriente negativa invierte el campo");

    c = calculador.compararCentroEspira(parametrosEjemplo(CABLE_RECTO));
    comprobar(!c.disponible, "comparacion no disponible para cable recto");
}

void PruebasInterfaz::probarCableRecto() {
    cout << "--- Cable recto vs formula de segmento finito ---" << endl;
    ParametrosSimulacion p = parametrosEjemplo(CABLE_RECTO);  // L = 2 m, I = 10 A, sobre el eje X
    double d = 0.5;
    Vector3D punto;
    punto.y = d;
    ResultadoPunto r = calculador.calcularEnPunto(p, punto);
    // B = mu0*I/(4*pi*d) * 2*(L/2)/sqrt((L/2)^2 + d^2)
    double mitad = p.longitud / 2.0;
    double esperado = 1e-7 * p.corriente / d * 2.0 * mitad / std::sqrt(mitad * mitad + d * d);
    comprobar(r.valido && !r.excluido, "punto a 0.5 m del cable se calcula");
    comprobar(absoluto(r.campo.z - esperado) / esperado < 0.0001, "Bz coincide con la formula (1e-4)");
    comprobar(absoluto(r.campo.x) < 1e-9 * esperado && absoluto(r.campo.y) < 1e-9 * esperado,
              "Bx y By son 0");
}

void PruebasInterfaz::probarBobina() {
    cout << "--- Bobina: centro vs solenoide finito ---" << endl;
    ParametrosSimulacion p = parametrosEjemplo(BOBINA);
    Vector3D centro;
    ResultadoPunto r = calculador.calcularEnPunto(p, centro);
    // B = mu0 * N * I / sqrt(L^2 + 4R^2)
    double esperado = 4.0 * M_PI * 1e-7 * p.numeroVueltas * p.corriente /
                      std::sqrt(p.longitud * p.longitud + 4.0 * p.radio * p.radio);
    comprobar(r.valido && !r.excluido, "centro de la bobina se calcula");
    comprobar(absoluto(r.campo.z - esperado) / esperado < 0.02, "Bz coincide con solenoide ideal (2 %)");
}

void PruebasInterfaz::probarExclusion() {
    cout << "--- Puntos sobre el conductor (RF10) ---" << endl;
    ParametrosSimulacion p = parametrosEjemplo(ESPIRA_CIRCULAR);
    Vector3D sobreAnillo;
    sobreAnillo.x = p.radio;
    ResultadoPunto r = calculador.calcularEnPunto(p, sobreAnillo);
    comprobar(r.valido && r.excluido, "punto sobre la espira se excluye");

    p = parametrosEjemplo(CABLE_RECTO);
    Vector3D sobreCable;
    r = calculador.calcularEnPunto(p, sobreCable);
    comprobar(r.valido && r.excluido, "punto sobre el cable se excluye");
}

void PruebasInterfaz::probarMalla() {
    cout << "--- Malla del plano de observacion (RF3, RF4) ---" << endl;
    ParametrosSimulacion p = parametrosEjemplo(ESPIRA_CIRCULAR);
    vector<PuntoCampo> malla;
    string mensaje;
    bool ok = calculador.calcularMalla(p, malla, mensaje);
    comprobar(ok, "la malla se calcula sin errores");
    comprobar(static_cast<int>(malla.size()) == p.puntosPorLado * p.puntosPorLado, "tiene 25 x 25 puntos");

    int validos = 0;
    for (size_t i = 0; i < malla.size(); i++) {
        if (malla[i].valido) {
            validos++;
        }
    }
    comprobar(validos > 0 && validos < static_cast<int>(malla.size()),
              "algunos puntos sobre el anillo quedan excluidos");

    bool todosEnPlano = true;
    for (size_t i = 0; i < malla.size(); i++) {
        if (malla[i].posicion.y != 0.0) {
            todosEnPlano = false;
        }
    }
    comprobar(todosEnPlano, "todos los puntos estan en el plano XZ (y = 0)");

    p.plano = PLANO_YZ;
    calculador.calcularMalla(p, malla, mensaje);
    bool enYZ = true;
    for (size_t i = 0; i < malla.size(); i++) {
        if (malla[i].posicion.x != 0.0) {
            enYZ = false;
        }
    }
    comprobar(enYZ, "plano YZ deja x = 0");

    p.limite = -1.0;
    comprobar(!calculador.calcularMalla(p, malla, mensaje) && malla.empty() && !mensaje.empty(),
              "parametros invalidos: no calcula y avisa");
}

int PruebasInterfaz::contar(const vector<Primitiva>& v, TipoPrimitiva tipo) {
    int n = 0;
    for (size_t i = 0; i < v.size(); i++) {
        if (v[i].tipo == tipo) {
            n++;
        }
    }
    return n;
}

// Todas las figuras (menos el texto) deben quedar dentro del canvas y tener numeros finitos.
bool PruebasInterfaz::todoDentro(const vector<Primitiva>& v, double ancho, double alto) {
    for (size_t i = 0; i < v.size(); i++) {
        const Primitiva& q = v[i];
        if (q.tipo == PRIM_TEXTO) {
            continue;
        }
        if (!std::isfinite(q.x1) || !std::isfinite(q.y1) || q.x1 < -5 || q.x1 > ancho + 5 ||
            q.y1 < -5 || q.y1 > alto + 5) {
            return false;
        }
        if (q.r < 0 || q.r > 255 || q.g < 0 || q.g > 255 || q.b < 0 || q.b > 255) {
            return false;
        }
        for (size_t k = 0; k < q.puntos.size(); k++) {
            if (!std::isfinite(q.puntos[k])) {
                return false;
            }
        }
    }
    return true;
}

void PruebasInterfaz::probarEscena() {
    cout << "--- Escena del canvas (dibujo del campo) ---" << endl;
    EscenaCampo escena;
    vector<PuntoCampo> malla;
    string mensaje;

    vector<Primitiva> vacia = escena.construir(parametrosEjemplo(CABLE_RECTO), malla, 900, 600);
    comprobar(vacia.size() == 2, "sin datos solo dibuja fondo y un aviso");

    ParametrosSimulacion p = parametrosEjemplo(ESPIRA_CIRCULAR);
    calculador.calcularMalla(p, malla, mensaje);
    vector<Primitiva> xz = escena.construir(p, malla, 900, 600);
    comprobar(contar(xz, PRIM_POLIGONO) > 100, "espira en XZ: B esta en el plano, dibuja flechas");
    comprobar(todoDentro(xz, 900, 600), "espira en XZ: todo queda dentro del canvas");

    p.plano = PLANO_XY;
    calculador.calcularMalla(p, malla, mensaje);
    vector<Primitiva> xy = escena.construir(p, malla, 900, 600);
    comprobar(contar(xy, PRIM_POLIGONO) == 0, "espira en XY: B sale/entra del plano, solo simbolos");
    comprobar(contar(xy, PRIM_CIRCULO) > 100, "espira en XY: dibuja puntos y cruces");

    p = parametrosEjemplo(CABLE_RECTO);
    calculador.calcularMalla(p, malla, mensaje);
    vector<Primitiva> recto = escena.construir(p, malla, 900, 600);
    comprobar(contar(recto, PRIM_POLIGONO) == 0, "cable recto en XY: solo simbolos (B perpendicular)");

    p = parametrosEjemplo(BOBINA);
    calculador.calcularMalla(p, malla, mensaje);
    comprobar(todoDentro(escena.construir(p, malla, 300, 250), 300, 250), "bobina en canvas chico: todo dentro");
    comprobar(todoDentro(escena.construir(p, malla, 1400, 900), 1400, 900), "bobina en canvas grande: todo dentro");

    p.numeroVueltas = 1000;
    p.plano = PLANO_YZ;
    calculador.calcularMalla(p, malla, mensaje);
    vector<Primitiva> muchas = escena.construir(p, malla, 900, 600);
    comprobar(muchas.size() < 5000, "bobina de 1000 vueltas: no dibuja una marca por vuelta");
}

int PruebasInterfaz::ejecutar() {
    cout << "MagneSim - Pruebas de la logica de interfaz (Hito 2)" << endl << endl;
    probarValidacion();
    probarEspira();
    probarCableRecto();
    probarBobina();
    probarExclusion();
    probarMalla();
    probarEscena();
    cout << endl << total - fallas << " de " << total << " pruebas pasan" << endl;
    if (fallas == 0) {
        cout << "RESULTADO GLOBAL: PASA" << endl;
    } else {
        cout << "RESULTADO GLOBAL: FALLA" << endl;
    }
    return fallas;
}

int main() {
    PruebasInterfaz pruebas;
    if (pruebas.ejecutar() == 0) {
        return 0;
    }
    return 1;
}
