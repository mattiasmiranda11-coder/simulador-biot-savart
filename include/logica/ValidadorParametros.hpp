#ifndef VALIDADORPARAMETROS_HPP
#define VALIDADORPARAMETROS_HPP

#include <string>
#include <vector>

#include "logica/ParametrosSimulacion.hpp"

// RF10: valida dimensiones y coordenadas antes de calcular.
// Devuelve la lista de problemas encontrados; vacia significa "todo bien".
class ValidadorParametros {
   public:
    std::vector<std::string> validar(const ParametrosSimulacion& p) const;
    std::vector<std::string> validarPunto(double x, double y, double z) const;
};

#endif
