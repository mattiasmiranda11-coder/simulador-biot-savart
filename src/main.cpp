#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "CanvasWidget.hpp"
#include "View3DWidget.hpp"
#include "geometria/EspiraCircular.hpp"
#include "geometria/fisica/BiotSavartSolver.hpp"

class SimuladorWindow final : public QMainWindow {
public:
    SimuladorWindow() {
        setWindowTitle(QStringLiteral("Simulador Biot-Savart"));
        resize(1100, 700);
        auto* central = new QWidget(this);
        auto* root = new QVBoxLayout(central);
        auto* controls = new QHBoxLayout();
        corriente_ = new QDoubleSpinBox(central);
        corriente_->setRange(-1000.0, 1000.0);
        corriente_->setValue(1.0);
        corriente_->setSuffix(QStringLiteral(" A"));
        radio_ = new QDoubleSpinBox(central);
        radio_->setRange(0.05, 5.0);
        radio_->setValue(0.5);
        radio_->setSuffix(QStringLiteral(" m"));
        limite_ = new QDoubleSpinBox(central);
        limite_->setRange(0.1, 10.0);
        limite_->setValue(1.5);
        limite_->setSuffix(QStringLiteral(" m"));
        resolucion_ = new QSpinBox(central);
        resolucion_->setRange(5, 41);
        resolucion_->setSingleStep(2);
        resolucion_->setValue(17);
        plano_ = new QComboBox(central);
        plano_->addItems({QStringLiteral("XY"), QStringLiteral("XZ"), QStringLiteral("YZ")});
        auto addControl = [controls](const QString& name, QWidget* widget) {
            controls->addWidget(new QLabel(name));
            controls->addWidget(widget);
        };
        addControl(QStringLiteral("Corriente"), corriente_);
        addControl(QStringLiteral("Radio de espira"), radio_);
        addControl(QStringLiteral("Límite de vista"), limite_);
        addControl(QStringLiteral("Malla"), resolucion_);
        addControl(QStringLiteral("Plano"), plano_);
        auto* calculate = new QPushButton(QStringLiteral("Calcular"), central);
        controls->addWidget(calculate);
        root->addLayout(controls);
        auto* tabs = new QTabWidget(central);
        canvas_ = new CanvasWidget(tabs);
        view3d_ = new View3DWidget(tabs);
        tabs->addTab(canvas_, QStringLiteral("Campo 2D"));
        tabs->addTab(view3d_, QStringLiteral("Vista 3D"));
        root->addWidget(tabs, 1);
        setCentralWidget(central);
        connect(calculate, &QPushButton::clicked, this, [this] { calcular(); });
        connect(plano_, &QComboBox::currentIndexChanged, this, [this] { calcular(); });
        calcular();
    }

private:
    void calcular() {
        const double current = corriente_->value();
        const double radius = radio_->value();
        const double limit = limite_->value();
        const int n = resolucion_->value();
        EspiraCircular loop(current, radius, std::max(64, n * 8));
        const std::vector<Segmento> segments = loop.generarSegmentos(std::max(64, n * 8));
        const PlanoObservacion planes[] = {PlanoObservacion::XY, PlanoObservacion::XZ, PlanoObservacion::YZ};
        const PlanoFlecha arrowPlanes[] = {PlanoFlecha::XY, PlanoFlecha::XZ, PlanoFlecha::YZ};
        const auto index = static_cast<std::size_t>(plano_->currentIndex());
        canvas_->setPlanoObservacion(planes[index]);
        canvas_->setLimitesFisicos(-limit, limit, -limit, limit);
        canvas_->setSegmentosConductor(segments, current);
        std::vector<MuestraCampo2D> samples;
        samples.reserve(static_cast<std::size_t>(n * n));
        BiotSavartSolver solver;
        const double step = 2.0 * limit / static_cast<double>(n - 1);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const double u = -limit + i * step;
                const double v = -limit + j * step;
                Vector3D point{};
                if (index == 0) point = {u, v, 0.0};
                else if (index == 1) point = {u, 0.0, v};
                else point = {0.0, u, v};
                samples.push_back({point, solver.calcularCampo(segments, current, point)});
            }
        }
        canvas_->setMuestrasCampo(samples);
        view3d_->setDatosSimulacion(segments, current, limit, samples);
        statusBar()->showMessage(QStringLiteral("Malla calculada: %1 muestras; arrastra la vista 3D para rotar y usa la rueda para zoom.").arg(samples.size()));
    }

    QDoubleSpinBox* corriente_ = nullptr;
    QDoubleSpinBox* radio_ = nullptr;
    QDoubleSpinBox* limite_ = nullptr;
    QSpinBox* resolucion_ = nullptr;
    QComboBox* plano_ = nullptr;
    CanvasWidget* canvas_ = nullptr;
    View3DWidget* view3d_ = nullptr;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    SimuladorWindow window;
    window.show();
    return app.exec();
}
