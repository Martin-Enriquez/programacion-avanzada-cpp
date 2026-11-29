#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "ColaDeComandos.h"
#include "Juego.h"
#include "Nivel.h"

namespace {

std::vector<Nivel> crear_niveles_simulacion() {
    std::vector<std::string> mapa(Nivel::MAX_FILAS, std::string(Nivel::ANCHO, ' '));
    mapa[0][8] = 'W';
    mapa[0][18] = 'M';
    mapa[0][28] = 'N';
    mapa[0][38] = Nivel::CARACTER_EXTRA;

    mapa[1][12] = '#';
    mapa[1][13] = '#';
    mapa[1][30] = '#';

    std::vector<Nivel> niveles;
    niveles.push_back(Nivel(mapa));
    return niveles;
}

}  // namespace

int main() {
    ColaDeComandos cola;
    std::atomic<bool> productor_listo{false};

    std::thread hilo_entrada([&cola, &productor_listo]() {
        const std::string secuencia = "ad d a  d  a  da q";
        for (char c : secuencia) {
            cola.push(c);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        productor_listo.store(true);
    });

    Juego juego(crear_niveles_simulacion());
    int cuadros_ejecutados = 0;
    const int max_cuadros = 120;

    while (cuadros_ejecutados < max_cuadros && !juego.debe_salir()) {
        for (char tecla : cola.drenar()) {
            juego.aplicar_tecla(tecla);
        }
        juego.avanzar_cuadro();
        ++cuadros_ejecutados;
        if (productor_listo.load() && cola.vacia() && cuadros_ejecutados >= 30) {
            juego.aplicar_tecla('q');
        }
    }

    hilo_entrada.join();

    std::cout << "Simulacion completada: " << cuadros_ejecutados
              << " cuadros | puntos=" << juego.puntaje_actual() << "\n";
    return 0;
}