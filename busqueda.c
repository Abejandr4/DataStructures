// necesario para clock_gettime con -std=c11 (en windows se usa queryperformancecounter)
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "busqueda.h"

// raiz cuadrada entera (la parte entera de sqrt(n)) sin usar math.h,
// para no depender de la bandera -lm al compilar.
// hace una busqueda binaria del mayor s tal que s*s <= n.
static int raiz_entera(int n) {
    int inicio = 0;
    int fin = n;
    int resultado = 0;
    while (inicio <= fin) {
        int medio = inicio + (fin - inicio) / 2;
        if ((long long)medio * medio <= n) {
            resultado = medio;
            inicio = medio + 1;
        } else {
            fin = medio - 1;
        }
    }
    return resultado;
}

// ***
// busqueda lineal: revisa uno por uno desde el inicio.
// ***
int busqueda_lineal(const Record* arreglo, int n, int objetivo, long long* sondeos) {
    long long contador = 0;
    int resultado = NOT_FOUND;

    if (arreglo == NULL) n = 0;

    for (int i = 0; i < n; i++) {
        contador++;                              // miramos arreglo[i]
        if (arreglo[i].value == objetivo) {
            resultado = arreglo[i].original_id;  // regresamos el id original, no la posicion
            break;
        }
    }

    if (sondeos != NULL) *sondeos += contador;
    return resultado;
}

// ***
// busqueda binaria: compara con el de en medio y descarta la mitad.
// requiere arreglo ordenado.
// ***
int busqueda_binaria(const Record* ordenado, int n, int objetivo, long long* sondeos) {
    long long contador = 0;
    int resultado = NOT_FOUND;

    if (ordenado == NULL) n = 0;

    int inicio = 0;
    int fin = n - 1;
    while (inicio <= fin) {
        int medio = inicio + (fin - inicio) / 2;
        contador++;                              // miramos ordenado[medio]
        if (ordenado[medio].value == objetivo) {
            resultado = ordenado[medio].original_id;
            break;
        }
        if (ordenado[medio].value < objetivo) {
            inicio = medio + 1;                  // el objetivo esta a la derecha
        } else {
            fin = medio - 1;                     // el objetivo esta a la izquierda
        }
    }

    if (sondeos != NULL) *sondeos += contador;
    return resultado;
}

// ***
// jump search: brinca de bloque en bloque (tamano ~ raiz de n)
// hasta encontrar el bloque donde podria estar, y ahi busca uno por uno.
// requiere arreglo ordenado.
// ***
int busqueda_jump(const Record* ordenado, int n, int objetivo, long long* sondeos) {
    long long contador = 0;
    int resultado = NOT_FOUND;

    if (ordenado == NULL) n = 0;

    int salto = raiz_entera(n);     // tamano del bloque
    int anterior = 0;               // donde empieza el bloque actual
    int siguiente = salto;          // donde termina (sin incluir) el bloque actual

    // fase 1: brincar mientras el ultimo elemento del bloque sea menor al objetivo.
    while (anterior < n) {
        int ultimo = (siguiente < n ? siguiente : n) - 1;
        contador++;                                  // miramos ordenado[ultimo]
        if (ordenado[ultimo].value >= objetivo) {
            break;                                   // si existe, esta en este bloque
        }
        anterior = siguiente;
        siguiente = siguiente + salto;
    }

    // fase 2: busqueda lineal solo dentro del bloque encontrado.
    if (anterior < n) {
        int limite = (siguiente < n) ? siguiente : n;
        for (int i = anterior; i < limite; i++) {
            contador++;                              // miramos ordenado[i]
            if (ordenado[i].value == objetivo) {
                resultado = ordenado[i].original_id;
                break;
            }
            if (ordenado[i].value > objetivo) {
                break;                               // ya nos pasamos: no esta
            }
        }
    }

    if (sondeos != NULL) *sondeos += contador;
    return resultado;
}

