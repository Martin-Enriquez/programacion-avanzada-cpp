#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "Arma.h"
#include "ColaDeComandos.h"
#include "Estadisticas.h"
#include "FabricaEnemigos.h"
#include "Juego.h"
#include "Marcador.h"
#include "Nivel.h"

namespace {

using Mapa = std::vector<std::string>;

struct Celda {
    char caracter;
    int x;
    int y;
};

// Una oleada de 18 filas vacias con las celdas indicadas.
Mapa mapa_con(std::initializer_list<Celda> celdas) {
    Mapa mapa(Nivel::MAX_FILAS, std::string(Nivel::ANCHO, ' '));
    for (const Celda& c : celdas) {
        mapa.at(static_cast<std::size_t>(c.y)).at(static_cast<std::size_t>(c.x)) = c.caracter;
    }
    return mapa;
}

Juego juego_con(std::initializer_list<Mapa> oleadas) {
    std::vector<Nivel> niveles;
    for (const Mapa& mapa : oleadas) {
        niveles.emplace_back(mapa);
    }
    return Juego(std::move(niveles));
}

void avanzar(Juego& juego, int cuadros) {
    for (int i = 0; i < cuadros; ++i) {
        juego.avanzar_cuadro();
    }
}

void teclear(Juego& juego, char tecla, int veces) {
    for (int i = 0; i < veces; ++i) {
        juego.aplicar_tecla(tecla);
    }
}

int contar(const Grilla<char>& pantalla, char simbolo) {
    int n = 0;
    for (int y = 0; y < pantalla.alto(); ++y) {
        for (int x = 0; x < pantalla.ancho(); ++x) {
            if (pantalla.at(x, y) == simbolo) {
                ++n;
            }
        }
    }
    return n;
}

}  // namespace

// ---------------------------------------------------------------- Arma

TEST(ArmaTest, RespetaLaCadencia) {
    Arma arma(5);
    EXPECT_TRUE(arma.intentar_disparar(10));
    EXPECT_FALSE(arma.intentar_disparar(11));
    EXPECT_FALSE(arma.intentar_disparar(14));
    EXPECT_TRUE(arma.intentar_disparar(15));
    EXPECT_FALSE(arma.intentar_disparar(19));
    EXPECT_TRUE(arma.intentar_disparar(20));
}

TEST(ArmaTest, CadenciaMenorQueUnoLanzaExcepcion) {
    EXPECT_THROW(Arma(0), std::invalid_argument);
    EXPECT_THROW(Arma(-3), std::invalid_argument);
    EXPECT_NO_THROW(Arma(1));
}

TEST(ArmaTest, CambioInvalidoNoModificaLaCadencia) {
    Arma arma(5);
    EXPECT_THROW(arma.establecer_cadencia(0), std::invalid_argument);
    EXPECT_EQ(arma.cadencia(), 5);
    arma.establecer_cadencia(2);
    EXPECT_EQ(arma.cadencia(), 2);
}

// ------------------------------------------------------------ Marcador

TEST(MarcadorTest, SumarPuntosNegativosLanzaYNoCambiaElPuntaje) {
    Marcador marcador;
    marcador.sumar_puntos(5);
    EXPECT_THROW(marcador.sumar_puntos(-1), std::invalid_argument);
    EXPECT_EQ(marcador.puntaje_actual(), 5);
}

TEST(MarcadorTest, MejorPuntajeEstaVacioSinPartidasTerminadas) {
    Marcador marcador;
    EXPECT_FALSE(marcador.mejor_puntaje().has_value());
    marcador.sumar_puntos(40);
    EXPECT_FALSE(marcador.mejor_puntaje().has_value());
}

