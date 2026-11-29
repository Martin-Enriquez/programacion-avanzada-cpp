#ifndef INVASORES_VECTOR2D_H
#define INVASORES_VECTOR2D_H

#include <ostream>

struct Vector2D {
    int x = 0;
    int y = 0;

    constexpr Vector2D() = default;
    constexpr Vector2D(int x_val, int y_val) : x(x_val), y(y_val) {}

    constexpr Vector2D operator+(const Vector2D& otro) const {
        return Vector2D{x + otro.x, y + otro.y};
    }

    constexpr bool operator==(const Vector2D& otro) const {
        return x == otro.x && y == otro.y;
    }

    constexpr bool operator!=(const Vector2D& otro) const {
        return !(*this == otro);
    }
};

inline std::ostream& operator<<(std::ostream& os, const Vector2D& v) {
    return os << '(' << v.x << ", " << v.y << ')';
}

#endif