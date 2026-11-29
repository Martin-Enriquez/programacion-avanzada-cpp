#ifndef INVASORES_ENEMIGO_H
#define INVASORES_ENEMIGO_H

#include <optional>
#include "Entidad.h"

class Enemigo : public Entidad {
public:
    static constexpr int ANCHO_CAMPO = 60;
    static constexpr int ALTO_CAMPO = 20;

    Enemigo(Vector2D pos_inicial, int vidas)
        : Entidad(pos_inicial, vidas), col_inicial_(pos_inicial.x) {}

    ~Enemigo() override = default;

    int columna_inicial() const noexcept { return col_inicial_; }

    virtual void actualizar(int cuadro) = 0;
    virtual std::optional<Vector2D> intentar_disparar(int cuadro) const = 0;
    virtual int puntos() const noexcept = 0;

protected:
    static bool dentro_x(int x) noexcept {
        return x >= 0 && x < ANCHO_CAMPO;
    }

private:
    int col_inicial_ = 0;
};

class EnemigoRaso : public Enemigo {
public:
    explicit EnemigoRaso(Vector2D pos_inicial)
        : Enemigo(pos_inicial, 1) {}

    void actualizar(int cuadro) override {
        if (esta_destruido() || cuadro <= 0 || (cuadro % 10) != 0) {
            return;
        }
        Vector2D pos = posicion();
        int siguiente_x = pos.x + dir_x_;
        if (!dentro_x(siguiente_x)) {
            dir_x_ = -dir_x_;
            establecer_posicion(Vector2D{pos.x, pos.y + 1});
        } else {
            establecer_posicion(Vector2D{siguiente_x, pos.y});
        }
    }

    std::optional<Vector2D> intentar_disparar(int cuadro) const override {
        if (esta_destruido() || cuadro <= 0) {
            return std::nullopt;
        }
        if (((cuadro + columna_inicial()) % 60) == 0) {
            return Vector2D{posicion().x, posicion().y + 1};
        }
        return std::nullopt;
    }

    int puntos() const noexcept override { return 10; }

    void dibujar(Grilla<char>& pantalla) const override {
        if (!esta_destruido()) {
            pantalla.at(posicion().x, posicion().y) = 'W';
        }
    }

private:
    int dir_x_ = 1;
};

class EnemigoZigzag : public Enemigo {
public:
    explicit EnemigoZigzag(Vector2D pos_inicial)
        : Enemigo(pos_inicial, 1) {}

    void actualizar(int cuadro) override {
        if (esta_destruido() || cuadro <= 0 || (cuadro % 5) != 0) {
            return;
        }
        Vector2D pos = posicion();
        int siguiente_x = pos.x + dir_x_;
        if (!dentro_x(siguiente_x)) {
            dir_x_ = -dir_x_;
            avances_en_dir_ = 0;
            return;
        }

        establecer_posicion(Vector2D{siguiente_x, pos.y});
        ++avances_en_dir_;

        if (avances_en_dir_ >= 4) {
            avances_en_dir_ = 0;
            dir_x_ = -dir_x_;
            establecer_posicion(Vector2D{posicion().x, posicion().y + 1});
        }
    }

    std::optional<Vector2D> intentar_disparar(int /*cuadro*/) const override {
        return std::nullopt;
    }

    int puntos() const noexcept override { return 20; }

    void dibujar(Grilla<char>& pantalla) const override {
        if (!esta_destruido()) {
            pantalla.at(posicion().x, posicion().y) = 'M';
        }
    }

private:
    int dir_x_ = 1;
    int avances_en_dir_ = 0;
};

class Nodriza : public Enemigo {
public:
    explicit Nodriza(Vector2D pos_inicial)
        : Enemigo(pos_inicial, 3) {}

    void actualizar(int cuadro) override {
        if (esta_destruido() || cuadro <= 0 || (cuadro % 3) != 0) {
            return;
        }
        Vector2D pos = posicion();
        int siguiente_x = pos.x + dir_x_;
        if (!dentro_x(siguiente_x)) {
            dir_x_ = -dir_x_;
            siguiente_x = pos.x + dir_x_;
        }
        if (dentro_x(siguiente_x)) {
            establecer_posicion(Vector2D{siguiente_x, pos.y});
        }
    }

    std::optional<Vector2D> intentar_disparar(int cuadro) const override {
        if (esta_destruido() || cuadro <= 0 || (cuadro % 15) != 0) {
            return std::nullopt;
        }
        return Vector2D{posicion().x, posicion().y + 1};
    }

    int puntos() const noexcept override { return 100; }

    void dibujar(Grilla<char>& pantalla) const override {
        if (!esta_destruido()) {
            pantalla.at(posicion().x, posicion().y) = (vidas() == 3) ? 'N' : 'n';
        }
    }

private:
    int dir_x_ = 1;
};

class Oscilador : public Enemigo {
public:
    explicit Oscilador(Vector2D pos_inicial)
        : Enemigo(pos_inicial, 2) {}

    void actualizar(int cuadro) override {
        if (esta_destruido() || cuadro <= 0 || (cuadro % 4) != 0) {
            return;
        }
        Vector2D pos = posicion();
        int siguiente_x = pos.x + dir_x_;
        if (!dentro_x(siguiente_x)) {
            dir_x_ = -dir_x_;
            avances_ = 0;
            return;
        }

        establecer_posicion(Vector2D{siguiente_x, pos.y});
        ++avances_;

        if (avances_ >= 6) {
            avances_ = 0;
            dir_x_ = -dir_x_;
            establecer_posicion(Vector2D{posicion().x, posicion().y + 1});
        }
    }

    std::optional<Vector2D> intentar_disparar(int cuadro) const override {
        if (esta_destruido() || cuadro <= 0 || (cuadro % 20) != 0) {
            return std::nullopt;
        }
        return Vector2D{posicion().x, posicion().y + 1};
    }

    int puntos() const noexcept override { return 40; }

    void dibujar(Grilla<char>& pantalla) const override {
        if (!esta_destruido()) {
            pantalla.at(posicion().x, posicion().y) = (vidas() >= 2) ? 'P' : 'p';
        }
    }

private:
    int dir_x_ = 1;
    int avances_ = 0;
};

#endif