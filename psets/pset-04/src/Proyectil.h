#ifndef INVASORES_PROYECTIL_H
#define INVASORES_PROYECTIL_H

#include "Entidad.h"

class Proyectil : public Entidad {
public:
    Proyectil(Vector2D pos, bool de_jugador)
        : Entidad(pos, 1), de_jugador_(de_jugador) {}

    bool es_de_jugador() const noexcept { return de_jugador_; }

    void avanzar() noexcept {
        if (esta_destruido()) {
            return;
        }
        Vector2D pos = posicion();
        int dy = de_jugador_ ? -1 : 1;
        establecer_posicion(Vector2D{pos.x, pos.y + dy});
    }

    void dibujar(Grilla<char>& pantalla) const override {
        if (esta_destruido()) {
            return;
        }
        Vector2D pos = posicion();
        if (pos.x >= 0 && pos.x < pantalla.ancho() && pos.y >= 0 && pos.y < pantalla.alto()) {
            pantalla.at(pos.x, pos.y) = de_jugador_ ? '|' : '!';
        }
    }

private:
    bool de_jugador_ = true;
};

#endif