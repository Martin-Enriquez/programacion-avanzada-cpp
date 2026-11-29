#include "Juego.h"

#include <algorithm>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

bool dentro_campo(Vector2D pos) noexcept {
    return pos.x >= 0 && pos.x < Juego::ANCHO && pos.y >= 0 && pos.y < Juego::ALTO;
}

char simbolo_bunker(int resistencia) noexcept {
    if (resistencia >= 3) {
        return '#';
    }
    if (resistencia == 2) {
        return '+';
    }
    if (resistencia == 1) {
        return '.';
    }
    return ' ';
}

std::unique_ptr<Enemigo> crear_enemigo(char tipo, Vector2D pos) {
    switch (tipo) {
        case 'W':
            return std::make_unique<EnemigoRaso>(pos);
        case 'M':
            return std::make_unique<EnemigoZigzag>(pos);
        case 'N':
            return std::make_unique<Nodriza>(pos);
        case Nivel::CARACTER_EXTRA:
            return std::make_unique<Oscilador>(pos);
        default:
            throw std::invalid_argument("tipo de enemigo desconocido");
    }
}

}  // namespace

Juego::Juego(std::vector<Nivel> niveles)
    : niveles_(std::move(niveles)),
      bunkers_(ANCHO, ALTO),
      pantalla_(ANCHO, ALTO) {
    if (niveles_.empty()) {
        throw std::invalid_argument("se requiere al menos una oleada");
    }
    inicializar_mapa_teclas();
    cargar_oleada(0, true);
}

void Juego::inicializar_mapa_teclas() {
    mapa_teclas_['a'] = AccionJuego::MoverIzquierda;
    mapa_teclas_['A'] = AccionJuego::MoverIzquierda;
    mapa_teclas_['d'] = AccionJuego::MoverDerecha;
    mapa_teclas_['D'] = AccionJuego::MoverDerecha;
    mapa_teclas_[' '] = AccionJuego::Disparar;
    mapa_teclas_['r'] = AccionJuego::Reiniciar;
    mapa_teclas_['R'] = AccionJuego::Reiniciar;
    mapa_teclas_['q'] = AccionJuego::Salir;
    mapa_teclas_['Q'] = AccionJuego::Salir;
}

void Juego::cargar_oleada(std::size_t indice, bool reiniciar_jugador) {
    oleada_idx_ = indice;
    const Nivel& nivel = niveles_.at(oleada_idx_);

    bunkers_ = Grilla<int>(ANCHO, ALTO);
    int filas_nivel = nivel.num_filas();
    for (int y = 0; y < filas_nivel; ++y) {
        for (int x = 0; x < ANCHO; ++x) {
            bunkers_.at(x, y) = nivel.bunkers().at(x, y);
        }
    }

    enemigos_.clear();
    for (const auto& par : nivel.enemigos_iniciales()) {
        enemigos_.push_back(crear_enemigo(par.first, par.second));
    }

    proyectiles_.clear();

    if (reiniciar_jugador) {
        nave_.reiniciar_partida();
        marcador_.reiniciar_partida_actual();
        cuadro_actual_ = 0;
        ultimo_cuadro_completado_ = 0;
        estado_ = EstadoPartida::EnCurso;
        partida_ya_registrada_ = false;
    }
}

void Juego::reiniciar_partida() {
    cargar_oleada(0, true);
    renderizar_grilla();
}

void Juego::aplicar_tecla(char tecla) {
    teclas_pendientes_.push_back(tecla);
}

void Juego::procesar_tecla_inmediata(char tecla) {
    auto it = mapa_teclas_.find(tecla);
    if (it == mapa_teclas_.end()) {
        return;
    }

    AccionJuego accion = it->second;
    if (estado_ != EstadoPartida::EnCurso) {
        if (accion == AccionJuego::Reiniciar) {
            reiniciar_partida();
        } else if (accion == AccionJuego::Salir) {
            debe_salir_ = true;
        }
        return;
    }

    switch (accion) {
        case AccionJuego::MoverIzquierda:
            nave_.mover_izquierda();
            break;
        case AccionJuego::MoverDerecha:
            nave_.mover_derecha();
            break;
        case AccionJuego::Disparar: {
            auto nuevo_proyectil = nave_.disparar(ultimo_cuadro_completado_);
            if (nuevo_proyectil) {
                proyectiles_.push_back(std::move(nuevo_proyectil));
            }
            break;
        }
        case AccionJuego::Salir:
            debe_salir_ = true;
            break;
        case AccionJuego::Reiniciar:
            break;
    }
}