// ***
// busqueda en bst (seccion 5): baja por el arbol comparando.
// regresa el primer id guardado en el nodo encontrado.
// ***
int busqueda_bst(const BSTNode* raiz, int objetivo, long long* visitas) {
    long long contador = 0;
    int resultado = NOT_FOUND;
    const BSTNode* actual = raiz;

    while (actual != NULL) {
        contador++;                                  // visitamos un nodo
        if (objetivo == actual->data) {
            if (actual->ids_head != NULL) resultado = actual->ids_head->id;
            break;
        }
        actual = (objetivo < actual->data) ? actual->left : actual->right;
    }

    if (visitas != NULL) *visitas += contador;
    return resultado;
}

// ***
// reloj monotonico
// ***
#if defined(_WIN32)
#include <windows.h>
double reloj_ms(void) {
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}
const char* reloj_descripcion(void) { return "QueryPerformanceCounter (monotonico)"; }
#else
#include <time.h>
double reloj_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}
const char* reloj_descripcion(void) { return "clock_gettime(CLOCK_MONOTONIC)"; }
#endif

// ***
// estado + decision de busqueda
// ***

// --- constantes del modelo de costo (unidad: "sondeos equivalentes") ---
// supuesto de carga: la mitad de las consultas acierta y la mitad falla.
#define COSTO_LINEAL_FACTOR   0.75   // acierto ~ n/2 sondeos, fallo = n  ->  promedio 0.75 n
#define COSTO_JUMP_FACTOR     1.25   // ~ 1.25 * raiz(n) sondeos (bloques + barrido del bloque)
#define PESO_NODO_BST         6.0    // construir el bst: ~2 malloc por registro (nodo + id)
#define COSTO_COPIA           1.0    // copiar el arreglo para ordenar: n
#define PESO_ORDEN            8.0    // un paso de ordenamiento cuesta ~8 sondeos lineales (calibrado con bench_busqueda)

const char* estrategia_nombre(Estrategia e) {
    switch (e) {
        case EST_LINEAL:  return "Lineal";
        case EST_BINARIA: return "Binaria";
        case EST_JUMP:    return "Jump";
        case EST_BST:     return "BST";
        default:          return "?";
    }
}

void estado_iniciar(EstadoBusqueda* est, const Record* original, int n) {
    est->original = original;
    est->n = n;
    est->original_ordenado = is_nondecreasing(original, n);
    est->vista_propia = NULL;
    est->vista = NULL;
    est->bst = NULL;
}

void estado_reiniciar(EstadoBusqueda* est) {
    freeBST(est->bst);
    free(est->vista_propia);
    est->bst = NULL;
    est->vista_propia = NULL;
    est->vista = NULL;
}

void estado_liberar(EstadoBusqueda* est) {
    estado_reiniciar(est);
}

// prepara lo que necesita la estrategia (vista ordenada y/o bst) y lo deja guardado.
// si ya estaba listo no hace nada (reuso).
int estado_preparar(EstadoBusqueda* est, Estrategia e, double* prep_ms) {
    double t0 = reloj_ms();
    if (prep_ms) *prep_ms = 0.0;
    if (e == EST_LINEAL || est->n <= 0) return 1;

    if (est->vista == NULL) {
        if (est->original_ordenado) {
            est->vista = est->original;               // ya esta ordenado: no se copia nada
        } else {
            SortDecision dec = decide_sort_policy(est->original, est->n, 0, 0);
            SortAlgorithm alg = dec.ran_sorting ? dec.algorithm : SORT_MERGE;
            Record* v = (Record*)malloc((size_t)est->n * sizeof(Record));
            if (v == NULL) return 0;
            if (!run_sort_algorithm(est->original, v, est->n, alg, NULL)) { free(v); return 0; }
            est->vista_propia = v;
            est->vista = v;
        }
    }
    if (e == EST_BST && est->bst == NULL) {
        est->bst = buildBalancedBST(est->vista, est->n);
        if (est->bst == NULL) return 0;
    }
    if (prep_ms) *prep_ms = reloj_ms() - t0;
    return 1;
}

