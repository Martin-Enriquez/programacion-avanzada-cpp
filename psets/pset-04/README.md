# Invasores

Juego de naves en la terminal, hecho en C++20 para el PSet 4 de Programación
Avanzada.

## Cómo compilar

Requiere CMake 3.16+ y g++ (todo viene en el devcontainer del curso). Desde
`psets/pset-04/`:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Genera tres ejecutables:

| Ejecutable | Qué es |
|---|---|
| `./build/invasores` | El juego |
| `./build/simulacion` | La misma lógica sin terminal, con dos hilos |
| `./build/pruebas` | Las pruebas de GoogleTest |

Pruebas:

```
ctest --test-dir build --output-on-failure
```

Con sanitizers (las carpetas `build*` no se suben al repositorio):

```
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCON_SANITIZERS=ON   # ASan + UBSan
cmake --build build-asan
./build-asan/simulacion
ctest --test-dir build-asan

cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug -DCON_TSAN=ON         # ThreadSanitizer
cmake --build build-tsan
./build-tsan/simulacion
ctest --test-dir build-tsan
```

`CON_SANITIZERS` y `CON_TSAN` no se pueden activar a la vez.

## Cómo jugar

Ejecuta `./build/invasores`. El campo mide 60 × 20; tu nave (`A`) empieza en la
fila 19 con 3 vidas. Hay 3 oleadas; al destruir todos los enemigos de una
empieza la siguiente. Pierdes si te quedas sin vidas o si un enemigo llega a la
fila 19.

| Tecla | Acción |
|---|---|
| `a` / `A` | Mover a la izquierda |
| `d` / `D` | Mover a la derecha |
| espacio | Disparar (cadencia de 5 cuadros) |
| `r` / `R` | Con la partida terminada, empezar otra |
| `q` / `Q` | Salir; imprime el resumen de la sesión |

Símbolos: `|` tu disparo, `!` disparo enemigo, `#` `+` `.` búnker con 3, 2 y 1
de resistencia, `W` Raso, `M` Zigzag, `N`/`n` Nodriza, `P`/`p` Oscilador.

## Mi extensión: el Oscilador (`P`)

Un enemigo nuevo que se dibuja `P` y pasa a `p` después del primer impacto.

| Atributo | Valor |
|---|---|
| Vidas | 2 |
| Puntos | 40 (se suman al perder la última vida) |
| Movimiento | Cada 4 cuadros avanza una columna. Después de 6 avances seguidos baja una fila y cambia de dirección. Si la columna siguiente queda fuera del campo, cambia de dirección sin avanzar ni bajar y la cuenta vuelve a 0. Empieza hacia la derecha |
| Disparo | Cada 20 cuadros |

Aparece en las oleadas 1, 2 y 3. Para agregarlo no cambió `Juego`: solo la clase
`Oscilador` (en `Enemigo.h`) y `src/FabricaEnemigos.h`, que es el único lugar
donde un carácter del nivel se convierte en un enemigo.

## Estructura

```
src/
├── terminal.h          entrada/salida de la terminal (dado, solo lo incluye main.cpp)
├── main.cpp            ModoTerminal, hilo del teclado y ciclo del juego
├── simulacion.cpp      3000 cuadros con un hilo que envía un guion de 2600 teclas
├── Juego.h / .cpp      la partida completa
├── Oleadas.h           las tres oleadas (las usan main y simulacion)
├── FabricaEnemigos.h   carácter del nivel -> enemigo
├── Enemigo.h           Enemigo, EnemigoRaso, EnemigoZigzag, Nodriza, Oscilador
├── Entidad.h           Dibujable, Colisionable, Entidad
├── NaveJugador.h  Proyectil.h  Arma.h
├── Nivel.h  Marcador.h  Estadisticas.h
├── ColaDeComandos.h    cola protegida por mutex
├── Grilla.h            Grilla<T> con RAII y movimiento
└── Vector2D.h
tests/
├── pruebas_hito.cpp    Vector2D, Grilla, Nivel y enemigos
└── pruebas_juego.cpp   Arma, Marcador, estadísticas, cola con hilos, fábrica y Juego
DISENO.md               tres decisiones de diseño
```