void Juego::avanzar_cuadro() {
    // 1. Aplicar teclas que llegaron desde el cuadro anterior, en orden
    std::vector<char> teclas_a_aplicar = std::move(teclas_pendientes_);
    teclas_pendientes_.clear();
    for (char tecla : teclas_a_aplicar) {
        procesar_tecla_inmediata(tecla);
        if (debe_salir_) {
            return;
        }
    }

    // 2. Aumenta en 1 el número de cuadro
    ++cuadro_actual_;

    if (estado_ == EstadoPartida::EnCurso) {
        // 3. Cada proyectil se mueve
        for (const auto& proj : proyectiles_) {
            if (!proj->esta_destruido()) {
                proj->avanzar();
            }
        }

        // 4. Cada enemigo se mueve y, si le toca, dispara
        std::vector<std::unique_ptr<Proyectil>> nuevos_disparos;
        for (const auto& enemigo : enemigos_) {
            if (enemigo->esta_destruido()) {
                continue;
            }
            enemigo->actualizar(cuadro_actual_);
            auto pos_disparo = enemigo->intentar_disparar(cuadro_actual_);
            if (pos_disparo.has_value()) {
                nuevos_disparos.push_back(std::make_unique<Proyectil>(*pos_disparo, false));
            }
        }
        for (auto& disparo : nuevos_disparos) {
            proyectiles_.push_back(std::move(disparo));
        }

        // 5. Colisiones revisadas por celda ocupada
        resolver_colisiones();

        // 6. Se retira todo lo que quedó destruido
        limpiar_destruidos();

        // 7. Evaluar derrota o paso de oleada / victoria
        evaluar_fin_cuadro();
    }

    // 8. Se dibuja el cuadro
    renderizar_grilla();
    ultimo_cuadro_completado_ = cuadro_actual_;
}

void Juego::resolver_colisiones() {
    // Proyectiles fuera del campo
    for (const auto& proj : proyectiles_) {
        if (!proj->esta_destruido() && !dentro_campo(proj->posicion())) {
            proj->recibir_impacto(1);
        }
    }

    // Proyectiles sobre búnkeres
    for (const auto& proj : proyectiles_) {
        if (proj->esta_destruido()) {
            continue;
        }
        Vector2D pos = proj->posicion();
        int resistencia = bunkers_.at(pos.x, pos.y);
        if (resistencia > 0) {
            bunkers_.at(pos.x, pos.y) = resistencia - 1;
            proj->recibir_impacto(1);
        }
    }

    // Proyectiles de la nave sobre enemigos
    for (const auto& proj : proyectiles_) {
        if (proj->esta_destruido() || !proj->es_de_jugador()) {
            continue;
        }
        Vector2D pos = proj->posicion();
        auto it_enemigo = std::find_if(
            enemigos_.begin(), enemigos_.end(),
            [pos](const std::unique_ptr<Enemigo>& e) {
                return !e->esta_destruido() && e->posicion() == pos;
            });
        if (it_enemigo != enemigos_.end()) {
            (*it_enemigo)->recibir_impacto(1);
            proj->recibir_impacto(1);
        }
    }

    // Proyectiles enemigos sobre la nave
    for (const auto& proj : proyectiles_) {
        if (proj->esta_destruido() || proj->es_de_jugador()) {
            continue;
        }
        if (!nave_.esta_destruido() && proj->posicion() == nave_.posicion()) {
            nave_.recibir_impacto(1);
            proj->recibir_impacto(1);
        }
    }

    // Enemigos sobre búnkeres o llegando a la fila 19
    for (const auto& enemigo : enemigos_) {
        if (enemigo->esta_destruido()) {
            continue;
        }
        Vector2D pos = enemigo->posicion();
        if (dentro_campo(pos) && bunkers_.at(pos.x, pos.y) > 0) {
            bunkers_.at(pos.x, pos.y) = 0;
        }
        if (pos.y >= NaveJugador::FILA_NAVE && !nave_.esta_destruido()) {
            nave_.recibir_impacto(nave_.vidas());
        }
    }
}

