#ifndef INVASORES_FABRICA_ENEMIGOS_H
#define INVASORES_FABRICA_ENEMIGOS_H

#include <memory>
#include <stdexcept>

#include "Enemigo.h"
#include "Vector2D.h"

// Unico lugar donde un caracter del nivel se convierte en un enemigo.
// Para agregar un enemigo nuevo: una clase derivada de Enemigo, su caracter
// aqui y una linea en es_tipo_conocido() y en crear(). Juego no cambia.
namespace fabrica_enemigos {

constexpr char CARACTER_OSCILADOR = 'P';  // la extension

inline bool es_tipo_conocido(char tipo) noexcept {
    return tipo == 'W' || tipo == 'M' || tipo == 'N' || tipo == CARACTER_OSCILADOR;
}

inline std::unique_ptr<Enemigo> crear(char tipo, Vector2D pos) {
    switch (tipo) {
        case 'W':
            return std::make_unique<EnemigoRaso>(pos);
        case 'M':
            return std::make_unique<EnemigoZigzag>(pos);
        case 'N':
            return std::make_unique<Nodriza>(pos);
        case CARACTER_OSCILADOR:
            return std::make_unique<Oscilador>(pos);
        default:
            throw std::invalid_argument("tipo de enemigo desconocido");
    }
}

}  // namespace fabrica_enemigos

#endif