#ifndef INVASORES_ESTADISTICAS_H
#define INVASORES_ESTADISTICAS_H

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <vector>

// Tiempos de cada cuadro, en microsegundos. No depende de la terminal.
class EstadisticasCuadros {
public:
    void registrar(long long microsegundos) {
        if (microsegundos < 0) {
            throw std::invalid_argument("tiempo de cuadro negativo");
        }
        tiempos_.push_back(microsegundos);
    }

    std::size_t cuadros() const noexcept { return tiempos_.size(); }

    long long promedio() const {
        if (tiempos_.empty()) {
            return 0;
        }
        long long total = std::accumulate(tiempos_.begin(), tiempos_.end(), 0LL);
        return total / static_cast<long long>(tiempos_.size());
    }

    std::optional<long long> peor() const {
        if (tiempos_.empty()) {
            return std::nullopt;
        }
        return *std::max_element(tiempos_.begin(), tiempos_.end());
    }

    std::size_t sobre(long long limite_us) const {
        return static_cast<std::size_t>(
            std::count_if(tiempos_.begin(), tiempos_.end(),
                          [limite_us](long long t) { return t > limite_us; }));
    }

private:
    std::vector<long long> tiempos_;
};

#endif