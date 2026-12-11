/*
 * Kusi Nan - Planificador de itinerarios turisticos con tiempo limitado
 * Analisis y Diseno de Algoritmos - Proyecto final
 *
 * Este archivo contiene todo lo comun del proyecto:
 *   - estructuras de datos (mapa, lugares, instancia, resultado)
 *   - lectura del archivo de entrada
 *   - BFS (lugares alcanzables) y Dijkstra (tiempos minimos de viaje)
 *   - tres formas de armar el itinerario: voraz, busqueda exhaustiva
 *     (fuerza bruta con backtracking) y programacion dinamica sobre subconjuntos
 *
 * Lo usan kusi_nan.cpp (programa principal) y benchmark.cpp (pruebas experimentales).
 */
#ifndef KUSI_NAN_HPP
#define KUSI_NAN_HPP

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <map>
#include <string>
#include <climits>
#include <cstdio>
#include <chrono>
#include <algorithm>
using namespace std;

const int INF = INT_MAX / 2;
const int MAX_EXHAUSTIVA = 12;   // la exhaustiva solo se ejecuta con 12 lugares o menos
const int MAX_DP = 20;           // la programacion dinamica, con 20 o menos

// ---------------------------------------------------------------------------
// Estructuras de datos
// ---------------------------------------------------------------------------
struct Arista {
    int destino;
    int minutos;
};

struct Lugar {
    string nombre;
    int visita;      // minutos que dura la visita (-1 si no se definio con LUGAR)
    int interes;     // puntaje de interes de 1 a 10 (-1 si no se definio)
};

struct Mapa {
    vector<Lugar> lugares;                 // el indice es el numero del vertice
    vector<vector<Arista> > grafo;         // lista de adyacencia
    map<string, int> indice;               // nombre -> vertice (solo para leer el archivo)
    int inicio;                            // vertice de partida (-1 si no se definio)
    int tiempoTotal;                       // minutos disponibles
    int horaInicio;                        // minutos desde las 00:00
    Mapa() : inicio(-1), tiempoTotal(0), horaInicio(9 * 60) {}
};

// Todo lo que necesitan los algoritmos que arman el itinerario.
struct Instancia {
    int inicio;
    int tiempoTotal;
    vector<vector<int> > D;       // D[i][j] = tiempo minimo de viaje de i a j (Dijkstra)
    vector<int> visita;           // minutos de visita de cada lugar
    vector<int> interes;          // interes de cada lugar
    vector<int> candidatos;       // lugares que se pueden visitar (alcanzables, sin el inicio)
};

struct Resultado {
    vector<int> ruta;             // lugares en el orden de visita (sin el inicio)
    int puntos;
    int tiempo;                   // minutos usados (viajes + visitas)
    long long operaciones;        // candidatos revisados / nodos / transiciones
    double ms;                    // tiempo de ejecucion
    bool ejecutado;
    string motivo;                // por que no se ejecuto (si corresponde)
    Resultado() : puntos(0), tiempo(0), operaciones(0), ms(0), ejecutado(true) {}
};

typedef chrono::steady_clock Reloj;
inline double milisegundos(Reloj::time_point a, Reloj::time_point b) {
    return chrono::duration<double, milli>(b - a).count();
}

// ---------------------------------------------------------------------------
// Lectura del archivo
// ---------------------------------------------------------------------------

// Devuelve el vertice de un nombre; si no existe todavia, lo crea.
inline int obtenerId(Mapa& m, const string& nombre) {
    map<string, int>::iterator it = m.indice.find(nombre);
    if (it != m.indice.end()) return it->second;
    int id = (int)m.lugares.size();
    Lugar l;
    l.nombre = nombre;
    l.visita = -1;
    l.interes = -1;
    m.lugares.push_back(l);
    m.grafo.push_back(vector<Arista>());
    m.indice[nombre] = id;
    return id;
}