int buscar_con(const EstadoBusqueda* est, Estrategia e, int objetivo, long long* sondeos) {
    switch (e) {
        case EST_LINEAL:  return busqueda_lineal(est->original, est->n, objetivo, sondeos);
        case EST_BINARIA: return busqueda_binaria(est->vista, est->n, objetivo, sondeos);
        case EST_JUMP:    return busqueda_jump(est->vista, est->n, objetivo, sondeos);
        case EST_BST:     return busqueda_bst(est->bst, objetivo, sondeos);
        default:          return NOT_FOUND;
    }
}

static int log2_techo(int n) {          // ceil(log2(n + 1)) sin math.h
    int bits = 0;
    long long v = 1;
    while (v < (long long)n + 1) { v *= 2; bits++; }
    return bits;
}

static double costo_ordenar(const SortDecision* d, int n) {
    switch (d->algorithm) {
        case SORT_INSERTION: return (double)n + d->out_of_order_ratio * (double)n * (double)n / 2.0;
        case SORT_MERGE:     return (double)n * (double)log2_techo(n);
        case SORT_COUNTING:  return 3.0 * (double)n + (double)d->value_range;
        default:             return 0.0;
    }
}

DecisionBusqueda decidir_busqueda(const EstadoBusqueda* est, int consultas) {
    DecisionBusqueda d;
    memset(&d, 0, sizeof(d));
    int n = est->n;
    d.n = n;
    d.consultas = consultas;
    d.vista_lista = (est->vista != NULL);
    d.bst_listo = (est->bst != NULL);
    d.equilibrio = -1;
    d.elegida = EST_LINEAL;

    if (n <= 0) {
        snprintf(d.razon, sizeof(d.razon), "No hay datos (N = 0): toda consulta es NOT_FOUND.");
        return d;
    }

    // costo de tener una vista ordenada lista
    double prep_vista = 0.0;
    if (!d.vista_lista && !est->original_ordenado) {
        SortDecision sd = decide_sort_policy(est->original, n, 0, 0);
        d.alg_orden = sd.ran_sorting ? sd.algorithm : SORT_MERGE;
        sd.algorithm = d.alg_orden;
        prep_vista = COSTO_COPIA * (double)n + PESO_ORDEN * costo_ordenar(&sd, n);
    }
    double prep_bst = d.bst_listo ? 0.0 : PESO_NODO_BST * (double)n;

    double log2n = (double)log2_techo(n);
    double raiz = (double)raiz_entera(n);

    d.prep[EST_LINEAL] = 0.0;
    d.por_consulta[EST_LINEAL] = COSTO_LINEAL_FACTOR * (double)n;
    d.prep[EST_BINARIA] = prep_vista;
    d.por_consulta[EST_BINARIA] = log2n;
    d.prep[EST_JUMP] = prep_vista;
    d.por_consulta[EST_JUMP] = COSTO_JUMP_FACTOR * raiz + 1.0;
    d.prep[EST_BST] = prep_vista + prep_bst;
    d.por_consulta[EST_BST] = log2n;

    for (int e = 0; e < EST_CANT; e++) {
        d.total[e] = d.prep[e] + (double)consultas * d.por_consulta[e];
        if (d.total[e] < d.total[d.elegida]) d.elegida = (Estrategia)e;   // empate: gana la mas simple
    }

    // a partir de cuantas consultas conviene ordenar (binaria vs lineal)
    double ahorro = d.por_consulta[EST_LINEAL] - d.por_consulta[EST_BINARIA];
    if (ahorro > 0.0) {
        d.equilibrio = (long long)(d.prep[EST_BINARIA] / ahorro) + 1;
        if (d.prep[EST_BINARIA] == 0.0) d.equilibrio = 1;
    }

    if (d.elegida == EST_LINEAL && ahorro <= 0.0) {
        snprintf(d.razon, sizeof(d.razon),
                 "Con N=%d la busqueda lineal ya cuesta igual o menos por consulta que las alternativas.", n);
    } else if (d.elegida == EST_LINEAL) {
        snprintf(d.razon, sizeof(d.razon),
                 "Con %d consulta(s) no se paga preparar una vista ordenada (costo %.0f vs ahorro de %.0f por consulta).",
                 consultas, prep_vista, ahorro);
    } else if (d.vista_lista || est->original_ordenado) {
        snprintf(d.razon, sizeof(d.razon),
                 "Ya hay vista ordenada (preparacion 0): cada consulta cuesta ~%.0f sondeos en vez de ~%.0f.",
                 d.por_consulta[d.elegida], d.por_consulta[EST_LINEAL]);
    } else {
        snprintf(d.razon, sizeof(d.razon),
                 "Ordenar (%s) cuesta ~%.0f una vez y %d consultas lo amortizan (equilibrio ~%lld consultas).",
                 sort_algorithm_label(d.alg_orden), prep_vista, consultas, d.equilibrio);
    }
    return d;
}

