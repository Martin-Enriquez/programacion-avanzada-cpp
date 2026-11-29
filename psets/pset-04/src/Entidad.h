#ifndef INVASORES_ENTIDAD_H
#define INVASORES_ENTIDAD_H

#include "Grilla.h"
#include "Vector2D.h"

class Dibujable {
public:
    virtual ~Dibujable() = default;
    virtual void dibujar(Grilla<char>& pantalla) const = 0;
};

class Colisionable {
public:
    virtual ~Colisionable() = default;
    virtual Vector2D posicion() const noexcept = 0;
    virtual void recibir_impacto(int danio = 1) = 0;
    virtual bool esta_destruido() const noexcept = 0;
};

class Entidad : public Dibujable, public Colisionable {
public:
    explicit Entidad(Vector2D pos, int vidas = 1)
        : pos_(pos), vidas_(vidas) {}

    ~Entidad() override = default;

    Vector2D posicion() const noexcept override {
        return pos_;
    }

    void establecer_posicion(Vector2D nueva_pos) noexcept {
        pos_ = nueva_pos;
    }

    int vidas() const noexcept {
        return vidas_;
    }

    void recibir_impacto(int danio = 1) override {
        if (danio > 0) {
            vidas_ -= danio;
            if (vidas_ < 0) {
                vidas_ = 0;
            }
        }
    }

    bool esta_destruido() const noexcept override {
        return vidas_ <= 0;
    }

protected:
    void establecer_vidas(int nuevas_vidas) noexcept {
        vidas_ = nuevas_vidas;
    }

private:
    Vector2D pos_{};
    int vidas_ = 1;
};

#endif