void Juego::limpiar_destruidos() {
    // Sumar puntos de enemigos que perdieron su última vida
    for (const auto& enemigo : enemigos_) {
        if (enemigo->esta_destruido()) {
            marcador_.sumar_puntos(enemigo->puntos());
        }
    }

    enemigos_.erase(
        std::remove_if(enemigos_.begin(), enemigos_.end(),
                       [](const std::unique_ptr<Enemigo>& e) { return e->esta_destruido(); }),
        enemigos_.end());

    proyectiles_.erase(
        std::remove_if(proyectiles_.begin(), proyectiles_.end(),
                       [](const std::unique_ptr<Proyectil>& p) { return p->esta_destruido(); }),
        proyectiles_.end());
}

void Juego::evaluar_fin_cuadro() {
    if (nave_.esta_destruido()) {
        estado_ = EstadoPartida::Perdida;
        if (!partida_ya_registrada_) {
            marcador_.registrar_partida_terminada();
            partida_ya_registrada_ = true;
        }
        return;
    }

    if (enemigos_.empty()) {
        if (oleada_idx_ + 1 < niveles_.size()) {
            cargar_oleada(oleada_idx_ + 1, false);
        } else {
            estado_ = EstadoPartida::Ganada;
            if (!partida_ya_registrada_) {
                marcador_.registrar_partida_terminada();
                partida_ya_registrada_ = true;
            }
        }
    }
}

std::optional<Vector2D> Juego::buscar_enemigo_en(Vector2D pos) const {
    auto it = std::find_if(
        enemigos_.begin(), enemigos_.end(),
        [pos](const std::unique_ptr<Enemigo>& e) {
            return !e->esta_destruido() && e->posicion() == pos;
        });
    if (it == enemigos_.end()) {
        return std::nullopt;
    }
    return (*it)->posicion();
}

void Juego::renderizar_grilla() {
    for (int y = 0; y < ALTO; ++y) {
        for (int x = 0; x < ANCHO; ++x) {
            pantalla_.at(x, y) = simbolo_bunker(bunkers_.at(x, y));
        }
    }

    for (const auto& enemigo : enemigos_) {
        const Dibujable* dib = enemigo.get();
        dib->dibujar(pantalla_);
    }

    for (const auto& proj : proyectiles_) {
        const Dibujable* dib = proj.get();
        dib->dibujar(pantalla_);
    }

    const Dibujable* dib_nave = &nave_;
    dib_nave->dibujar(pantalla_);
}

std::string Juego::renderizar_texto() const {
    std::ostringstream oss;
    int puntaje_mostrado = (estado_ == EstadoPartida::EnCurso)
                               ? marcador_.puntaje_actual()
                               : marcador_.puntajes_terminados().back();

    oss << "Puntos: " << puntaje_mostrado
        << " | Vidas: " << nave_.vidas()
        << " | Oleada: " << oleada_actual() << "/" << total_oleadas() << "\n";

    for (int y = 0; y < ALTO; ++y) {
        for (int x = 0; x < ANCHO; ++x) {
            oss << pantalla_.at(x, y);
        }
        oss << "\n";
    }

    if (estado_ == EstadoPartida::Ganada) {
        oss << "¡Ganaste! Pulsa R para reiniciar o Q para salir.";
    } else if (estado_ == EstadoPartida::Perdida) {
        oss << "Game Over. Pulsa R para reiniciar o Q para salir.";
    } else {
        oss << "Controles: A/D mover, ESPACIO disparar, Q salir";
    }

    return oss.str();
}