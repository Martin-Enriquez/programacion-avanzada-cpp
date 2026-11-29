#ifndef INVASORES_COLA_DE_COMANDOS_H
#define INVASORES_COLA_DE_COMANDOS_H

#include <mutex>
#include <optional>
#include <queue>
#include <vector>

class ColaDeComandos {
public:
    void push(char tecla) {
        std::lock_guard<std::mutex> lock(mutex_);
        cola_.push(tecla);
    }

    std::optional<char> pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (cola_.empty()) {
            return std::nullopt;
        }
        char tecla = cola_.front();
        cola_.pop();
        return tecla;
    }

    std::vector<char> drenar() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<char> teclas;
        teclas.reserve(cola_.size());
        while (!cola_.empty()) {
            teclas.push_back(cola_.front());
            cola_.pop();
        }
        return teclas;
    }

    bool vacia() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return cola_.empty();
    }

private:
    mutable std::mutex mutex_;
    std::queue<char> cola_;
};

#endif