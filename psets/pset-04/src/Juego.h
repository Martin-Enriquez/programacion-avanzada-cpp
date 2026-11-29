#ifndef INVASORES_JUEGO_H
#define INVASORES_JUEGO_H

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Enemigo.h"
#include "Grilla.h"
#include "Marcador.h"
#include "NaveJugador.h"
#include "Nivel.h"
#include "Proyectil.h"
#include "Vector2D.h"

enum class EstadoPartida {
    EnCurso,
    Ganada,
    Perdida
};

enum class AccionJuego {
    MoverIzquierda,
    MoverDerecha,
    Disparar,
    Reiniciar,
    Salir
};

class Juego {
public:
    static constexpr int ANCHO = 60;
    static constexpr int ALTO = 20;

    explicit Juego(std::vector<Nivel> niveles);

    void aplicar_tecla(char tecla);
    void avanzar_cuadro();
    void reiniciar_partida();

    bool debe_salir() const noexcept { return debe_salir_; }
    EstadoPartida estado() const noexcept { return estado_; }
    int cuadro_actual() const noexcept { return cuadro_actual_; }
    int ultimo_cuadro_completado() const noexcept { return ultimo_cuadro_completado_; }
    int oleada_actual() const noexcept { return oleada_idx_ + 1; }
    int total_oleadas() const noexcept { return static_cast<int>(niveles_.size()); }
    int partidas_terminadas() const noexcept {
        return static_cast<int>(marcador_.puntajes_terminados().size());
    }
    std::optional<int> mejor_puntaje() const noexcept { return marcador_.mejor_puntaje(); }
    int puntaje_actual() const noexcept { return marcador_.puntaje_actual(); }
    int vidas_nave() const noexcept { return nave_.vidas(); }
    const NaveJugador& nave() const noexcept { return nave_; }

    std::optional<Vector2D> buscar_enemigo_en(Vector2D pos) const;

    void renderizar_grilla();
    const Grilla<char>& pantalla() const noexcept { return pantalla_; }
    std::string renderizar_texto() const;

private:
    std::vector<Nivel> niveles_;
    std::size_t oleada_idx_ = 0;
    Grilla<int> bunkers_;
    NaveJugador nave_;
    std::vector<std::unique_ptr<Enemigo>> enemigos_;
    std::vector<std::unique_ptr<Proyectil>> proyectiles_;
    Marcador marcador_;
    Grilla<char> pantalla_;

    EstadoPartida estado_ = EstadoPartida::EnCurso;
    int cuadro_actual_ = 0;
    int ultimo_cuadro_completado_ = 0;
    bool debe_salir_ = false;
    bool partida_ya_registrada_ = false;

    std::map<char, AccionJuego> mapa_teclas_;
    std::vector<char> teclas_pendientes_;

    void inicializar_mapa_teclas();
    void cargar_oleada(std::size_t indice, bool reiniciar_jugador);
    void procesar_tecla_inmediata(char tecla);
    void resolver_colisiones();
    void limpiar_destruidos();
    void evaluar_fin_cuadro();
};

#endif