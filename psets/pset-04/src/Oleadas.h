#ifndef INVASORES_OLEADAS_H
#define INVASORES_OLEADAS_H

#include <string>
#include <vector>

#include "Nivel.h"

// Las oleadas del juego. Las usan main.cpp y simulacion.cpp, asi la
// simulacion prueba exactamente lo que se juega.
namespace oleadas {

using Mapa = std::vector<std::string>;

inline Mapa mapa_vacio() {
    return Mapa(Nivel::MAX_FILAS, std::string(Nivel::ANCHO, ' '));
}

inline void poner(Mapa& mapa, int fila, int columna, char caracter) {
    mapa.at(static_cast<std::size_t>(fila)).at(static_cast<std::size_t>(columna)) = caracter;
}

// Bunker de 2 celdas de ancho por 2 de alto con la esquina en (columna, fila).
inline void poner_bunker(Mapa& mapa, int fila, int columna) {
    for (int dy = 0; dy < 2; ++dy) {
        for (int dx = 0; dx < 2; ++dx) {
            poner(mapa, fila + dy, columna + dx, '#');
        }
    }
}

inline Mapa oleada_1() {
    Mapa m = mapa_vacio();
    for (int col = 10; col <= 48; col += 6) {
        poner(m, 1, col, 'W');
        poner(m, 3, col, 'M');
    }
    poner(m, 5, 15, Nivel::CARACTER_EXTRA);
    poner(m, 5, 35, Nivel::CARACTER_EXTRA);
    poner(m, 0, 29, 'N');
    for (int b = 12; b <= 46; b += 16) {
        poner_bunker(m, 15, b);
    }
    return m;
}

inline Mapa oleada_2() {
    Mapa m = mapa_vacio();
    for (int col = 8; col <= 50; col += 6) {
        poner(m, 1, col, 'M');
        poner(m, 3, col, Nivel::CARACTER_EXTRA);
    }
    poner(m, 0, 18, 'N');
    poner(m, 0, 40, 'N');
    for (int b = 14; b <= 44; b += 15) {
        poner(m, 16, b, '#');
        poner(m, 16, b + 1, '#');
    }
    return m;
}

inline Mapa oleada_3() {
    Mapa m = mapa_vacio();
    poner(m, 0, 10, 'N');
    poner(m, 0, 49, 'N');
    for (int col = 12; col <= 48; col += 12) {
        poner(m, 2, col, Nivel::CARACTER_EXTRA);
    }
    for (int col = 9; col <= 51; col += 14) {
        poner(m, 4, col, 'M');
    }
    for (int col = 6; col <= 54; col += 8) {
        poner(m, 6, col, 'W');
    }
    for (int b = 8; b <= 44; b += 18) {
        poner_bunker(m, 14, b);
    }
    return m;
}

// Construye y valida las tres oleadas (Nivel lanza invalid_argument si
// alguna esta mal formada).
inline std::vector<Nivel> crear_oleadas() {
    std::vector<Nivel> niveles;
    niveles.emplace_back(oleada_1());
    niveles.emplace_back(oleada_2());
    niveles.emplace_back(oleada_3());
    return niveles;
}

}  // namespace oleadas

#endif
