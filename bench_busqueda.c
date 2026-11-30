// benchmark del punto 4: ordenamiento y busqueda. salida por stdout (redirigela a un .txt).
// compilar:  gcc -o2 -std=c11 bench_busqueda.c busqueda.c estructuras.c -o bench.exe
// uso:       bench.exe            (4 tamanos: 50, 5000, 50000, 500000)
//            bench.exe rapido     (omite 500000)
#include "busqueda.h"

#define SEMILLA 20261129ULL        // semilla documentada de todos los datasets y consultas
#define CORRIDAS 5                 // trials por comparacion
#define CONSULTAS 1000             // tamano del lote
#define LIMITE_RANGO_COUNTING 2000000LL   // igual que max_counting_range de estructuras.c
#define LIMITE_INSERTION 1.0e9     // desplazamientos estimados; arriba de esto se omite la corrida

#ifndef BENCH_FLAGS
#define BENCH_FLAGS "(documentalas en el informe)"
#endif

typedef enum { P_ORDENADO, P_CASI, P_INVERSO, P_DUP_ANGOSTO, P_DUP_ANCHO, P_CANT } Patron;
static const char* nombre_patron[P_CANT] = {
    "ordenado (rango ancho)", "casi ordenado, 1% swaps (rango ancho)", "inverso (rango ancho)",
    "duplicados, rango angosto [-500,500]", "duplicados, 50 valores muy separados"
};

static unsigned long long rs;
static unsigned long long rnd(void) { rs ^= rs >> 12; rs ^= rs << 25; rs ^= rs >> 27; return rs * 2685821657736338717ULL; }
static int rnd_rango(int lo, int hi) { return (int)((long long)lo + (long long)(rnd() % (unsigned long long)((long long)hi - lo + 1))); }

static Record* generar(int n, Patron p) {
    Record* a = (Record*)malloc((size_t)n * sizeof(Record));
    if (!a) return NULL;
    rs = SEMILLA + (unsigned long long)n * 31ULL + (unsigned long long)p;
    for (int i = 0; i < n; i++) {
        a[i].original_id = i;
        switch (p) {
            case P_DUP_ANGOSTO: a[i].value = rnd_rango(-500, 500); break;
            case P_DUP_ANCHO:   a[i].value = -1000000000 + 40000000 * rnd_rango(0, 49); break;
            default:            a[i].value = rnd_rango(-1000000000, 1000000000); break;
        }
    }
    if (p == P_ORDENADO || p == P_CASI || p == P_INVERSO) merge_sort_records(a, n);
    if (p == P_CASI) {
        int swaps = n / 100 < 1 ? 1 : n / 100;
        for (int k = 0; k < swaps; k++) {
            int i = rnd_rango(0, n - 1), j = rnd_rango(0, n - 1);
            int tmp = a[i].value; a[i].value = a[j].value; a[j].value = tmp;
        }
    }
    if (p == P_INVERSO) for (int i = 0, j = n - 1; i < j; i++, j--) { int t = a[i].value; a[i].value = a[j].value; a[j].value = t; }
    for (int i = 0; i < n; i++) a[i].original_id = i;     // ids = posicion final en el "archivo"
    return a;
}

static int cmp_d(const void* a, const void* b) { double x = *(const double*)a, y = *(const double*)b; return (x > y) - (x < y); }
static double med(double* v, int k) { qsort(v, (size_t)k, sizeof(double), cmp_d); return (k % 2) ? v[k / 2] : 0.5 * (v[k / 2 - 1] + v[k / 2]); }

static const char* nombre_alg[3] = { "Insertion", "Merge", "Counting" };