TEST(MarcadorTest, MejorPuntajeEsElMayorDeLasPartidasTerminadas) {
    Marcador marcador;
    marcador.sumar_puntos(30);
    marcador.registrar_partida_terminada();
    marcador.sumar_puntos(50);
    marcador.registrar_partida_terminada();
    marcador.sumar_puntos(10);
    marcador.registrar_partida_terminada();
    ASSERT_TRUE(marcador.mejor_puntaje().has_value());
    EXPECT_EQ(*marcador.mejor_puntaje(), 50);
    EXPECT_EQ(marcador.puntaje_actual(), 0);
}

// ----------------------------------------------------- EstadisticasCuadros

TEST(EstadisticasTest, SinCuadrosNoHayPeorYElPromedioEsCero) {
    EstadisticasCuadros e;
    EXPECT_EQ(e.cuadros(), 0u);
    EXPECT_EQ(e.promedio(), 0);
    EXPECT_FALSE(e.peor().has_value());
    EXPECT_EQ(e.sobre(16700), 0u);
}

TEST(EstadisticasTest, PromedioPeorYCuadrosSobreElLimite) {
    EstadisticasCuadros e;
    for (long long t : {100LL, 300LL, 200LL, 17000LL}) {
        e.registrar(t);
    }
    EXPECT_EQ(e.cuadros(), 4u);
    EXPECT_EQ(e.promedio(), 4400);
    ASSERT_TRUE(e.peor().has_value());
    EXPECT_EQ(*e.peor(), 17000);
    EXPECT_EQ(e.sobre(16700), 1u);
    EXPECT_THROW(e.registrar(-1), std::invalid_argument);
    EXPECT_EQ(e.cuadros(), 4u);
}

// ------------------------------------------------------ ColaDeComandos

TEST(ColaDeComandosTest, SacaEnOrdenYDevuelveVacioSiNoHayTeclas) {
    ColaDeComandos cola;
    EXPECT_FALSE(cola.pop().has_value());
    cola.push('a');
    cola.push('d');
    EXPECT_EQ(cola.pop(), std::optional<char>('a'));
    EXPECT_EQ(cola.pop(), std::optional<char>('d'));
    EXPECT_FALSE(cola.pop().has_value());
    EXPECT_TRUE(cola.vacia());
}

TEST(ColaDeComandosTest, DosHilosAgreganALaVezSinPerderTeclas) {
    ColaDeComandos cola;
    constexpr int POR_HILO = 5000;
    auto productor = [&cola](char tecla) {
        for (int i = 0; i < POR_HILO; ++i) {
            cola.push(tecla);
        }
    };
    std::thread uno(productor, 'a');
    std::thread dos(productor, 'd');
    uno.join();
    dos.join();

    std::vector<char> teclas = cola.drenar();
    EXPECT_EQ(teclas.size(), static_cast<std::size_t>(2 * POR_HILO));
    EXPECT_EQ(std::count(teclas.begin(), teclas.end(), 'a'), POR_HILO);
    EXPECT_EQ(std::count(teclas.begin(), teclas.end(), 'd'), POR_HILO);
    EXPECT_TRUE(cola.vacia());
}

TEST(ColaDeComandosTest, UnConsumidorConcurrenteRecibeTodasLasTeclas) {
    ColaDeComandos cola;
    constexpr int POR_HILO = 5000;
    auto productor = [&cola](char tecla) {
        for (int i = 0; i < POR_HILO; ++i) {
            cola.push(tecla);
        }
    };
    std::thread uno(productor, 'a');
    std::thread dos(productor, 'd');

    int recibidas = 0;
    const auto limite = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (recibidas < 2 * POR_HILO && std::chrono::steady_clock::now() < limite) {
        if (cola.pop().has_value()) {
            ++recibidas;
        } else {
            std::this_thread::yield();
        }
    }
    uno.join();
    dos.join();
    EXPECT_EQ(recibidas, 2 * POR_HILO);
    EXPECT_TRUE(cola.vacia());
}

// -------------------------------------------------- FabricaEnemigos

