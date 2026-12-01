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

struct Partido {
    char temporada[128], fecha[11], local[128], visitante[128];
    int gl, gv;
};

static std::vector<Partido> calendario;

static void registrar_partido(const Partido *p) {
    Temporada *t = temporada_para(p->temporada);
    registrar(t, p->local, p->gl, p->gv);
    registrar(t, p->visitante, p->gv, p->gl);
    ++t->partidos;
    t->goles += p->gl + p->gv;
}

static int cargar(const char *ruta, const char *liga) {
    std::ifstream f(ruta);
    if (!f) {
        perror(ruta);
        return 0;
    }
    std::string linea;
    char mas_reciente[128] = "";
    int fila = 1;
    int ok = static_cast<bool>(std::getline(f, linea));
    while (ok && std::getline(f, linea)) {
        Partido p;
        char extra;
        int fin = 0;
        ++fila;
        int campos = sscanf(linea.c_str(),
            "\"%127[^\"]\",\"%10[^\"]\",\"%127[^\"]\",\"%127[^\"]\",\"%d\",\"%d\"%n %c",
            p.temporada, p.fecha, p.local, p.visitante, &p.gl, &p.gv, &fin, &extra);
        if (campos != 6 || !fin || p.gl < 0 || p.gv < 0 || !strcmp(p.local, p.visitante)) {
            fprintf(stderr, "Partido inválido en la fila %d.\n", fila);
            ok = 0;
            break;
        }
        if (!liga) {
            registrar_partido(&p);
        } else {
            const char *espacio = strrchr(p.temporada, ' ');
            if (!espacio || (size_t)(espacio - p.temporada) != strlen(liga)
                || strncmp(p.temporada, liga, strlen(liga))) continue;

            /* El CSV identifica las temporadas con el formato AAAA/AA. */
            int orden = strcmp(p.temporada, mas_reciente);
            if (orden < 0) continue;
            if (orden > 0) {
                strcpy(mas_reciente, p.temporada);
                calendario.clear();
            }
            calendario.push_back(p);
        }
    }
    ok = ok && f.eof() && !f.bad() && (static_cast<int>(temporadas.size()) || static_cast<int>(calendario.size()));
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

struct Resultado {
    double lambda_a, lambda_b;
    int victorias_a, empates, victorias_b;
    long goles_a, goles_b;
};

static Resultado simular(const Equipo& a, const Equipo& b) {
    estado = 42;
    double lambda_a = PROMEDIO_NEUTRAL * ataque(a) * defensa(b);
    double lambda_b = PROMEDIO_NEUTRAL * ataque(b) * defensa(a);
    if (!isfinite(lambda_a) || !isfinite(lambda_b)
        || lambda_a < 0 || lambda_b < 0 || lambda_a > 100 || lambda_b > 100) {
        fprintf(stderr, "Tasas fuera del rango del simulador.\n");
        exit(EXIT_FAILURE);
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

    return Resultado{lambda_a, lambda_b, victorias_a, empates, victorias_b, goles_a, goles_b};
}

static bool por_fecha(const Partido& p, const Partido& q) {
    int orden = strcmp(p.fecha, q.fecha);
    if (orden == 0) orden = strcmp(p.temporada, q.temporada);
    if (orden == 0) orden = strcmp(p.local, q.local);
    return orden < 0;
}


static int comparar(void) {
    int evaluados = 0, aciertos = 0;
    double error = 0;
    std::sort(calendario.begin(), calendario.end(), por_fecha);
    puts("Fecha | Liga | Partido | Goles esperados | % local/empate/visita | Pronóstico | Real");
    for (int inicio = 0; inicio < static_cast<int>(calendario.size());) {
        int fin = inicio;
        while (fin < static_cast<int>(calendario.size()) && !strcmp(calendario[inicio].fecha, calendario[fin].fecha)) {
            const Partido *p = &calendario[fin++];
            Temporada *t = temporada_para(p->temporada);
            Equipo *a = buscar(t, p->local), *b = buscar(t, p->visitante);
            if (!a || !b || !t->goles) continue;
            a->promedio_competicion = b->promedio_competicion = t->goles / (2.0 * t->partidos);
            Resultado r = simular(*a, *b);
            int max = r.victorias_a > r.victorias_b ? r.victorias_a : r.victorias_b;
            if (r.empates > max) max = r.empates;
            const char *favorito = "Sin favorito único";
            if ((max == r.victorias_a) + (max == r.empates) + (max == r.victorias_b) == 1) {
                favorito = max == r.empates ? "Empate" : max == r.victorias_a ? p->local : p->visitante;
                int observado = p->gl == p->gv ? r.empates : p->gl > p->gv ? r.victorias_a : r.victorias_b;
                aciertos += observado == max;
            }
            printf("%s | %s | %s - %s | %.2f - %.2f | %.2f/%.2f/%.2f | %s | %d-%d\n",
                   p->fecha, p->temporada, p->local, p->visitante, r.lambda_a, r.lambda_b,
                   100.0*r.victorias_a/SIMULACIONES, 100.0*r.empates/SIMULACIONES,
                   100.0*r.victorias_b/SIMULACIONES, favorito, p->gl, p->gv);
            error += fabs(r.lambda_a - p->gl) + fabs(r.lambda_b - p->gv);
            ++evaluados;
        }
        while (inicio < fin) registrar_partido(&calendario[inicio++]);
    }
    printf("Evaluados: %d de %d partidos.\n", evaluados, static_cast<int>(calendario.size()));
    if (evaluados)
        printf("Aciertos: %d (%.2f%%). Error absoluto medio: %.2f goles por equipo.\n",
               aciertos, 100.0*aciertos/evaluados, error/(2*evaluados));
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--comparar")) {
        const char *ligas[] = {"La Liga", "Premier League"};
        puts("Elige una liga\n1. La Liga (España)\n2. Premier League (Inglaterra)");
        const char *liga = ligas[elegir(2)];
        if (!cargar("datos/clubes.csv", liga)) {
            fprintf(stderr, "No se encontraron partidos para %s o falló la carga.\n", liga);
            return 1;
        }
        printf("Comparación de %s\n", calendario[0].temporada);
        return comparar();
    }
    if (argc > 2) {
        fprintf(stderr, "Uso: %s [archivo.csv] | --comparar\n", argv[0]);
        return 1;
    }
    if (!cargar(argc == 2 ? argv[1] : "datos/clubes.csv", nullptr)) {
        fprintf(stderr, "No se pudo cargar la base de clubes.\n");
        return 1;
    }
    Equipo *primero = elegir_equipo('A'), *segundo;
    do {
        segundo = elegir_equipo('B');
        if (segundo == primero) puts("Elige otro club o una temporada distinta.");
    } while (segundo == primero);
    Equipo a = *primero, b = *segundo;

    Resultado r = simular(a, b);
    printf("%s vs %s\n", a.nombre.c_str(), b.nombre.c_str());
    printf("Goles esperados: A = %.4f; B = %.4f\n", r.lambda_a, r.lambda_b);
    printf("Simulaciones: %d; semilla: 42\n", SIMULACIONES);
    printf("Victoria A: %d (%.2f%%)\n", r.victorias_a, 100.0 * r.victorias_a / SIMULACIONES);
    printf("Empate:     %d (%.2f%%)\n", r.empates, 100.0 * r.empates / SIMULACIONES);
    printf("Victoria B: %d (%.2f%%)\n", r.victorias_b, 100.0 * r.victorias_b / SIMULACIONES);
    printf("Media de goles simulada: A = %.4f; B = %.4f\n",
           (double)r.goles_a / SIMULACIONES, (double)r.goles_b / SIMULACIONES);
    return 0;
}