static void bench_ordenamiento(const Record* orig, int n) {
    Record* work = (Record*)malloc((size_t)n * sizeof(Record));
    if (!work) { printf("  sin memoria\n"); return; }
    SortDecision dec = decide_sort_policy(orig, n, 0, 0);
    long long rango = dec.value_range;
    double t[3][CORRIDAS], res[3];
    int estado[3] = {0, 0, 0};            // 0 = medido, 1 = no elegible, 2 = omitido
    double est_ins = (double)n + dec.out_of_order_ratio * (double)n * (double)n / 2.0;
    if (est_ins > LIMITE_INSERTION) estado[0] = 2;
    if (rango > LIMITE_RANGO_COUNTING) estado[2] = 1;

    for (int k = 0; k < CORRIDAS; k++) {
        for (int j = 0; j < 3; j++) {
            int a = (j + k) % 3;                           // orden rotado
            if (estado[a]) continue;
            memcpy(work, orig, (size_t)n * sizeof(Record));    // copia nueva, fuera del tiempo
            double t0 = reloj_ms();
            int ok = 1;
            if (a == 0) insertion_sort_records(work, n);
            else if (a == 1) merge_sort_records(work, n);
            else ok = counting_sort_records(work, n, LIMITE_RANGO_COUNTING);
            double t1 = reloj_ms();
            if (!ok) { estado[a] = 1; continue; }
            t[a][k] = t1 - t0;
            if (k == 0 && !verify_sorted_view(orig, work, n)) printf("  !! %s dejo una salida INVALIDA\n", nombre_alg[a]);
        }
    }
    int mejor = -1;
    printf("  Ordenamiento (mediana de %d, ms):\n", CORRIDAS);
    for (int a = 0; a < 3; a++) {
        if (estado[a] == 1) { printf("    %-9s NO ELEGIBLE (rango de valores %lld > %lld)\n", nombre_alg[a], rango, LIMITE_RANGO_COUNTING); continue; }
        if (estado[a] == 2) { printf("    %-9s OMITIDO (estimado %.2e desplazamientos > limite %.0e; ~varios s por corrida x %d corridas, O(n^2) con n=%d)\n",
                                     nombre_alg[a], est_ins, LIMITE_INSERTION, CORRIDAS, n); continue; }
        res[a] = med(t[a], CORRIDAS);
        printf("    %-9s %.4f\n", nombre_alg[a], res[a]);
        if (mejor < 0 || res[a] < res[mejor]) mejor = a;
    }
    const char* elegido = dec.ran_sorting ? sort_algorithm_label(dec.algorithm) : "ninguno (ya ordenado)";
    printf("    Mas rapido medido: %s | Programa elige: %s\n", mejor >= 0 ? nombre_alg[mejor] : "-", elegido);
    free(work);
}

// "coincide" si predice al mas rapido; "empate" si la diferencia es < 10% o < 5 us (ruido de reloj)
static const char* veredicto(int pred, const double* v, int n) {
    int b = 0;
    for (int i = 1; i < n; i++) if (v[i] < v[b]) b = i;
    if (pred == b) return "COINCIDE";
    return (v[pred] <= v[b] * 1.10 + 0.005) ? "EMPATE (dif < 10% o < 5 us)" : "difiere";
}

static int mejor_de(const double* v, int n) { int b = 0; for (int i = 1; i < n; i++) if (v[i] < v[b]) b = i; return b; }

