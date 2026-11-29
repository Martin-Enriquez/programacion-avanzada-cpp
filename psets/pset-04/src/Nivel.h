#ifndef INVASORES_NIVEL_H
#define INVASORES_NIVEL_H

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "Enemigo.h"
#include "FabricaEnemigos.h"
#include "Grilla.h"
#include "Vector2D.h"

class Nivel {
public:
    static constexpr int ANCHO = 60;
    static constexpr int MAX_FILAS = 18;
    static constexpr char CARACTER_EXTRA = fabrica_enemigos::CARACTER_OSCILADOR;

    explicit Nivel(const std::vector<std::string>& filas)
        : filas_(filas), bunkers_(ANCHO, MAX_FILAS) {
        if (filas.empty() || static_cast<int>(filas.size()) > MAX_FILAS) {
            throw std::invalid_argument("cantidad de filas invalida");
        }

        for (int y = 0; y < static_cast<int>(filas.size()); ++y) {
            const std::string& fila = filas[static_cast<std::size_t>(y)];
            if (static_cast<int>(fila.size()) != ANCHO) {
                throw std::invalid_argument("fila de largo distinto a 60");
            }
            for (int x = 0; x < ANCHO; ++x) {
                char c = fila[static_cast<std::size_t>(x)];
                if (c == ' ') {
                    continue;
                }
                if (c == '#') {
                    bunkers_.at(x, y) = 3;
                } else if (fabrica_enemigos::es_tipo_conocido(c)) {
                    enemigos_iniciales_.push_back(std::make_pair(c, Vector2D{x, y}));
                } else {
                    throw std::invalid_argument("caracter desconocido en el nivel");
                }
            }
        }
    }

    Nivel(const Nivel&) = delete;
    Nivel& operator=(const Nivel&) = delete;

    Nivel(Nivel&&) noexcept = default;
    Nivel& operator=(Nivel&&) noexcept = default;

    int num_filas() const noexcept { return static_cast<int>(filas_.size()); }
    const std::vector<std::string>& filas() const noexcept { return filas_; }
    const Grilla<int>& bunkers() const noexcept { return bunkers_; }
    const std::vector<std::pair<char, Vector2D>>& enemigos_iniciales() const noexcept {
        return enemigos_iniciales_;
    }

private:
    std::vector<std::string> filas_;
    Grilla<int> bunkers_;
    std::vector<std::pair<char, Vector2D>> enemigos_iniciales_;
};

#endif