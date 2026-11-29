#ifndef INVASORES_ARMA_H
#define INVASORES_ARMA_H

#include <optional>
#include <stdexcept>

class Arma {
public:
    explicit Arma(int cadencia = 5) {
        establecer_cadencia(cadencia);
    }

    int cadencia() const noexcept { return cadencia_; }

    void establecer_cadencia(int nueva_cadencia) {
        if (nueva_cadencia < 1) {
            throw std::invalid_argument("cadencia invalida");
        }
        cadencia_ = nueva_cadencia;
    }

    bool puede_disparar(int cuadro_actual) const noexcept {
        if (!ultimo_disparo_.has_value()) {
            return true;
        }
        return cuadro_actual >= (*ultimo_disparo_ + cadencia_);
    }

    bool intentar_disparar(int cuadro_actual) noexcept {
        if (!puede_disparar(cuadro_actual)) {
            return false;
        }
        ultimo_disparo_ = cuadro_actual;
        return true;
    }

    void reiniciar() noexcept {
        ultimo_disparo_.reset();
    }

private:
    int cadencia_ = 5;
    std::optional<int> ultimo_disparo_;
};

#endif