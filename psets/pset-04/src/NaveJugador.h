#ifndef INVASORES_NAVE_JUGADOR_H
#define INVASORES_NAVE_JUGADOR_H

#include <memory>
#include "Arma.h"
#include "Entidad.h"
#include "Proyectil.h"

class NaveJugador : public Entidad {
public:
    static constexpr int ANCHO_CAMPO = 60;
    static constexpr int FILA_NAVE = 19;
    static constexpr int COL_INICIAL = 30;
    static constexpr int VIDAS_INICIALES = 3;

    explicit NaveJugador(int cadencia_arma = 5)
        : Entidad(Vector2D{COL_INICIAL, FILA_NAVE}, VIDAS_INICIALES), arma_(cadencia_arma) {}

    const Arma& arma() const noexcept { return arma_; }
    Arma& arma() noexcept { return arma_; }

    void mover_izquierda() noexcept {
        if (esta_destruido()) {
            return;
        }
        int nueva_x = posicion().x - 1;
        if (nueva_x >= 0) {
            establecer_posicion(Vector2D{nueva_x, FILA_NAVE});
        }
    }

    void mover_derecha() noexcept {
        if (esta_destruido()) {
            return;
        }
        int nueva_x = posicion().x + 1;
        if (nueva_x < ANCHO_CAMPO) {
            establecer_posicion(Vector2D{nueva_x, FILA_NAVE});
        }
    }

    std::unique_ptr<Proyectil> disparar(int cuadro_referencia) {
        if (esta_destruido() || !arma_.intentar_disparar(cuadro_referencia)) {
            return nullptr;
        }
        Vector2D pos = posicion();
        return std::make_unique<Proyectil>(Vector2D{pos.x, FILA_NAVE - 1}, true);
    }

    void reiniciar_partida() noexcept {
        establecer_posicion(Vector2D{COL_INICIAL, FILA_NAVE});
        establecer_vidas(VIDAS_INICIALES);
        arma_.reiniciar();
    }

    void dibujar(Grilla<char>& pantalla) const override {
        if (!esta_destruido()) {
            pantalla.at(posicion().x, FILA_NAVE) = 'A';
        }
    }

private:
    Arma arma_;
};

#endif