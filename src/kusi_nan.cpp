/*
 * Kusi Nan - Planificador de itinerarios turisticos con tiempo limitado
 * Programa principal: lee un mapa, arma el itinerario y compara los algoritmos.
 *
 * Uso:
 *   ./kusi_nan archivo_del_mapa.txt [-a voraz|exhaustivo|dp|todos] [--pasos]
 *
 *   -a        algoritmo a ejecutar (por defecto: todos)
 *   --pasos   muestra el detalle de cada paso del voraz
 *
 * Formato del archivo (las lineas que empiezan con # son comentarios):
 *   TIEMPO 240                    tiempo total disponible, en minutos
 *   INICIO Plaza                  lugar de partida (no se visita, solo se parte de ahi)
 *   HORA_INICIO 09:00             opcional (por defecto 09:00)
 *   LUGAR Museo 60 8              nombre, minutos de visita, interes del 1 al 10
 *   CAMINO Plaza Museo 10         dos lugares y minutos de viaje (camino en ambos sentidos)
 * Si un nombre tiene espacios se escribe entre comillas: LUGAR "Plaza de Armas" 30 5
 */
#include "kusi_nan.hpp"

// hh:mm a partir de minutos desde las 00:00
string formatoHora(int minutos) {
    char buf[16];
    sprintf(buf, "%02d:%02d", (minutos / 60) % 24, minutos % 60);
    return string(buf);
}