static void bench_busqueda(const Record* orig, int n) {
    int* cons = generar_consultas(orig, n, CONSULTAS, SEMILLA);
    MedicionBusqueda m[EST_CANT];
    if (!cons || !comparar_estrategias(orig, n, cons, CONSULTAS, CORRIDAS, m)) { printf("  error de busqueda/memoria\n"); free(cons); return; }

    printf("  Busqueda, lote de %d consultas (ms, mediana de %d):\n", CONSULTAS, CORRIDAS);
    printf("    %-8s %10s %10s %10s %10s %10s %12s %s\n", "Estrat.", "prep", "bst/vista", "consultas", "e2e(1)", "e2e(q)", "sondeos", "ok");
    for (int e = 0; e < EST_CANT; e++)
        printf("    %-8s %10.4f %10.4f %10.4f %10.4f %10.4f %12lld %s\n", estrategia_nombre((Estrategia)e),
               m[e].prep_ms, m[e].bst_vista_ms, m[e].consulta_ms, m[e].e2e_1_ms, m[e].e2e_q_ms, m[e].sondeos, m[e].correcto ? "OK" : "FALLO");

    double s1[EST_CANT], s2[EST_CANT], s3[EST_CANT];
    for (int e = 0; e < EST_CANT; e++) {
        s1[e] = m[e].e2e_1_ms; s2[e] = m[e].e2e_q_ms;
        s3[e] = m[e].consulta_ms + (e == EST_BST ? m[e].bst_vista_ms : 0.0);
    }
    EstadoBusqueda fresco, conVista;
    estado_iniciar(&fresco, orig, n);
    estado_iniciar(&conVista, orig, n);
    estado_preparar(&conVista, EST_BINARIA, NULL);
    DecisionBusqueda d1 = decidir_busqueda(&fresco, 1), d2 = decidir_busqueda(&fresco, CONSULTAS), d3 = decidir_busqueda(&conVista, CONSULTAS);

    printf("  Escenarios (prediccion vs mas rapido medido):\n");
    printf("    S1 dato sin ordenar, 1 consulta     : predice %-8s | medido %-8s %s\n", estrategia_nombre(d1.elegida), estrategia_nombre((Estrategia)mejor_de(s1, EST_CANT)), veredicto((int)d1.elegida, s1, EST_CANT));
    printf("    S2 dato sin ordenar, %d consultas: predice %-8s | medido %-8s %s\n", CONSULTAS, estrategia_nombre(d2.elegida), estrategia_nombre((Estrategia)mejor_de(s2, EST_CANT)), veredicto((int)d2.elegida, s2, EST_CANT));
    printf("    S3 vista ordenada ya existe, %d  : predice %-8s | medido %-8s %s\n", CONSULTAS, estrategia_nombre(d3.elegida), estrategia_nombre((Estrategia)mejor_de(s3, EST_CANT)), veredicto((int)d3.elegida, s3, EST_CANT));
    printf("    Motivo S2: %s\n", d2.razon);

    // cuando empieza a convenir ordenar: prep_binaria / (latencia_lineal - latencia_binaria)
    double lat_l = m[EST_LINEAL].consulta_ms / CONSULTAS, lat_b = m[EST_BINARIA].consulta_ms / CONSULTAS;
    if (lat_l > lat_b) printf("    Equilibrio medido: ordenar conviene desde ~%.1f consultas (modelo: %lld)\n", m[EST_BINARIA].prep_ms / (lat_l - lat_b), d2.equilibrio);
    else printf("    Equilibrio medido: ordenar no ahorra tiempo por consulta (modelo: %lld)\n", d2.equilibrio);
    printf("    Latencia por consulta (us): lineal=%.3f binaria=%.3f jump=%.3f bst=%.3f\n",
           lat_l * 1000.0, lat_b * 1000.0, m[EST_JUMP].consulta_ms / CONSULTAS * 1000.0, m[EST_BST].consulta_ms / CONSULTAS * 1000.0);

    estado_liberar(&fresco); estado_liberar(&conVista);
    free(cons);
}

int main(int argc, char** argv) {
    int rapido = (argc > 1 && strcmp(argv[1], "rapido") == 0);
    int tamanos[4] = {50, 5000, 50000, 500000};
    int ntam = rapido ? 3 : 4;

    printf("# Benchmark punto 4\n");
    printf("# Reloj: %s\n", reloj_descripcion());
    printf("# Maquina: (documenta CPU/RAM/SO aqui) | punteros de %d bits\n", (int)(sizeof(void*) * 8));
    printf("# Semilla: %llu | corridas=%d | consultas por lote=%d | tamanos: 50, 5000, 50000, 500000\n", SEMILLA, CORRIDAS, CONSULTAS);
    printf("# Consultas: 40%% aciertos, 10%% aciertos con valor duplicado, 50%% fallos (mitad dentro del rango)\n");
    printf("# Fuera de tiempo: E/S, impresion, verificacion de correccion y la decision de politica (O(n))\n");
    printf("# Archivo vacio (N=0): se prueba aparte con readings.txt que contenga solo 0\n");

    for (int s = 0; s < ntam; s++) {
        for (int p = 0; p < P_CANT; p++) {
            int n = tamanos[s];
            Record* a = generar(n, (Patron)p);
            if (!a) { printf("sin memoria\n"); return 1; }
            printf("\n== n=%d | %s | desorden adyacente=%.4f ==\n", n, nombre_patron[p], out_of_order_ratio(a, n));
            bench_ordenamiento(a, n);
            bench_busqueda(a, n);
            free(a);
            fflush(stdout);
        }
    }
    return 0;
}
