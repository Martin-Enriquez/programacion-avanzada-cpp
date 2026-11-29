#include <gtest/gtest.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Enemigo.h"
#include "Entidad.h"
#include "Grilla.h"
#include "Nivel.h"
#include "Vector2D.h"

namespace {

std::vector<std::string> fila_valida_con(char c, int col) {
    std::string fila(60, ' ');
    fila[static_cast<std::size_t>(col)] = c;
    return {fila};
}

}  // namespace

TEST(Vector2DTest, OperadoresBasicos) {
    Vector2D a{2, 3};
    Vector2D b{4, -1};
    EXPECT_EQ(a + b, (Vector2D{6, 2}));
    EXPECT_TRUE(a == (Vector2D{2, 3}));
    EXPECT_FALSE(a == b);

    std::ostringstream oss;
    oss << a;
    EXPECT_EQ(oss.str(), "(2, 3)");
}

TEST(GrillaTest, LecturaEscrituraYExcepciones) {
    Grilla<int> g(4, 3);
    g.at(2, 1) = 7;
    EXPECT_EQ(g.at(2, 1), 7);
    EXPECT_THROW(g.at(-1, 0), std::out_of_range);
    EXPECT_THROW(g.at(4, 0), std::out_of_range);
    EXPECT_THROW(g.at(0, 3), std::out_of_range);

    EXPECT_THROW(Grilla<int>(0, 5), std::invalid_argument);
    EXPECT_THROW(Grilla<int>(5, -2), std::invalid_argument);
}

TEST(GrillaTest, MovimientoDejaOrigenVacio) {
    Grilla<char> origen(3, 2);
    origen.at(1, 1) = '#';

    Grilla<char> movida(std::move(origen));
    EXPECT_TRUE(origen.vacia());
    EXPECT_EQ(movida.at(1, 1), '#');

    Grilla<char> asignada(2, 2);
    asignada = std::move(movida);
    EXPECT_TRUE(movida.vacia());
    EXPECT_EQ(asignada.at(1, 1), '#');
}

TEST(NivelTest, ExcepcionesDeValidacion) {
    std::vector<std::string> vacio;
    EXPECT_THROW(
        {
            try {
                Nivel n(vacio);
            } catch (const std::invalid_argument& e) {
                EXPECT_STREQ(e.what(), "cantidad de filas invalida");
                throw;
            }
        },
        std::invalid_argument);

    std::vector<std::string> fila_corta(1, std::string(59, ' '));
    EXPECT_THROW(
        {
            try {
                Nivel n(fila_corta);
            } catch (const std::invalid_argument& e) {
                EXPECT_STREQ(e.what(), "fila de largo distinto a 60");
                throw;
            }
        },
        std::invalid_argument);

    EXPECT_THROW(
        {
            try {
                Nivel n(fila_valida_con('Z', 5));
            } catch (const std::invalid_argument& e) {
                EXPECT_STREQ(e.what(), "caracter desconocido en el nivel");
                throw;
            }
        },
        std::invalid_argument);
}

TEST(NivelTest, CargaValidaYBunkeres) {
    std::vector<std::string> filas(2, std::string(60, ' '));
    filas[0][10] = 'W';
    filas[1][20] = '#';

    Nivel n(filas);
    EXPECT_EQ(n.num_filas(), 2);
    EXPECT_EQ(n.bunkers().at(20, 1), 3);
    ASSERT_EQ(n.enemigos_iniciales().size(), 1u);
    EXPECT_EQ(n.enemigos_iniciales()[0].first, 'W');
    EXPECT_EQ(n.enemigos_iniciales()[0].second, (Vector2D{10, 0}));
}

TEST(EnemigoTest, RasoAvanzaYBajaEnBorde) {
    EnemigoRaso raso(Vector2D{59, 0});
    for (int c = 1; c <= 10; ++c) {
        raso.actualizar(c);
    }
    EXPECT_EQ(raso.posicion(), (Vector2D{59, 1}));
    EXPECT_EQ(raso.puntos(), 10);
}

TEST(EnemigoTest, ZigzagAvanzaYBajaCadaCuatro) {
    EnemigoZigzag zig(Vector2D{0, 1});
    for (int c = 1; c <= 20; ++c) {
        zig.actualizar(c);
    }
    EXPECT_EQ(zig.posicion(), (Vector2D{4, 2}));
    EXPECT_EQ(zig.puntos(), 20);
}

TEST(EnemigoTest, NodrizaYCaminoPolimorfico) {
    std::unique_ptr<Enemigo> nod = std::make_unique<Nodriza>(Vector2D{59, 0});
    for (int c = 1; c <= 3; ++c) {
        nod->actualizar(c);
    }
    EXPECT_EQ(nod->posicion(), (Vector2D{58, 0}));

    Grilla<char> pantalla(60, 20);
    Dibujable* dib = nod.get();
    dib->dibujar(pantalla);
    EXPECT_EQ(pantalla.at(58, 0), 'N');

    nod->recibir_impacto(1);
    dib->dibujar(pantalla);
    EXPECT_EQ(pantalla.at(58, 0), 'n');
    EXPECT_EQ(nod->puntos(), 100);
}

TEST(EnemigoTest, OsciladorExtraFunciona) {
    Oscilador osc(Vector2D{0, 2});
    for (int c = 1; c <= 4; ++c) {
        osc.actualizar(c);
    }
    EXPECT_EQ(osc.posicion(), (Vector2D{1, 2}));
    EXPECT_EQ(osc.puntos(), 40);

    Grilla<char> pantalla(60, 20);
    osc.dibujar(pantalla);
    EXPECT_EQ(pantalla.at(1, 2), 'P');
    osc.recibir_impacto(1);
    osc.dibujar(pantalla);
    EXPECT_EQ(pantalla.at(1, 2), 'p');
}
