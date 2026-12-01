#include <algorithm>
#include <fstream>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

constexpr int SIMULACIONES = 10000;
constexpr double AJUSTE = 5.0;
constexpr double PROMEDIO_NEUTRAL = 1.35;

struct Equipo {
    std::string nombre;
    int partidos, goles_favor, goles_contra;
    double promedio_competicion;
};


static uint32_t estado = 42;
static double uniforme(void) {
    estado ^= estado << 13;
    estado ^= estado >> 17;
    estado ^= estado << 5;
    return ((double)estado + 0.5) / 4294967296.0;
}


static int poisson(double lambda) {
    double limite = exp(-lambda), producto = 1.0;
    int k = 0;
    do {
        ++k;
        producto *= uniforme();
    } while (producto > limite);
    return k - 1;
}

static double ataque(const Equipo& e) {
    return (e.goles_favor + AJUSTE * e.promedio_competicion)
         / (e.partidos + AJUSTE) / e.promedio_competicion;
}

static double defensa(const Equipo& e) {
    return (e.goles_contra + AJUSTE * e.promedio_competicion)
         / (e.partidos + AJUSTE) / e.promedio_competicion;
}

struct Temporada {
    std::string nombre;
    std::vector<Equipo> equipos;
    int partidos = 0, goles = 0;
};

static std::vector<Temporada> temporadas;

static Temporada* temporada_para(const char* nombre) {
    for (auto& temporada : temporadas)
        if (temporada.nombre == nombre) return &temporada;
    temporadas.push_back({nombre, {}, 0, 0});
    return &temporadas.back();
}

static Equipo* buscar(Temporada* t, const char* nombre) {
    for (auto& equipo : t->equipos)
        if (equipo.nombre == nombre) return &equipo;
    return nullptr;
}

static void registrar(Temporada* t, const char* nombre, int favor, int contra) {
    Equipo* equipo = buscar(t, nombre);
    if (!equipo) {
        t->equipos.push_back({nombre, 0, 0, 0, 0.0});
        equipo = &t->equipos.back();
    }
    ++equipo->partidos;
    equipo->goles_favor += favor;
    equipo->goles_contra += contra;
}

static int cargar(void) {
    std::ifstream f("datos/clubes.csv");
    if (!f) {
        perror("datos/clubes.csv");
        return 0;
    }
    std::string linea;
    int fila = 1;
    int ok = static_cast<bool>(std::getline(f, linea));
    while (ok && std::getline(f, linea)) {
        char temporada[128], local[128], visitante[128], extra;
        int gl, gv, fin = 0;
        ++fila;
        int campos = sscanf(linea.c_str(),
            "\"%127[^\"]\",\"%*[^\"]\",\"%127[^\"]\",\"%127[^\"]\",\"%d\",\"%d\"%n %c",
            temporada, local, visitante, &gl, &gv, &fin, &extra);
        if (campos != 5 || !fin || gl < 0 || gv < 0 || !strcmp(local, visitante)) {
            fprintf(stderr, "Partido inválido en la fila %d.\n", fila);
            ok = 0;
            break;
        }
        Temporada *t = temporada_para(temporada);
        registrar(t, local, gl, gv);
        registrar(t, visitante, gv, gl);
        ++t->partidos;
        t->goles += gl + gv;
    }
    ok = ok && f.eof() && !f.bad() && static_cast<int>(temporadas.size()) > 0;
    return ok;
}

static int elegir(int maximo) {
    char linea[80], extra;
    int opcion;
    for (;;) {
        printf("> ");
        fflush(stdout);
        if (!fgets(linea, sizeof linea, stdin)) exit(EXIT_FAILURE);
        if (sscanf(linea, "%d %c", &opcion, &extra) == 1 &&
            opcion >= 1 && opcion <= maximo) return opcion - 1;
        printf("Escribe un número del 1 al %d.\n", maximo);
    }
}

static Equipo *elegir_equipo(char lado) {
    printf("\nTemporada del equipo %c\n", lado);
    for (int i = 0; i < static_cast<int>(temporadas.size()); ++i)
        printf("%2d. %s\n", i + 1, temporadas[i].nombre.c_str());
    Temporada *t = &temporadas[elegir(static_cast<int>(temporadas.size()))];
    printf("\nClub de %s\n", t->nombre.c_str());
    for (int i = 0; i < static_cast<int>(t->equipos.size()); ++i)
        printf("%2d. %s\n", i + 1, t->equipos[i].nombre.c_str());
    Equipo *e = &t->equipos[elegir(static_cast<int>(t->equipos.size()))];
    e->promedio_competicion = t->goles / (2.0 * t->partidos);
    return e;
}

int main() {
    if (!cargar()) {
        fprintf(stderr, "No se pudo cargar la base de clubes.\n");
        return 1;
    }
    Equipo *primero = elegir_equipo('A'), *segundo;
    do {
        segundo = elegir_equipo('B');
        if (segundo == primero) puts("Elige otro club o una temporada distinta.");
    } while (segundo == primero);
    Equipo a = *primero, b = *segundo;

    double lambda_a = PROMEDIO_NEUTRAL * ataque(a) * defensa(b);
    double lambda_b = PROMEDIO_NEUTRAL * ataque(b) * defensa(a);
    if (!isfinite(lambda_a) || !isfinite(lambda_b)
        || lambda_a < 0 || lambda_b < 0 || lambda_a > 100 || lambda_b > 100) {
        fprintf(stderr, "Tasas fuera del rango del simulador.\n");
        return 1;
    }
    int victorias_a = 0, empates = 0, victorias_b = 0;
    long goles_a = 0, goles_b = 0;
    for (int i = 0; i < SIMULACIONES; ++i) {
        int ga = poisson(lambda_a);
        int gb = poisson(lambda_b);
        goles_a += ga;
        goles_b += gb;
        if (ga > gb) ++victorias_a;
        else if (ga < gb) ++victorias_b;
        else ++empates;
    }

    printf("%s vs %s\n", a.nombre.c_str(), b.nombre.c_str());
    printf("Goles esperados: A = %.4f; B = %.4f\n", lambda_a, lambda_b);
    printf("Simulaciones: %d; semilla: 42\n", SIMULACIONES);
    printf("Victoria A: %d (%.2f%%)\n", victorias_a, 100.0 * victorias_a / SIMULACIONES);
    printf("Empate:     %d (%.2f%%)\n", empates, 100.0 * empates / SIMULACIONES);
    printf("Victoria B: %d (%.2f%%)\n", victorias_b, 100.0 * victorias_b / SIMULACIONES);
    printf("Media de goles simulada: A = %.4f; B = %.4f\n",
           (double)goles_a / SIMULACIONES, (double)goles_b / SIMULACIONES);
    return 0;
}
