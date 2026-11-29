#ifndef INVASORES_MARCADOR_H
#define INVASORES_MARCADOR_H

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <vector>

class Marcador {
public:
    int puntaje_actual() const noexcept { return puntaje_actual_; }

    const std::vector<int>& puntajes_terminados() const noexcept {
        return puntajes_terminados_;
    }

    void sumar_puntos(int pts) {
        if (pts < 0) {
            throw std::invalid_argument("no se pueden sumar puntos negativos");
        }
        puntaje_actual_ += pts;
    }

    void reiniciar_partida_actual() noexcept {
        puntaje_actual_ = 0;
    }

    void registrar_partida_terminada() {
        puntajes_terminados_.push_back(puntaje_actual_);
        puntaje_actual_ = 0;
    }

    std::optional<int> mejor_puntaje() const noexcept {
        if (puntajes_terminados_.empty()) {
            return std::nullopt;
        }
        auto it = std::max_element(puntajes_terminados_.begin(), puntajes_terminados_.end());
        return *it;
    }

private:
    int puntaje_actual_ = 0;
    std::vector<int> puntajes_terminados_;
};

#endif