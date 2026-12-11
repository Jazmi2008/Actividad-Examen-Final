/*
 * Kusi Nan - pruebas experimentales (benchmark)
 *
 * Genera mapas aleatorios con semillas fijas (los resultados se pueden repetir),
 * ejecuta los algoritmos y mide tiempos, operaciones y calidad de las soluciones.
 *
 * Uso:
 *   ./benchmark resultados/resultados.csv
 *
 * Experimentos:
 *   A) voraz, exhaustiva y programacion dinamica con 6 a 11 lugares
 *   B) voraz contra programacion dinamica con 12 a 18 lugares
 *   C) mapas grandes (100 a 2000 lugares): Dijkstra desde cada lugar + voraz
 *   D) calidad del voraz segun el tiempo disponible
 *   E) peor caso (tiempo de sobra): operaciones medidas contra las de la teoria
 */
#include "kusi_nan.hpp"
#include <cmath>

// ---------------------------------------------------------------------------
// Generador de numeros pseudoaleatorios simple (igual en todos los sistemas)
// ---------------------------------------------------------------------------
struct Rng {
    unsigned long long s;
    Rng(unsigned long long semilla) : s(semilla * 6364136223846793005ULL + 1442695040888963407ULL) {}
    unsigned siguiente() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return (unsigned)(s >> 33);
    }
    int entre(int a, int b) { return a + (int)(siguiente() % (unsigned)(b - a + 1)); }
};

// Mapa aleatorio con n lugares mas el inicio: visita de 15 a 90 min, interes de 1 a 10,
// un camino que conecta cada lugar con alguno anterior y n caminos extra de 2 a 25 min.
// tiempo = factor * (suma de visitas + 15 * n)   (si factor < 0, tiempo de sobra)
Mapa generarMapa(int n, double factor, unsigned semilla) {
    Rng rng(semilla);
    Mapa m;
    m.lugares.resize(n + 1);
    m.grafo.resize(n + 1);
    m.inicio = 0;
    m.lugares[0].nombre = "inicio";
    m.lugares[0].visita = -1;
    m.lugares[0].interes = -1;
    long long sumaVisitas = 0;
    for (int i = 1; i <= n; i++) {
        m.lugares[i].nombre = "L" + to_string(i);
        m.lugares[i].visita = rng.entre(15, 90);
        m.lugares[i].interes = rng.entre(1, 10);
        sumaVisitas += m.lugares[i].visita;
    }
    for (int i = 1; i <= n; i++) {
        int j = rng.entre(0, i - 1);
        int w = rng.entre(2, 25);
        Arista a = {j, w}, b = {i, w};
        m.grafo[i].push_back(a);
        m.grafo[j].push_back(b);
    }
    for (int k = 0; k < n; k++) {
        int u = rng.entre(0, n), v = rng.entre(0, n);
        if (u == v) continue;
        int w = rng.entre(2, 25);
        Arista a = {v, w}, b = {u, w};
        m.grafo[u].push_back(a);
        m.grafo[v].push_back(b);
    }
    if (factor < 0) m.tiempoTotal = 1000000;
    else m.tiempoTotal = (int)(factor * (double)(sumaVisitas + 15LL * n));
    if (m.tiempoTotal < 1) m.tiempoTotal = 1;
    return m;
}

// Promedio de varias ejecuciones hasta acumular unos milisegundos (para tiempos muy cortos).
template <class F>
double tiempoMedio(F f) {
    int reps = 0;
    double total = 0;
    Reloj::time_point t0 = Reloj::now();
    do {
        f();
        reps++;
        total = milisegundos(t0, Reloj::now());
    } while (total < 3.0 && reps < 200000);
    return total / reps;
}

Instancia instanciaDe(const Mapa& m) {
    vector<bool> alc = bfsAlcanzables(m);
    return construirInstancia(m, alc);
}

long long teoriaExhaustiva(int n) {      // suma de n!/(n-k)! para k = 0..n
    long long total = 0, termino = 1;
    total += 1;
    for (int k = 1; k <= n; k++) {
        termino *= (n - k + 1);
        total += termino;
    }
    return total;
}

long long teoriaDP(int n) { return (long long)n * (n - 1) * (1LL << (n - 2)); }

FILE* csv = 0;