TEST(FabricaEnemigosTest, CreaCadaTipoYRechazaLosDesconocidos) {
    for (char tipo : {'W', 'M', 'N', 'P'}) {
        EXPECT_TRUE(fabrica_enemigos::es_tipo_conocido(tipo));
        std::unique_ptr<Enemigo> e = fabrica_enemigos::crear(tipo, Vector2D{3, 4});
        ASSERT_NE(e, nullptr);
        EXPECT_EQ(e->posicion(), (Vector2D{3, 4}));
    }
    EXPECT_FALSE(fabrica_enemigos::es_tipo_conocido('Z'));
    EXPECT_THROW(fabrica_enemigos::crear('Z', Vector2D{0, 0}), std::invalid_argument);
}

// --------------------------------------------------------------- Juego

TEST(JuegoTest, ProyectilDestruyeEnemigoYSumaSusPuntos) {
    // La nave esta en la columna 30. El disparo nace en (30, 18) y sube una
    // fila por cuadro: despues del cuadro 8 esta en la fila 10.
    Juego juego = juego_con({mapa_con({{'W', 30, 10}, {'W', 5, 0}})});
    juego.aplicar_tecla(' ');

    avanzar(juego, 7);
    EXPECT_TRUE(juego.buscar_enemigo_en(Vector2D{30, 10}).has_value());
    EXPECT_EQ(juego.puntaje_actual(), 0);

    juego.avanzar_cuadro();
    EXPECT_FALSE(juego.buscar_enemigo_en(Vector2D{30, 10}).has_value());
    EXPECT_EQ(juego.puntaje_actual(), 10);
    EXPECT_TRUE(juego.buscar_enemigo_en(Vector2D{5, 0}).has_value());
    EXPECT_EQ(juego.estado(), EstadoPartida::EnCurso);
}

TEST(JuegoTest, ProyectilEnemigoLeQuitaUnaVidaALaNave) {
    // Un Raso en la columna 57 dispara en el cuadro 3 ((3 + 57) % 60 == 0);
    // el proyectil nace en (57, 18) y llega a la nave en el cuadro 4.
    Juego juego = juego_con({mapa_con({{'W', 57, 17}})});
    teclear(juego, 'd', 27);  // la nave pasa de la columna 30 a la 57

    avanzar(juego, 3);
    EXPECT_EQ(juego.nave().posicion(), (Vector2D{57, 19}));
    EXPECT_EQ(juego.vidas_nave(), 3);

    juego.avanzar_cuadro();
    EXPECT_EQ(juego.vidas_nave(), 2);
    EXPECT_EQ(juego.estado(), EstadoPartida::EnCurso);
}

TEST(JuegoTest, AlDestruirTodosLosEnemigosEmpiezaLaOleadaSiguiente) {
    Juego juego = juego_con({mapa_con({{'W', 30, 10}}), mapa_con({{'W', 10, 2}})});
    EXPECT_EQ(juego.oleada_actual(), 1);
    juego.aplicar_tecla(' ');

    avanzar(juego, 7);
    EXPECT_EQ(juego.oleada_actual(), 1);

    juego.avanzar_cuadro();
    EXPECT_EQ(juego.oleada_actual(), 2);
    EXPECT_EQ(juego.estado(), EstadoPartida::EnCurso);
    EXPECT_EQ(juego.puntaje_actual(), 10);
    EXPECT_EQ(juego.vidas_nave(), 3);
    EXPECT_TRUE(juego.buscar_enemigo_en(Vector2D{10, 2}).has_value());
}

TEST(JuegoTest, GanarLaUltimaOleadaTerminaLaPartida) {
    Juego juego = juego_con({mapa_con({{'W', 30, 10}})});
    juego.aplicar_tecla(' ');
    avanzar(juego, 8);

    EXPECT_EQ(juego.estado(), EstadoPartida::Ganada);
    EXPECT_EQ(juego.partidas_terminadas(), 1);
    ASSERT_TRUE(juego.mejor_puntaje().has_value());
    EXPECT_EQ(*juego.mejor_puntaje(), 10);
}

