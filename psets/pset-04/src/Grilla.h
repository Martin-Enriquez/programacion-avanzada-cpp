#ifndef INVASORES_GRILLA_H
#define INVASORES_GRILLA_H

#include <stdexcept>
#include <utility>

template <typename T>
class Grilla {
public:
    Grilla(int ancho, int alto)
        : ancho_(ancho), alto_(alto), datos_(nullptr) {
        if (ancho_ <= 0 || alto_ <= 0) {
            throw std::invalid_argument("dimensiones de grilla invalidas");
        }
        datos_ = new T[static_cast<std::size_t>(ancho_) * static_cast<std::size_t>(alto_)]{};
    }

    ~Grilla() {
        delete[] datos_;
    }

    Grilla(const Grilla&) = delete;
    Grilla& operator=(const Grilla&) = delete;

    Grilla(Grilla&& otro) noexcept
        : ancho_(otro.ancho_), alto_(otro.alto_), datos_(otro.datos_) {
        otro.ancho_ = 0;
        otro.alto_ = 0;
        otro.datos_ = nullptr;
    }

    Grilla& operator=(Grilla&& otro) noexcept {
        if (this != &otro) {
            delete[] datos_;
            ancho_ = otro.ancho_;
            alto_ = otro.alto_;
            datos_ = otro.datos_;
            otro.ancho_ = 0;
            otro.alto_ = 0;
            otro.datos_ = nullptr;
        }
        return *this;
    }

    int ancho() const noexcept { return ancho_; }
    int alto() const noexcept { return alto_; }
    bool vacia() const noexcept { return datos_ == nullptr || ancho_ <= 0 || alto_ <= 0; }

    T& at(int x, int y) {
        validar_rango(x, y);
        return datos_[indice(x, y)];
    }

    const T& at(int x, int y) const {
        validar_rango(x, y);
        return datos_[indice(x, y)];
    }

private:
    int ancho_ = 0;
    int alto_ = 0;
    T* datos_ = nullptr;

    void validar_rango(int x, int y) const {
        if (vacia() || x < 0 || x >= ancho_ || y < 0 || y >= alto_) {
            throw std::out_of_range("indice fuera de rango en Grilla");
        }
    }

    std::size_t indice(int x, int y) const noexcept {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(ancho_) + static_cast<std::size_t>(x);
    }
};

#endif