int main(int argc, char* argv[]) {
    string ruta = (argc >= 2) ? argv[1] : "resultados/resultados.csv";
    csv = fopen(ruta.c_str(), "w");
    if (!csv) { cout << "No se pudo crear " << ruta << endl; return 1; }
    fprintf(csv, "experimento,n,mapas,factor,voraz_ms,exhaustiva_ms,dp_ms,voraz_ops,exhaustiva_ops,dp_ops,"
                 "pct_optimo,calidad_media,calidad_minima,dijkstra_ms,teoria_exhaustiva,teoria_dp\n");

    cout << "Kusi Nan - pruebas experimentales (semillas fijas, resultados repetibles)" << endl << endl;

    // ------------------------------------------------------------------ A
    cout << "=== A) Los tres algoritmos (n = 6 a 11 lugares, factor de tiempo 0.4) ===" << endl;
    printf("%3s %6s | %10s %12s %9s | %9s %12s %8s | %7s %8s\n", "n", "mapas", "voraz(ms)", "exhaust.(ms)", "DP(ms)",
           "voraz ops", "exhaust. ops", "DP ops", "%optimo", "calidad");
    int totalMapas = 0, mapasOk = 0;
    for (int n = 6; n <= 11; n++) {
        int mapas = (n <= 9) ? 20 : 10;
        double sv = 0, se = 0, sd = 0, ov = 0, oe = 0, od = 0, cal = 0;
        int optimos = 0;
        for (int k = 0; k < mapas; k++) {
            Mapa m = generarMapa(n, 0.4, 1000 * n + k);
            Instancia in = instanciaDe(m);
            Resultado rv = voraz(in), re = exhaustiva(in), rd = programacionDinamica(in);
            sv += tiempoMedio([&] { voraz(in); });
            se += tiempoMedio([&] { exhaustiva(in); });
            sd += tiempoMedio([&] { programacionDinamica(in); });
            ov += rv.operaciones; oe += re.operaciones; od += rd.operaciones;
            if (rv.puntos == rd.puntos) optimos++;
            cal += (rd.puntos > 0) ? (double)rv.puntos / rd.puntos : 1.0;
            totalMapas++;
            if (re.puntos == rd.puntos && rutaValida(in, rv) && rutaValida(in, re) && rutaValida(in, rd)) mapasOk++;
        }
        printf("%3d %6d | %10.4f %12.4f %9.4f | %9.0f %12.0f %8.0f | %6.0f%% %8.3f\n", n, mapas, sv / mapas, se / mapas, sd / mapas,
               ov / mapas, oe / mapas, od / mapas, 100.0 * optimos / mapas, cal / mapas);
        fprintf(csv, "A,%d,%d,0.4,%.5f,%.5f,%.5f,%.1f,%.1f,%.1f,%.1f,%.4f,,,,\n", n, mapas, sv / mapas, se / mapas, sd / mapas,
                ov / mapas, oe / mapas, od / mapas, 100.0 * optimos / mapas, cal / mapas);
    }
    printf("Verificacion: en %d de %d mapas la exhaustiva y la programacion dinamica dieron el mismo puntaje y todas las rutas fueron validas.\n\n",
           mapasOk, totalMapas);

    // ------------------------------------------------------------------ B
    cout << "=== B) Voraz contra programacion dinamica (n = 12 a 18 lugares, factor 0.4) ===" << endl;
    printf("%3s %6s | %10s %9s | %14s | %7s %8s %9s\n", "n", "mapas", "voraz(ms)", "DP(ms)", "transiciones DP", "%optimo", "calidad", "cal.min");
    int tamB[] = {12, 14, 16, 18};
    int mapB[] = {10, 10, 5, 5};
    for (int t = 0; t < 4; t++) {
        int n = tamB[t], mapas = mapB[t];
        double sv = 0, sd = 0, od = 0, cal = 0, calMin = 1e9;
        int optimos = 0;
        for (int k = 0; k < mapas; k++) {
            Mapa m = generarMapa(n, 0.4, 5000 * n + k);
            Instancia in = instanciaDe(m);
            Resultado rv = voraz(in), rd = programacionDinamica(in);
            sv += tiempoMedio([&] { voraz(in); });
            sd += rd.ms;
            od += rd.operaciones;
            if (rv.puntos == rd.puntos) optimos++;
            double c = (rd.puntos > 0) ? (double)rv.puntos / rd.puntos : 1.0;
            cal += c;
            if (c < calMin) calMin = c;
        }
        printf("%3d %6d | %10.4f %9.3f | %15.0f | %6.0f%% %8.3f %9.3f\n", n, mapas, sv / mapas, sd / mapas, od / mapas,
               100.0 * optimos / mapas, cal / mapas, calMin);
        fprintf(csv, "B,%d,%d,0.4,%.5f,,%.5f,,,%.1f,%.1f,%.4f,%.4f,,,\n", n, mapas, sv / mapas, sd / mapas, od / mapas,
                100.0 * optimos / mapas, cal / mapas, calMin);
    }
    cout << endl;

    // ------------------------------------------------------------------ C
    cout << "=== C) Mapas grandes (n = 100 a 2000 lugares, factor 0.4) ===" << endl;
    printf("%5s %6s | %22s %10s | %18s\n", "n", "mapas", "Dijkstra c/lugar (ms)", "voraz(ms)", "candidatos revisados");
    int tamC[] = {100, 200, 500, 1000, 2000};
    for (int t = 0; t < 5; t++) {
        int n = tamC[t], mapas = 3;
        double sdij = 0, sv = 0, ov = 0;
        for (int k = 0; k < mapas; k++) {
            Mapa m = generarMapa(n, 0.4, 9000 + n + k);
            vector<bool> alc = bfsAlcanzables(m);
            Reloj::time_point t0 = Reloj::now();
            Instancia in = construirInstancia(m, alc);
            sdij += milisegundos(t0, Reloj::now());
            Resultado rv = voraz(in);
            sv += tiempoMedio([&] { voraz(in); });
            ov += rv.operaciones;
        }
        printf("%5d %6d | %22.3f %10.4f | %18.0f\n", n, mapas, sdij / mapas, sv / mapas, ov / mapas);
        fprintf(csv, "C,%d,%d,0.4,%.5f,,,%.1f,,,,,,%.4f,,\n", n, mapas, sv / mapas, ov / mapas, sdij / mapas);
    }
    cout << endl;

    // ------------------------------------------------------------------ D
    cout << "=== D) Calidad del voraz segun el tiempo disponible (n = 10, 100 mapas por factor) ===" << endl;
    printf("%7s %6s | %13s %9s %10s\n", "factor", "mapas", "voraz=optimo", "calidad", "peor caso");
    double factores[] = {0.2, 0.4, 0.6, 0.8, 1.0};
    for (int f = 0; f < 5; f++) {
        int mapas = 100, optimos = 0;
        double cal = 0, calMin = 1e9;
        for (int k = 0; k < mapas; k++) {
            Mapa m = generarMapa(10, factores[f], 20000 + k);
            Instancia in = instanciaDe(m);
            Resultado rv = voraz(in), rd = programacionDinamica(in);
            if (rv.puntos == rd.puntos) optimos++;
            double c = (rd.puntos > 0) ? (double)rv.puntos / rd.puntos : 1.0;
            cal += c;
            if (c < calMin) calMin = c;
        }
        printf("%7.1f %6d | %12.0f%% %8.1f%% %9.1f%%\n", factores[f], mapas, 100.0 * optimos / mapas, 100.0 * cal / mapas, 100.0 * calMin);
        fprintf(csv, "D,10,%d,%.1f,,,,,,,%.1f,%.4f,%.4f,,,\n", mapas, factores[f], 100.0 * optimos / mapas, cal / mapas, calMin);
    }
    cout << endl;

    // ------------------------------------------------------------------ E
    cout << "=== E) Peor caso con tiempo de sobra (teoria contra experimento) ===" << endl;
    printf("%3s | %15s %16s | %15s %16s | %13s %9s\n", "n", "nodos exhaust.", "teoria suma n!/(n-k)!", "transiciones DP", "teoria n(n-1)2^(n-2)",
           "exhaust.(ms)", "DP(ms)");
    for (int n = 5; n <= 10; n++) {
        Mapa m = generarMapa(n, -1, 777 + n);
        Instancia in = instanciaDe(m);
        Resultado re = exhaustiva(in), rd = programacionDinamica(in);
        printf("%3d | %15.0f %16.0f | %15.0f %16.0f | %13.4f %9.4f\n", n, (double)re.operaciones, (double)teoriaExhaustiva(n), (double)rd.operaciones, (double)teoriaDP(n), re.ms, rd.ms);
        fprintf(csv, "E,%d,1,inf,,%.5f,%.5f,,%.0f,%.0f,,,,,%.0f,%.0f\n", n, re.ms, rd.ms, (double)re.operaciones, (double)rd.operaciones, (double)teoriaExhaustiva(n), (double)teoriaDP(n));
    }
    cout << endl << "Resultados guardados en " << ruta << endl;
    fclose(csv);
    return 0;
}
