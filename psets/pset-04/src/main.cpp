#include <atomic>
#include <iostream>
#include <optional>
#include <string>
#include <thread>

#include "ColaDeComandos.h"
#include "Estadisticas.h"
#include "Juego.h"
#include "Oleadas.h"
#include "terminal.h"

namespace {

// RAII: el constructor activa el modo crudo y el destructor restaura la
// terminal, tambien cuando una excepcion atraviesa el bloque donde vive.
class ModoTerminal {
public:
    ModoTerminal() { activarModoCrudo(); }
    ~ModoTerminal() { restaurarTerminal(); }

    ModoTerminal(const ModoTerminal&) = delete;
    ModoTerminal& operator=(const ModoTerminal&) = delete;
};

// Hilo del teclado. Su destructor avisa con el atomic<bool> y hace join(),
// asi el join ocurre en todos los caminos: fin normal, excepcion del ciclo
// del juego o excepcion al construir el Juego.
class HiloTeclado {
public:
    explicit HiloTeclado(ColaDeComandos& cola)
        : cola_(cola), hilo_(&HiloTeclado::bucle, this) {}

    ~HiloTeclado() { detener(); }

    HiloTeclado(const HiloTeclado&) = delete;
    HiloTeclado& operator=(const HiloTeclado&) = delete;

    void detener() {
        ejecutando_.store(false);
        if (hilo_.joinable()) {
            hilo_.join();
        }
    }

private:
    void bucle() {
        while (ejecutando_.load()) {
            std::optional<char> tecla = leerTecla(25);
            if (tecla.has_value()) {
                cola_.push(*tecla);
            }
        }
    }

    ColaDeComandos& cola_;
    std::atomic<bool> ejecutando_{true};
    std::thread hilo_;  // el ultimo miembro: arranca cuando todo lo demas existe
};

// irAlInicio() no borra: sin esto quedan restos de lineas mas largas del
// cuadro anterior. Borra el resto de cada linea y lo que sobre de pantalla.
std::string con_borrado_de_resto(const std::string& texto) {
    std::string salida;
    salida.reserve(texto.size() + 128);
    for (char c : texto) {
        if (c == '\n') {
            salida += "\033[K";
        }
        salida += c;
    }
    salida += "\033[K\033[J";
    return salida;
}

void imprimir_resumen(const EstadisticasCuadros& tiempos, std::optional<int> mejor) {
    std::cout << "Cuadros: " << tiempos.cuadros() << "\n"
              << "Promedio por cuadro: " << tiempos.promedio() << " us\n"
              << "Peor cuadro: " << tiempos.peor().value_or(0) << " us\n"
              << "Cuadros sobre 16,7 ms: " << tiempos.sobre(16700) << "\n";
    if (mejor.has_value()) {
        std::cout << "Mejor puntaje: " << *mejor << "\n";
    } else {
        std::cout << "Mejor puntaje: ninguna partida terminada\n";
    }
}

}  // namespace

int main() {
    EstadisticasCuadros tiempos;
    std::optional<int> mejor;

    try {
        // Orden de declaracion = inverso del orden de destruccion: primero se
        // detiene el hilo del teclado y despues se restaura la terminal.
        ModoTerminal modo;
        ColaDeComandos cola;
        HiloTeclado teclado(cola);
        Juego juego(oleadas::crear_oleadas());

        limpiarPantalla();
        while (!juego.debe_salir()) {
            const long long inicio = microsegundos();

            for (char tecla : cola.drenar()) {
                juego.aplicar_tecla(tecla);
            }
            juego.avanzar_cuadro();

            irAlInicio();
            std::cout << con_borrado_de_resto(juego.renderizar_texto()) << std::flush;

            tiempos.registrar(microsegundos() - inicio);
            esperarMilisegundos(50);
        }
        mejor = juego.mejor_puntaje();
    } catch (const std::exception& ex) {
        // Ya se unio el hilo y se restauro la terminal al salir del bloque try.
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    // Ya con la terminal restaurada.
    imprimir_resumen(tiempos, mejor);
    return 0;
}