#include <iostream>

#ifdef MAGNESIM_HAS_QT
#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <vector>

#include "CanvasWidget.hpp"
#include "View3DWidget.hpp"
#include "geometria/EspiraCircular.hpp"
#include "geometria/fisica/BiotSavartSolver.hpp"

namespace {
int ejecutarAplicacionQt(int argc, char* argv[]) {
    QApplication app(argc, argv);

    const double corriente = 10.0;
    const double radio = 0.25;
    const double limite = 0.60;
    const int nSegmentos = 64;

    EspiraCircular espira(corriente, radio, nSegmentos);
    const std::vector<Segmento> segmentos = espira.generarSegmentos(nSegmentos);

    BiotSavartSolver solver(0.02);
    std::vector<MuestraCampo2D> muestras;

    const int pasos = 15;
    const double paso = (2.0 * limite) / (pasos - 1);
    for (int iy = 0; iy < pasos; ++iy) {
        const double y = -limite + iy * paso;
        for (int ix = 0; ix < pasos; ++ix) {
            const double x = -limite + ix * paso;
            const Vector3D punto{x, y, 0.0};
            MuestraCampo2D m;
            m.posicion = punto;
            m.campo = solver.calcularCampo(segmentos, corriente, punto);
            muestras.push_back(m);
        }
    }

    auto* canvas2D = new CanvasWidget();
    canvas2D->setPlanoObservacion(PlanoObservacion::XY);
    canvas2D->setLimitesFisicos(-limite, limite, -limite, limite);
    canvas2D->setSegmentosConductor(segmentos, corriente);
    canvas2D->setMuestrasCampo(muestras);

    auto* vista3D = new View3DWidget();
    vista3D->setDatosSimulacion(segmentos, corriente, limite, muestras);

    auto* tabs = new QTabWidget();
    tabs->addTab(canvas2D, "Vista 2D");
    tabs->addTab(vista3D, "Vista 3D");

    QMainWindow ventana;
    ventana.setWindowTitle("MagneSim - Simulador Biot-Savart");
    ventana.resize(960, 680);
    ventana.setCentralWidget(tabs);
    ventana.show();

    return app.exec();
}
} // namespace
#endif

int main(int argc, char* argv[]) {
#ifdef MAGNESIM_HAS_QT
    return ejecutarAplicacionQt(argc, argv);
#else
    (void)argc;
    (void)argv;
    std::cout << "[INFO] Inicializando Motor de Simulacion Biot-Savart...\n";
    std::cout << "[INFO] Modulo I1 (Solver): Standby\n";
    std::cout << "[INFO] Modulo I2 (Geometria): Standby\n";
    std::cout << "[INFO] Modulo I3 (Renderizado): Standby\n";
    std::cout << "[INFO] Modulo I4 (Interfaz): Standby\n";
    return 0;
#endif
}