// ***
// consultas reproducibles + medicion
// ***
static unsigned long long rng_siguiente(unsigned long long* s) {      // xorshift64*
    unsigned long long x = *s;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    *s = x;
    return x * 2685821657736338717ULL;
}

static int rng_rango(unsigned long long* s, int lo, int hi) {
    unsigned long long ancho = (unsigned long long)((long long)hi - (long long)lo + 1);
    return (int)((long long)lo + (long long)(rng_siguiente(s) % ancho));
}

int* generar_consultas(const Record* original, int n, int q, unsigned long long semilla) {
    if (q <= 0) return NULL;
    int* cons = (int*)malloc((size_t)q * sizeof(int));
    if (cons == NULL) return NULL;
    if (n <= 0) { for (int i = 0; i < q; i++) cons[i] = i; return cons; }

    Record* ref = (Record*)malloc((size_t)n * sizeof(Record));       // referencia ordenada (temporal)
    int* dup = (int*)malloc((size_t)n * sizeof(int));                // valores que se repiten
    if (ref == NULL || dup == NULL) { free(ref); free(dup); free(cons); return NULL; }
    memcpy(ref, original, (size_t)n * sizeof(Record));
    merge_sort_records(ref, n);
    int ndup = 0;
    for (int i = 0; i + 1 < n; i++) {
        if (ref[i].value == ref[i + 1].value && (ndup == 0 || dup[ndup - 1] != ref[i].value)) dup[ndup++] = ref[i].value;
    }
    int minv = ref[0].value, maxv = ref[n - 1].value;
    unsigned long long s = semilla ? semilla : 88172645463325252ULL;

    for (int i = 0; i < q; i++) {
        int tipo = i % 10;
        if (tipo < 4) {
            cons[i] = original[rng_rango(&s, 0, n - 1)].value;                       // acierto
        } else if (tipo == 4) {
            cons[i] = ndup > 0 ? dup[rng_rango(&s, 0, ndup - 1)]                     // acierto con duplicados
                               : original[rng_rango(&s, 0, n - 1)].value;
        } else if (tipo % 2 == 1) {
            int v = minv, hallado = 0;                                               // fallo dentro del rango
            for (int intento = 0; intento < 30 && !hallado; intento++) {
                v = rng_rango(&s, minv, maxv);
                hallado = (busqueda_binaria(ref, n, v, NULL) == NOT_FOUND);
            }
            if (!hallado) v = (maxv < 2000000000 - 1 && maxv < 2147483647) ? maxv + 1 : minv - 1;
            cons[i] = v;
        } else {
            long long fuera = (i % 4 == 0) ? (long long)minv - 1 - (long long)(i % 97)    // fallo fuera de rango
                                           : (long long)maxv + 1 + (long long)(i % 97);
            if (fuera > 2147483647LL) fuera = (long long)minv - 1;
            if (fuera < -2147483647LL - 1) fuera = (long long)maxv + 1;
            cons[i] = (int)fuera;
        }
    }
    free(ref);
    free(dup);
    return cons;
}

