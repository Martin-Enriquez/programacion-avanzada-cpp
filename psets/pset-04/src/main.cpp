#include <atomic>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "ColaDeComandos.h"
#include "Juego.h"
#include "Nivel.h"
#include "terminal.h"

namespace {

class GuardiaTerminalCruda {
public:
    GuardiaTerminalCruda() {
        activarModoCrudo();
    }
    ~GuardiaTerminalCruda() {
        restaurarTerminal();
    }

    GuardiaTerminalCruda(const GuardiaTerminalCruda&) = delete;
    GuardiaTerminalCruda& operator=(const GuardiaTerminalCruda&) = delete;
};

std::vector<Nivel> crear_niveles_juego() {
    std::vector<std::string> oleada1(Nivel::MAX_FILAS, std::string(Nivel::ANCHO, ' '));
    for (int col = 10; col <= 48; col += 6) {
        oleada1[1][static_cast<std::size_t>(col)] = 'W';
        oleada1[3][static_cast<std::size_t>(col)] = 'M';
    }
    oleada1[5][15] = Nivel::CARACTER_EXTRA;
    oleada1[5][35] = Nivel::CARACTER_EXTRA;
    oleada1[0][29] = 'N';

    for (int b = 12; b <= 46; b += 16) {
        oleada1[15][static_cast<std::size_t>(b)] = '#';
        oleada1[15][static_cast<std::size_t>(b + 1)] = '#';
        oleada1[16][static_cast<std::size_t>(b)] = '#';
        oleada1[16][static_cast<std::size_t>(b + 1)] = '#';
    }

    std::vector<std::string> oleada2(Nivel::MAX_FILAS, std::string(Nivel::ANCHO, ' '));
    for (int col = 8; col <= 50; col += 6) {
        oleada2[1][static_cast<std::size_t>(col)] = 'M';
        oleada2[3][static_cast<std::size_t>(col)] = Nivel::CARACTER_EXTRA;
    }
    oleada2[0][18] = 'N';
    oleada2[0][40] = 'N';

    for (int b = 14; b <= 44; b += 15) {
        oleada2[16][static_cast<std::size_t>(b)] = '#';
        oleada2[16][static_cast<std::size_t>(b + 1)] = '#';
    }

    std::vector<Nivel> niveles;
    niveles.push_back(Nivel(oleada1));
    niveles.push_back(Nivel(oleada2));
    return niveles;
}

}  // namespace

int main() {
    try {
        GuardiaTerminalCruda guardia_terminal;
        ColaDeComandos cola;
        std::atomic<bool> ejecutando{true};

        std::thread hilo_teclado([&cola, &ejecutando]() {
            while (ejecutando.load()) {
                auto tecla = leerTecla(25);
                if (tecla.has_value()) {
                    cola.push(*tecla);
                }
            }
        });

        Juego juego(crear_niveles_juego());
        juego.renderizar_grilla();

        while (!juego.debe_salir()) {
            for (char tecla : cola.drenar()) {
                juego.aplicar_tecla(tecla);
            }
            juego.avanzar_cuadro();

            irAlInicio();
            std::cout << juego.renderizar_texto() << std::flush;
            esperarMilisegundos(50);
        }

        ejecutando.store(false);
        hilo_teclado.join();
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}