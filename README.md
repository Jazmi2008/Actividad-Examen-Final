# Kusi Ñan: planificador de itinerarios turísticos

Proyecto final – Análisis y Diseño de Algoritmos – Universidad de La Salle
Lenguaje: C++ (estándar C++11)

**Integrantes:** Ana Jazmin Duarte Guzman, Dayana Briyith Carrizales Salcedo,
Rafaela Valeria Paredes Segura, Selena Grisel Morales Diaz.

Kusi Ñan (en quechua, "camino feliz") recibe un mapa de lugares con tiempos de viaje y un tiempo
disponible, y arma un itinerario que **maximiza el interés total sin pasarse del tiempo**.

## Algoritmos

| Algoritmo | Estrategia | ¿Óptimo? | Complejidad (peor caso) |
|---|---|---|---|
| BFS | Recorrido por niveles (valida conectividad) | – | O(V + E) |
| Dijkstra | Voraz (matriz de tiempos mínimos) | Sí (camino mínimo) | O((V + E) log V) por origen |
| Voraz (Greedy) | Greedy | No garantizado | O(n²) |
| Búsqueda exhaustiva | Fuerza bruta + backtracking | Sí | O(n!) |
| Programación dinámica | Programación dinámica sobre subconjuntos | Sí | O(2^n · n²) |

La exhaustiva solo se ejecuta con 12 lugares o menos y la programación dinámica con 20 o menos.

## Estructura

```
src/kusi_nan.hpp     estructuras, lectura del mapa, BFS, Dijkstra y los 3 algoritmos
src/kusi_nan.cpp     programa principal (lee un mapa y arma el itinerario)
src/benchmark.cpp    pruebas experimentales (mapas aleatorios, tiempos y calidad)
datos/               mapas de ejemplo y de prueba (.txt)
resultados/          resultados del benchmark (CSV) y salidas de las ejecuciones
README.md            este archivo
```

## Cómo compilar

Se necesita un compilador de C++ (por ejemplo `g++`).

```bash
g++ -std=c++11 -O2 -Wall -o kusi_nan src/kusi_nan.cpp
g++ -std=c++11 -O2 -Wall -o benchmark src/benchmark.cpp
```

En Windows con Dev-C++: abrir `src/kusi_nan.cpp` y pulsar F9 (compilar). El programa se ejecuta desde
el Símbolo del sistema (`cmd`), parado en la carpeta que contiene `datos`.

## Cómo ejecutar

```bash
./kusi_nan datos/ejemplo_propuesta.txt              # los tres algoritmos y la comparación
./kusi_nan datos/arequipa_real.txt                  # mapa de Arequipa con 7 lugares
./kusi_nan datos/ejemplo_propuesta.txt -a voraz --pasos   # solo el voraz, mostrando cada paso
./kusi_nan datos/mapa_desconectado.txt -a voraz     # BFS avisa de un lugar aislado
./benchmark resultados/resultados.csv               # pruebas experimentales (tarda unos segundos)
```

En Windows (cmd): `kusi_nan.exe datos\ejemplo_propuesta.txt`

Opciones: `-a voraz|exhaustivo|dp|todos` (por defecto `todos`) y `--pasos` (detalle del voraz).

## Formato del archivo de entrada

Las líneas que empiezan con `#` son comentarios. Si un nombre tiene espacios, va entre comillas.

```
TIEMPO 240              # tiempo total disponible, en minutos
INICIO Plaza            # lugar de partida (no se visita)
HORA_INICIO 09:00       # opcional (por defecto 09:00)
LUGAR Museo 60 8        # nombre, minutos de visita, interés del 1 al 10
CAMINO Plaza Museo 10   # dos lugares y minutos de viaje (en ambos sentidos)
```

Si el archivo tiene un error, el programa muestra el número de línea (por ejemplo, un interés fuera
del rango 1 a 10).

## Ejemplo de salida (resumen)

```
=== COMPARACION ===
Algoritmo                Puntos  Tiempo usado  Operaciones  Tiempo (ms)
Voraz (greedy)               30           240           15        0.001
Busqueda exhaustiva          30           219          113        0.005
Programacion dinamica        30           219          150        0.004
El voraz encontro la solucion optima (30 puntos).
```

## Resultados

`resultados/resultados.csv` guarda los experimentos A a E del benchmark (los mismos que se analizan en el
informe). Los mapas se generan con semillas fijas, así que los puntajes y el número de operaciones se
repiten; los tiempos en milisegundos cambian de una computadora a otra.
