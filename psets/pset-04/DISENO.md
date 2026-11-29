# Decisiones de diseño

## 1. Contenedores de enemigos y proyectiles

**Elegí** dos `std::vector`: `std::vector<std::unique_ptr<Enemigo>>` y
`std::vector<std::unique_ptr<Proyectil>>`, ambos atributos de `Juego`. Los
destruidos se retiran en `limpiar_destruidos()` con el idioma *erase-remove*:
`erase(remove_if(...), end())`. `remove_if` mueve los vivos al principio y un
solo `erase` corta la cola, así que nunca hay un iterador usado después de
invalidarse. Los puntos se suman antes, en un paso aparte.

**Descarté** (a) borrar dentro del `for` con `erase(it)`, porque invalida `it` y
es comportamiento indefinido; (b) `std::list`, que borra en O(1) con un
iterador, pero con pocos cientos de elementos pierde contra el vector por
localidad de caché y no aporta nada; (c) un único contenedor de `Entidad`,
porque `Enemigo` tiene `actualizar`, `intentar_disparar` y `puntos`, y
`Proyectil` tiene `avanzar`: con uno solo habría que preguntar el tipo
(`dynamic_cast`), justo lo que el enunciado prohíbe.

## 2. El candado de `ColaDeComandos`

**Elegí** un `std::mutex` con un `std::lock_guard` en cada operación (`push`,
`pop`, `drenar`, `vacia`). Protege el `std::queue<char>`, que el hilo del
teclado escribe mientras el hilo del juego lo lee. `drenar()` toma el candado
una sola vez y vacía toda la cola, en vez de un candado por tecla. El mutex es
`mutable` para que `vacia() const` pueda bloquearlo.

**Sin el candado** habría una carrera de datos: `std::queue` usa un `deque`
con punteros internos, y un `push` a medias que coincide con un `pop` puede
perder o duplicar teclas, corromper el contenedor y caerse; ThreadSanitizer lo
reporta. **Descarté** un `std::atomic<char>` de una sola celda (pierde teclas si
se escriben dos antes de leer) y una cola sin candado (compleja y propensa a
errores). No usé `condition_variable` porque el juego consulta la cola una vez
por cuadro y nunca necesita dormir esperando.

## 3. Dueños de memoria

**Elegí** `std::unique_ptr` para todo lo que tiene un solo dueño: cada enemigo
y cada proyectil pertenece a un vector de `Juego`. `NaveJugador::disparar` y
`fabrica_enemigos::crear` devuelven un `unique_ptr` y `Juego` lo recibe con
`std::move`, así el traspaso de propiedad se ve en el código. Como `Enemigo`
tiene destructor virtual, borrar por el puntero a la base es correcto. Los
punteros crudos (`const Dibujable*`) solo son vistas sin propiedad dentro de una
función. El único `new[]`/`delete[]` está en `Grilla<T>`, con RAII y movimiento.

**No usé `std::shared_ptr`** en ningún lugar: nadie comparte la propiedad de un
enemigo o un proyectil. Sería más lento (contador atómico), ocultaría quién
manda sobre cada objeto y permitiría ciclos. Un `shared_ptr` se justificaría
solo si dos objetos tuvieran que mantener vivo a un tercero.