// Lee un nombre: una palabra, o varias entre comillas ("Plaza de Armas").
inline bool leerNombre(istringstream& in, string& nombre) {
    in >> ws;
    if (in.peek() == '"') {
        in.get();
        getline(in, nombre, '"');
        return !in.eof() && !nombre.empty();
    }
    return (bool)(in >> nombre);
}

// Lee el archivo y llena el mapa. Si hay un error devuelve false y deja el mensaje.
inline bool leerMapa(const string& ruta, Mapa& m, string& error) {
    ifstream archivo(ruta.c_str());
    if (!archivo) {
        error = "No se pudo abrir el archivo '" + ruta + "'.";
        return false;
    }
    string linea;
    int numLinea = 0;
    while (getline(archivo, linea)) {
        numLinea++;
        size_t pos = linea.find('#');                 // quitar comentarios
        if (pos != string::npos) linea = linea.substr(0, pos);
        istringstream in(linea);
        string orden;
        if (!(in >> orden)) continue;                 // linea vacia
        ostringstream donde;
        donde << "Linea " << numLinea << ": ";

        if (orden == "TIEMPO") {
            if (!(in >> m.tiempoTotal) || m.tiempoTotal <= 0) {
                error = donde.str() + "TIEMPO debe ser un entero positivo.";
                return false;
            }
        } else if (orden == "INICIO") {
            string nombre;
            if (!leerNombre(in, nombre)) { error = donde.str() + "falta el nombre del lugar de INICIO."; return false; }
            m.inicio = obtenerId(m, nombre);
        } else if (orden == "HORA_INICIO") {
            int h, mi;
            char dosPuntos;
            if (!(in >> h >> dosPuntos >> mi) || dosPuntos != ':' || h < 0 || h > 23 || mi < 0 || mi > 59) {
                error = donde.str() + "HORA_INICIO debe tener el formato hh:mm.";
                return false;
            }
            m.horaInicio = h * 60 + mi;
        } else if (orden == "LUGAR") {
            string nombre;
            int visita, interes;
            if (!leerNombre(in, nombre) || !(in >> visita >> interes)) {
                error = donde.str() + "LUGAR necesita: nombre visita interes.";
                return false;
            }
            if (visita <= 0 || interes < 1 || interes > 10) {
                error = donde.str() + "la visita debe ser > 0 y el interes entre 1 y 10.";
                return false;
            }
            int id = obtenerId(m, nombre);
            if (m.lugares[id].visita != -1) {
                error = donde.str() + "el lugar '" + nombre + "' esta repetido.";
                return false;
            }
            m.lugares[id].visita = visita;
            m.lugares[id].interes = interes;
        } else if (orden == "CAMINO") {
            string a, b;
            int minutos;
            if (!leerNombre(in, a) || !leerNombre(in, b) || !(in >> minutos) || minutos <= 0) {
                error = donde.str() + "CAMINO necesita: lugar1 lugar2 minutos (positivos).";
                return false;
            }
            int ia = obtenerId(m, a);
            int ib = obtenerId(m, b);
            Arista ab = {ib, minutos};
            Arista ba = {ia, minutos};
            m.grafo[ia].push_back(ab);           // grafo no dirigido: se guarda en los dos sentidos
            m.grafo[ib].push_back(ba);
        } else {
            error = donde.str() + "instruccion desconocida '" + orden + "'.";
            return false;
        }
    }

    // Validaciones finales
    if (m.tiempoTotal <= 0) { error = "Falta la linea TIEMPO."; return false; }
    if (m.inicio == -1)     { error = "Falta la linea INICIO."; return false; }
    for (size_t i = 0; i < m.lugares.size(); i++) {
        if ((int)i != m.inicio && m.lugares[i].visita == -1) {
            error = "El lugar '" + m.lugares[i].nombre + "' aparece en un CAMINO pero no tiene su linea LUGAR.";
            return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// BFS: que lugares se pueden alcanzar desde el inicio   -> O(V + E)
// ---------------------------------------------------------------------------
inline vector<bool> bfsAlcanzables(const Mapa& m) {
    vector<bool> visitado(m.lugares.size(), false);
    queue<int> cola;
    visitado[m.inicio] = true;                  // se marca al encolar
    cola.push(m.inicio);
    while (!cola.empty()) {
        int u = cola.front();
        cola.pop();
        for (size_t k = 0; k < m.grafo[u].size(); k++) {
            int v = m.grafo[u][k].destino;
            if (!visitado[v]) {
                visitado[v] = true;
                cola.push(v);
            }
        }
    }
    return visitado;
}

// ---------------------------------------------------------------------------
// Dijkstra: tiempo minimo de viaje desde un origen a todos   -> O((V + E) log V)
// ---------------------------------------------------------------------------
inline vector<int> dijkstra(const Mapa& m, int origen) {
    vector<int> dist(m.lugares.size(), INF);
    // cola de prioridad de minimos: (distancia, vertice)
    priority_queue<pair<int, int>, vector<pair<int, int> >, greater<pair<int, int> > > cola;
    dist[origen] = 0;
    cola.push(make_pair(0, origen));
    while (!cola.empty()) {
        int d = cola.top().first;
        int u = cola.top().second;
        cola.pop();
        if (d > dist[u]) continue;              // entrada vieja de la cola
        for (size_t k = 0; k < m.grafo[u].size(); k++) {
            int v = m.grafo[u][k].destino;
            int nueva = d + m.grafo[u][k].minutos;
            if (nueva < dist[v]) {
                dist[v] = nueva;
                cola.push(make_pair(nueva, v));
            }
        }
    }
    return dist;
}

// Arma la instancia: BFS para los alcanzables y un Dijkstra desde cada lugar.
inline Instancia construirInstancia(const Mapa& m, const vector<bool>& alcanzable) {
    Instancia in;
    int n = (int)m.lugares.size();
    in.inicio = m.inicio;
    in.tiempoTotal = m.tiempoTotal;
    in.D.resize(n);
    for (int i = 0; i < n; i++) in.D[i] = dijkstra(m, i);
    in.visita.assign(n, 0);
    in.interes.assign(n, 0);
    for (int i = 0; i < n; i++) {
        in.visita[i] = m.lugares[i].visita;
        in.interes[i] = m.lugares[i].interes;
        if (i != m.inicio && alcanzable[i]) in.candidatos.push_back(i);
    }
    return in;
}

// ---------------------------------------------------------------------------
// Algoritmo voraz (Greedy): en cada paso, el lugar con mayor interes / (viaje + visita)
// que todavia quepa.   -> O(n^2)
// ---------------------------------------------------------------------------
inline Resultado voraz(const Instancia& in, const Mapa* mapa = 0, bool detalle = false) {
    Reloj::time_point t0 = Reloj::now();
    Resultado r;
    vector<bool> visitado(in.D.size(), false);
    int actual = in.inicio;
    int usado = 0;
    int puntos = 0;

    while (true) {
        if (detalle) {
            cout << "Paso " << r.ruta.size() + 1 << ": desde " << mapa->lugares[actual].nombre
                 << " (tiempo usado " << usado << " de " << in.tiempoTotal << " min)" << endl;
        }
        int mejor = -1;                          // mejor candidato hasta ahora
        int mejorCosto = 1;
        for (size_t c = 0; c < in.candidatos.size(); c++) {
            int j = in.candidatos[c];
            if (visitado[j]) continue;
            r.operaciones++;
            int viaje = in.D[actual][j];
            int costo = viaje + in.visita[j];                  // viaje + visita
            if (detalle) {
                cout << "  " << mapa->lugares[j].nombre << ": viaje " << viaje << " + visita "
                     << in.visita[j] << " = " << costo << " min, interes " << in.interes[j];
            }
            if (usado + costo > in.tiempoTotal) {
                if (detalle) cout << " -> no cabe" << endl;
                continue;
            }
            if (detalle) {
                char razon[16];
                sprintf(razon, "%.3f", (double)in.interes[j] / costo);
                cout << ", razon " << razon << endl;
            }
            // mayor interes/costo: se compara con productos cruzados (sin dividir)
            if (mejor == -1 || in.interes[j] * mejorCosto > in.interes[mejor] * costo) {
                mejor = j;
                mejorCosto = costo;
            }
        }
        if (mejor == -1) {                       // nada cabe: se termina
            if (detalle) cout << "  -> Ningun lugar cabe en el tiempo restante. Fin." << endl << endl;
            break;
        }
        usado += mejorCosto;
        puntos += in.interes[mejor];
        r.ruta.push_back(mejor);
        visitado[mejor] = true;
        if (detalle) {
            cout << "  -> Elige " << mapa->lugares[mejor].nombre << " (tiempo usado " << usado
                 << ", puntos " << puntos << ")" << endl << endl;
        }
        actual = mejor;
    }
    r.puntos = puntos;
    r.tiempo = usado;
    r.ms = milisegundos(t0, Reloj::now());
    return r;
}

// ---------------------------------------------------------------------------
// Busqueda exhaustiva (fuerza bruta con backtracking)   -> O(n!) en el peor caso
// Prueba todos los ordenes de visita; solo descarta lo que se pasa del tiempo.
// ---------------------------------------------------------------------------
struct EstadoExhaustivo {
    const Instancia* in;
    vector<bool> usado;
    vector<int> ruta;
    vector<int> mejorRuta;
    int mejorPuntos;
    int mejorTiempo;
    long long nodos;
};

inline void explorar(EstadoExhaustivo& e, int actual, int tiempo, int puntos) {
    e.nodos++;
    // La ruta actual es una solucion valida: se compara con la mejor encontrada.
    if (puntos > e.mejorPuntos || (puntos == e.mejorPuntos && puntos > 0 && tiempo < e.mejorTiempo)) {
        e.mejorPuntos = puntos;
        e.mejorTiempo = tiempo;
        e.mejorRuta = e.ruta;
    }
    const Instancia& in = *e.in;
    for (size_t c = 0; c < in.candidatos.size(); c++) {
        int j = in.candidatos[c];
        if (e.usado[j]) continue;
        int costo = in.D[actual][j] + in.visita[j];
        if (tiempo + costo > in.tiempoTotal) continue;     // no cabe: no se explora
        e.usado[j] = true;                                  // avanzar
        e.ruta.push_back(j);
        explorar(e, j, tiempo + costo, puntos + in.interes[j]);
        e.ruta.pop_back();                                  // retroceder (backtracking)
        e.usado[j] = false;
    }
}

inline Resultado exhaustiva(const Instancia& in) {
    Resultado r;
    if ((int)in.candidatos.size() > MAX_EXHAUSTIVA) {
        r.ejecutado = false;
        r.motivo = "mas de 12 lugares";
        return r;
    }
    Reloj::time_point t0 = Reloj::now();
    EstadoExhaustivo e;
    e.in = &in;
    e.usado.assign(in.D.size(), false);
    e.mejorPuntos = 0;
    e.mejorTiempo = 0;
    e.nodos = 0;
    explorar(e, in.inicio, 0, 0);
    r.ruta = e.mejorRuta;
    r.puntos = e.mejorPuntos;
    r.tiempo = e.mejorTiempo;
    r.operaciones = e.nodos;
    r.ms = milisegundos(t0, Reloj::now());
    return r;
}

// ---------------------------------------------------------------------------
// Programacion dinamica sobre subconjuntos (como Held-Karp)   -> O(2^n * n^2)
// dp[mask][ultimo] = tiempo minimo para visitar exactamente los lugares de mask
// terminando en "ultimo". Solo se guardan estados que caben en el tiempo total.
// ---------------------------------------------------------------------------
inline Resultado programacionDinamica(const Instancia& in) {
    Resultado r;
    int m = (int)in.candidatos.size();
    if (m > MAX_DP) {
        r.ejecutado = false;
        r.motivo = "mas de 20 lugares";
        return r;
    }
    Reloj::time_point t0 = Reloj::now();
    size_t estados = (size_t)1 << m;
    vector<int> dp(estados * m, INF);                  // dp[mask * m + ultimo]
    vector<signed char> padre(estados * m, -1);        // para reconstruir la ruta
    vector<int> pts(estados, 0);                       // puntos de cada subconjunto
    for (size_t mask = 1; mask < estados; mask++) {
        int bajo = 0;
        while (!((mask >> bajo) & 1)) bajo++;          // bit menos significativo
        pts[mask] = pts[mask & (mask - 1)] + in.interes[in.candidatos[bajo]];
    }
    // Casos base: visitar un solo lugar.
    for (int j = 0; j < m; j++) {
        int t = in.D[in.inicio][in.candidatos[j]] + in.visita[in.candidatos[j]];
        if (t <= in.tiempoTotal) dp[((size_t)1 << j) * m + j] = t;
    }
    int mejorPuntos = 0, mejorTiempo = 0;
    size_t mejorMask = 0;
    int mejorUltimo = -1;
    for (size_t mask = 1; mask < estados; mask++) {
        for (int ultimo = 0; ultimo < m; ultimo++) {
            if (!((mask >> ultimo) & 1)) continue;
            int actual = dp[mask * m + ultimo];
            if (actual >= INF) continue;               // estado imposible
            // Este estado es una solucion valida: se compara con la mejor.
            if (pts[mask] > mejorPuntos || (pts[mask] == mejorPuntos && actual < mejorTiempo)) {
                mejorPuntos = pts[mask];
                mejorTiempo = actual;
                mejorMask = mask;
                mejorUltimo = ultimo;
            }
            // Transiciones: agregar un lugar nuevo al final.
            for (int k = 0; k < m; k++) {
                if ((mask >> k) & 1) continue;
                r.operaciones++;
                int t = actual + in.D[in.candidatos[ultimo]][in.candidatos[k]] + in.visita[in.candidatos[k]];
                if (t > in.tiempoTotal) continue;
                size_t nuevo = (mask | ((size_t)1 << k)) * m + k;
                if (t < dp[nuevo]) {
                    dp[nuevo] = t;
                    padre[nuevo] = (signed char)ultimo;
                }
            }
        }
    }
    // Reconstruir la ruta con el arreglo de padres.
    if (mejorUltimo >= 0) {
        size_t mask = mejorMask;
        int ult = mejorUltimo;
        while (ult >= 0) {
            r.ruta.push_back(in.candidatos[ult]);
            int p = padre[mask * m + ult];
            mask &= ~((size_t)1 << ult);
            ult = p;
        }
        reverse(r.ruta.begin(), r.ruta.end());
    }
    r.puntos = mejorPuntos;
    r.tiempo = mejorTiempo;
    r.ms = milisegundos(t0, Reloj::now());
    return r;
}

// Comprueba que una ruta sea valida: sin repetir lugares, dentro del tiempo y con
// los totales (puntos y minutos) correctos.
inline bool rutaValida(const Instancia& in, const Resultado& r) {
    vector<bool> usado(in.D.size(), false);
    int actual = in.inicio, tiempo = 0, puntos = 0;
    for (size_t i = 0; i < r.ruta.size(); i++) {
        int j = r.ruta[i];
        if (j == in.inicio || usado[j]) return false;
        usado[j] = true;
        tiempo += in.D[actual][j] + in.visita[j];
        puntos += in.interes[j];
        actual = j;
    }
    return tiempo <= in.tiempoTotal && tiempo == r.tiempo && puntos == r.puntos;
}

#endif