// Muestra el itinerario con horas de llegada y salida.
void imprimirItinerario(const Mapa& m, const Instancia& in, const Resultado& r) {
    int actual = in.inicio;
    int reloj = 0;
    string ruta = m.lugares[m.inicio].nombre;
    if (r.ruta.empty()) cout << " (ningun lugar cabe en el tiempo disponible)" << endl;
    for (size_t i = 0; i < r.ruta.size(); i++) {
        int j = r.ruta[i];
        reloj += in.D[actual][j];
        int llegada = reloj;
        reloj += in.visita[j];
        cout << " " << i + 1 << ". " << m.lugares[j].nombre << "  llega " << formatoHora(m.horaInicio + llegada)
             << "  visita " << in.visita[j] << " min  sale " << formatoHora(m.horaInicio + reloj)
             << "  (+" << in.interes[j] << " pts)" << endl;
        ruta += " -> " + m.lugares[j].nombre;
        actual = j;
    }
    cout << "Ruta: " << ruta << endl;
    cout << "Lugares visitados: " << r.ruta.size() << " | Tiempo usado: " << r.tiempo << " de "
         << in.tiempoTotal << " min | Sobrante: " << in.tiempoTotal - r.tiempo << " min | Puntaje total: "
         << r.puntos << endl;
    char buf[64];
    sprintf(buf, "%.3f", r.ms);
    cout << "Tiempo de ejecucion: " << buf << " ms | Operaciones: " << r.operaciones << endl << endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Uso: " << argv[0] << " archivo_del_mapa.txt [-a voraz|exhaustivo|dp|todos] [--pasos]" << endl;
        return 1;
    }
    string algoritmo = "todos";
    bool pasos = false;
    for (int i = 2; i < argc; i++) {
        string a = argv[i];
        if (a == "-a" && i + 1 < argc) algoritmo = argv[++i];
        else if (a == "--pasos") pasos = true;
        else { cout << "Opcion desconocida: " << a << endl; return 1; }
    }
    if (algoritmo != "voraz" && algoritmo != "exhaustivo" && algoritmo != "dp" && algoritmo != "todos") {
        cout << "Algoritmo desconocido: " << algoritmo << " (use voraz, exhaustivo, dp o todos)" << endl;
        return 1;
    }

    Mapa m;
    string error;
    if (!leerMapa(argv[1], m, error)) {
        cout << "Error: " << error << endl;
        return 1;
    }

    int n = (int)m.lugares.size();
    int caminos = 0;
    for (int i = 0; i < n; i++) caminos += (int)m.grafo[i].size();
    caminos /= 2;

    cout << "=== KUSI NAN: planificador de itinerarios ===" << endl;
    cout << "Mapa: " << n << " lugares (incluye el inicio), " << caminos << " caminos" << endl;
    cout << "Inicio: " << m.lugares[m.inicio].nombre << " | Tiempo disponible: " << m.tiempoTotal
         << " min | Hora de inicio: " << formatoHora(m.horaInicio) << endl << endl;

    // 1) BFS: validar conectividad
    vector<bool> alcanzable = bfsAlcanzables(m);
    string noAlcanzables;
    for (int i = 0; i < n; i++) {
        if (!alcanzable[i]) {
            if (!noAlcanzables.empty()) noAlcanzables += ", ";
            noAlcanzables += m.lugares[i].nombre;
        }
    }
    if (noAlcanzables.empty()) {
        cout << "BFS: todos los lugares son alcanzables desde " << m.lugares[m.inicio].nombre << "." << endl;
    } else {
        cout << "BFS: AVISO, no se puede llegar a: " << noAlcanzables << " (se ignoran)." << endl;
    }
    cout << endl;

    // 2) Dijkstra desde cada lugar
    Instancia in = construirInstancia(m, alcanzable);
    cout << "Tiempos minimos de viaje desde " << m.lugares[m.inicio].nombre << " (Dijkstra):" << endl;
    for (int j = 0; j < n; j++) {
        if (j == m.inicio || !alcanzable[j]) continue;
        cout << "  " << m.lugares[j].nombre << ": " << in.D[m.inicio][j] << " min" << endl;
    }
    cout << endl;

    // 3) Algoritmos
    bool todos = (algoritmo == "todos");
    Resultado rv, re, rd;
    rv.ejecutado = re.ejecutado = rd.ejecutado = false;
    if (todos || algoritmo == "voraz") {
        cout << "--- Voraz (greedy) ---" << endl;
        if (pasos) cout << endl;
        rv = voraz(in, &m, pasos);
        imprimirItinerario(m, in, rv);
    }
    if (todos || algoritmo == "exhaustivo") {
        cout << "--- Busqueda exhaustiva ---" << endl;
        re = exhaustiva(in);
        if (re.ejecutado) imprimirItinerario(m, in, re);
        else cout << "Se omite: " << re.motivo << " (tardaria demasiado)." << endl << endl;
    }
    if (todos || algoritmo == "dp") {
        cout << "--- Programacion dinamica ---" << endl;
        rd = programacionDinamica(in);
        if (rd.ejecutado) imprimirItinerario(m, in, rd);
        else cout << "Se omite: " << rd.motivo << " (usaria demasiada memoria)." << endl << endl;
    }

    // 4) Comparacion
    int ejecutados = (rv.ejecutado ? 1 : 0) + (re.ejecutado ? 1 : 0) + (rd.ejecutado ? 1 : 0);
    if (ejecutados > 1) {
        cout << "=== COMPARACION ===" << endl;
        printf("%-24s %6s %13s %12s %12s\n", "Algoritmo", "Puntos", "Tiempo usado", "Operaciones", "Tiempo (ms)");
        if (rv.ejecutado) printf("%-24s %6d %13d %12.0f %12.3f\n", "Voraz (greedy)", rv.puntos, rv.tiempo, (double)rv.operaciones, rv.ms);
        if (re.ejecutado) printf("%-24s %6d %13d %12.0f %12.3f\n", "Busqueda exhaustiva", re.puntos, re.tiempo, (double)re.operaciones, re.ms);
        if (rd.ejecutado) printf("%-24s %6d %13d %12.0f %12.3f\n", "Programacion dinamica", rd.puntos, rd.tiempo, (double)rd.operaciones, rd.ms);
        if (rv.ejecutado && (re.ejecutado || rd.ejecutado)) {
            int optimo = rd.ejecutado ? rd.puntos : re.puntos;
            if (rv.puntos == optimo) {
                cout << "El voraz encontro la solucion optima (" << optimo << " puntos)." << endl;
            } else {
                printf("El voraz obtuvo %d de %d puntos posibles (%.1f%% del optimo).\n", rv.puntos, optimo, 100.0 * rv.puntos / optimo);
            }
        }
    }
    return 0;
}