static volatile long long sumidero;   // consume resultados para que el compilador no elimine las busquedas

static int cmp_double(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}

static double mediana(double* v, int k) {
    qsort(v, (size_t)k, sizeof(double), cmp_double);
    return (k % 2) ? v[k / 2] : 0.5 * (v[k / 2 - 1] + v[k / 2]);
}

// construye desde los registros cargados lo que necesita la estrategia (copia + orden + bst).
static int preparar_completo(const Record* original, int n, Estrategia e, int ordenado, SortAlgorithm alg,
                             Record** v_propia, const Record** vista, BSTNode** arbol) {
    *v_propia = NULL; *vista = original; *arbol = NULL;
    if (e == EST_LINEAL || n <= 0) return 1;
    if (!ordenado) {
        Record* v = (Record*)malloc((size_t)n * sizeof(Record));
        if (v == NULL) return 0;
        if (!run_sort_algorithm(original, v, n, alg, NULL)) { free(v); return 0; }
        *v_propia = v;
        *vista = v;
    }
    if (e == EST_BST) {
        *arbol = buildBalancedBST(*vista, n);
        if (*arbol == NULL) { free(*v_propia); *v_propia = NULL; return 0; }
    }
    return 1;
}

static long long correr_consultas(const Record* original, int n, Estrategia e, const Record* vista,
                                  const BSTNode* arbol, const int* cons, int q) {
    long long suma = 0;
    switch (e) {
        case EST_LINEAL:  for (int i = 0; i < q; i++) suma += busqueda_lineal(original, n, cons[i], NULL); break;
        case EST_BINARIA: for (int i = 0; i < q; i++) suma += busqueda_binaria(vista, n, cons[i], NULL); break;
        case EST_JUMP:    for (int i = 0; i < q; i++) suma += busqueda_jump(vista, n, cons[i], NULL); break;
        case EST_BST:     for (int i = 0; i < q; i++) suma += busqueda_bst(arbol, cons[i], NULL); break;
        default: break;
    }
    return suma;
}

// verificacion fuera del tiempo: respuesta valida contra el oraculo lineal + conteo de sondeos.
static int verificar_estrategia(const Record* original, int n, Estrategia e, const Record* vista,
                                const BSTNode* arbol, const int* cons, int q, long long* sondeos) {
    int ok = 1;
    *sondeos = 0;
    for (int i = 0; i < q; i++) {
        int obj = cons[i], id = NOT_FOUND;
        switch (e) {
            case EST_LINEAL:  id = busqueda_lineal(original, n, obj, sondeos); break;
            case EST_BINARIA: id = busqueda_binaria(vista, n, obj, sondeos); break;
            case EST_JUMP:    id = busqueda_jump(vista, n, obj, sondeos); break;
            case EST_BST:     id = busqueda_bst(arbol, obj, sondeos); break;
            default: break;
        }
        int existe = (busqueda_lineal(original, n, obj, NULL) != NOT_FOUND);
        if (!existe) { if (id != NOT_FOUND) ok = 0; continue; }
        if (id == NOT_FOUND) { ok = 0; continue; }
        int valido = 0;
        if (id >= 0 && id < n && original[id].original_id == id) valido = (original[id].value == obj);
        else for (int k = 0; k < n && !valido; k++) valido = (original[k].original_id == id && original[k].value == obj);
        if (!valido) ok = 0;
    }
    return ok;
}

