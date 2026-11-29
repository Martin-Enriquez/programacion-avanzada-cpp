// La misma logica del juego, sin terminal, para correrla con sanitizers.
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

#include "ColaDeComandos.h"
#include "Juego.h"
#include "Oleadas.h"

namespace {

constexpr int CUADROS = 3000;
constexpr int REPETICIONES_DEL_GUION = 100;

// Guion fijo: movimientos (minusculas y mayusculas), disparos, una tecla
// desconocida y 'r'. No incluye 'q' para que se jueguen los 3000 cuadros.
// 26 teclas * 100 repeticiones = 2600 teclas (>= 2000).
std::string crear_guion() {
    const std::string patron = "dddd d aaaa a  D D Aaa xr ";
    std::string guion;
    guion.reserve(patron.size() * REPETICIONES_DEL_GUION);
    for (int i = 0; i < REPETICIONES_DEL_GUION; ++i) {
        guion += patron;
    }
    return guion;
}

}  // namespace

int main() {
    ColaDeComandos cola;
    std::atomic<int> enviadas{0};
    int procesadas = 0;

    Juego juego(oleadas::crear_oleadas());

    const std::string guion = crear_guion();
    std::thread hilo_guion([&cola, &enviadas, &guion]() {
        for (char tecla : guion) {
            cola.push(tecla);
            enviadas.fetch_add(1);
        }
    });

    try {
        for (int cuadro = 0; cuadro < CUADROS; ++cuadro) {
            for (char tecla : cola.drenar()) {
                juego.aplicar_tecla(tecla);
                ++procesadas;
            }
            juego.avanzar_cuadro();
        }
    } catch (...) {
        hilo_guion.join();  // nunca destruir un std::thread sin unir
        throw;
    }

    hilo_guion.join();
    for (char tecla : cola.drenar()) {
        juego.aplicar_tecla(tecla);
        ++procesadas;
    }

    const int total_enviadas = enviadas.load();
    const bool cuadra = (total_enviadas == procesadas);

    std::cout << "Teclas enviadas: " << total_enviadas << "\n"
              << "Teclas procesadas: " << procesadas << "\n"
              << "Partidas terminadas: " << juego.partidas_terminadas() << "\n"
              << "Oleada actual: " << juego.oleada_actual() << "\n"
              << (cuadra ? "Cuadra" : "No cuadra") << "\n";
    return cuadra ? 0 : 1;
}