TEST(JuegoTest, LaPartidaTerminaCuandoUnEnemigoLlegaALaFila19) {
    // El Zigzag baja una fila cada 4 avances (20 cuadros): 17 -> 18 en el
    // cuadro 20 y 18 -> 19 en el cuadro 40.
    Juego juego = juego_con({mapa_con({{'M', 0, 17}})});

    avanzar(juego, 39);
    EXPECT_EQ(juego.estado(), EstadoPartida::EnCurso);
    EXPECT_EQ(juego.vidas_nave(), 3);

    juego.avanzar_cuadro();
    EXPECT_EQ(juego.estado(), EstadoPartida::Perdida);
    EXPECT_EQ(juego.vidas_nave(), 0);
    EXPECT_EQ(juego.partidas_terminadas(), 1);
    ASSERT_TRUE(juego.mejor_puntaje().has_value());
    EXPECT_EQ(*juego.mejor_puntaje(), 0);
}

TEST(JuegoTest, ConLaPartidaTerminadaRReiniciaYLasDemasTeclasSeIgnoran) {
    Juego juego = juego_con({mapa_con({{'M', 0, 17}})});
    avanzar(juego, 40);
    ASSERT_EQ(juego.estado(), EstadoPartida::Perdida);

    juego.aplicar_tecla('d');
    juego.aplicar_tecla(' ');
    juego.avanzar_cuadro();
    EXPECT_EQ(juego.estado(), EstadoPartida::Perdida);
    EXPECT_EQ(contar(juego.pantalla(), '|'), 0);

    juego.aplicar_tecla('r');
    juego.avanzar_cuadro();
    EXPECT_EQ(juego.estado(), EstadoPartida::EnCurso);
    EXPECT_EQ(juego.oleada_actual(), 1);
    EXPECT_EQ(juego.vidas_nave(), 3);
    EXPECT_EQ(juego.puntaje_actual(), 0);
    EXPECT_EQ(juego.nave().posicion(), (Vector2D{30, 19}));
    EXPECT_EQ(juego.partidas_terminadas(), 1);
}

TEST(JuegoTest, LaNaveNoSaleDelCampoYSeIgnoranLasTeclasDesconocidas) {
    Juego juego = juego_con({mapa_con({{'W', 30, 0}})});
    teclear(juego, 'a', 40);
    juego.aplicar_tecla('x');
    juego.avanzar_cuadro();
    EXPECT_EQ(juego.nave().posicion(), (Vector2D{0, 19}));

    teclear(juego, 'D', 100);
    juego.avanzar_cuadro();
    EXPECT_EQ(juego.nave().posicion(), (Vector2D{59, 19}));
}

TEST(JuegoTest, LaCadenciaLimitaLosDisparos) {
    Juego juego = juego_con({mapa_con({{'W', 30, 0}})});

    teclear(juego, ' ', 2);  // dos disparos en el mismo cuadro: solo uno cuenta
    juego.avanzar_cuadro();
    EXPECT_EQ(contar(juego.pantalla(), '|'), 1);

    avanzar(juego, 4);       // cuadros 2 a 5
    juego.aplicar_tecla(' ');
    juego.avanzar_cuadro();  // cuadro 6: ya pasaron 5 cuadros desde el disparo
    EXPECT_EQ(contar(juego.pantalla(), '|'), 2);
}

TEST(JuegoTest, UnaOleadaMalFormadaSeRechazaAlConstruirElJuego) {
    std::vector<Nivel> niveles;
    EXPECT_THROW(niveles.emplace_back(Mapa{std::string(59, ' ')}), std::invalid_argument);
    EXPECT_THROW(Juego(std::move(niveles)), std::invalid_argument);  // sin oleadas
}