int comparar_estrategias(const Record* original, int n, const int* consultas, int q,
                         int trials, MedicionBusqueda out[EST_CANT]) {
    memset(out, 0, sizeof(MedicionBusqueda) * EST_CANT);
    if (n <= 0 || q <= 0 || trials <= 0 || trials > 31) return 0;

    int ordenado = is_nondecreasing(original, n);
    SortDecision dec = decide_sort_policy(original, n, 0, 0);          // decision fuera del tiempo
    SortAlgorithm alg = dec.ran_sorting ? dec.algorithm : SORT_MERGE;

    double tp[EST_CANT][31], tb[EST_CANT][31], tc[EST_CANT][31], t1[EST_CANT][31], tq[EST_CANT][31];

    // verificacion y conteo de sondeos (una vez, fuera de los intervalos medidos)
    for (int e = 0; e < EST_CANT; e++) {
        Record* vp; const Record* vista; BSTNode* arbol;
        if (!preparar_completo(original, n, (Estrategia)e, ordenado, alg, &vp, &vista, &arbol)) return 0;
        out[e].correcto = verificar_estrategia(original, n, (Estrategia)e, vista, arbol, consultas, q, &out[e].sondeos);
        free(vp); freeBST(arbol);
    }

    for (int t = 0; t < trials; t++) {
        for (int k = 0; k < EST_CANT; k++) {
            int e = (k + t) % EST_CANT;                                 // orden rotado entre corridas
            Record* vp; const Record* vista; BSTNode* arbol;
            double a, b;

            // 1) preparacion desde los registros cargados + 2) consultas con la estructura ya lista
            a = reloj_ms();
            int ok = preparar_completo(original, n, (Estrategia)e, ordenado, alg, &vp, &vista, &arbol);
            b = reloj_ms();
            if (!ok) return 0;
            tp[e][t] = b - a;
            a = reloj_ms();
            sumidero += correr_consultas(original, n, (Estrategia)e, vista, arbol, consultas, q);
            b = reloj_ms();
            tc[e][t] = b - a;
            free(vp); freeBST(arbol);

            // 3) solo el bst, con la vista ya lista
            tb[e][t] = 0.0;
            if (e == EST_BST) {
                Record* vp2 = NULL; const Record* vista2 = original; BSTNode* ar2 = NULL;
                preparar_completo(original, n, EST_BINARIA, ordenado, alg, &vp2, &vista2, &ar2);
                a = reloj_ms();
                ar2 = buildBalancedBST(vista2, n);
                b = reloj_ms();
                tb[e][t] = b - a;
                freeBST(ar2); free(vp2);
            }

            // 4) punta a punta con 1 consulta
            a = reloj_ms();
            ok = preparar_completo(original, n, (Estrategia)e, ordenado, alg, &vp, &vista, &arbol);
            sumidero += correr_consultas(original, n, (Estrategia)e, vista, arbol, &consultas[(t * 7) % q], 1);
            b = reloj_ms();
            t1[e][t] = b - a;
            free(vp); freeBST(arbol);

            // 5) punta a punta con las q consultas (preparacion cobrada una sola vez)
            a = reloj_ms();
            ok = preparar_completo(original, n, (Estrategia)e, ordenado, alg, &vp, &vista, &arbol);
            sumidero += correr_consultas(original, n, (Estrategia)e, vista, arbol, consultas, q);
            b = reloj_ms();
            tq[e][t] = b - a;
            free(vp); freeBST(arbol);
            (void)ok;
        }
    }
    for (int e = 0; e < EST_CANT; e++) {
        out[e].prep_ms = mediana(tp[e], trials);
        out[e].bst_vista_ms = mediana(tb[e], trials);
        out[e].consulta_ms = mediana(tc[e], trials);
        out[e].e2e_1_ms = mediana(t1[e], trials);
        out[e].e2e_q_ms = mediana(tq[e], trials);
    }
    return 1;
}
