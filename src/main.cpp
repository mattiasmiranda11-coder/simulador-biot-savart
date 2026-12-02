#include <QApplication>

#include "gui/VentanaPrincipal.hpp"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    VentanaPrincipal w;
    w.setWindowTitle("MagneSim - Simulador de Biot-Savart");
    w.resize(900, 600);
    w.show();
    return a.exec();  // espera eventos (clicks, teclas)
}
