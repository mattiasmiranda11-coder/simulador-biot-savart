#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <vector>

#include "CanvasWidget.hpp"
#include "View3DWidget.hpp"
#include "geometria/EspiraCircular.hpp"
#include "geometria/fisica/BiotSavartSolver.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Simulación inicial de demostración (Espira circular en el plano XY)
    const double corriente = 10.0; // 10 A
    const double radio = 0.25;     // 0.25 m
    const double limite = 0.60;    // ±0.60 m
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
    ventana.setWindowTitle("MagneSim - Simulador Biot-Savart (Vista 2D / 3D)");
    ventana.resize(960, 680);
    ventana.setCentralWidget(tabs);
    ventana.show();

    return app.exec();
}