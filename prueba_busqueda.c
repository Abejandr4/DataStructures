#include "busqueda.h"
#include <math.h>

// prueba de correccion: compara binaria y jump contra la lineal.
// regla: si la lineal encuentra el valor, las otras tambien, y el id que
// regresen debe ser de un registro que de verdad tenga ese valor.

static int errores = 0;

static void revisar(const char* nombre, int id, int objetivo, int existe,
                    const Record* original, int n) {
    if (!existe) {
        if (id != NOT_FOUND) { printf("ERROR %s: dio ID %d para valor ausente %d\n", nombre, id, objetivo); errores++; }
        return;
    }
    if (id == NOT_FOUND) { printf("ERROR %s: no encontro %d que si existe\n", nombre, objetivo); errores++; return; }
    if (id < 0 || id >= n || original[id].value != objetivo) {
        printf("ERROR %s: ID %d no tiene el valor %d\n", nombre, id, objetivo); errores++;
    }
}

static void probar(int n, int rango_min, int rango_max, unsigned semilla) {
    Record* original = (Record*)malloc((size_t)(n > 0 ? n : 1) * sizeof(Record));
    Record* ordenado = (Record*)malloc((size_t)(n > 0 ? n : 1) * sizeof(Record));
    srand(semilla);
    long long ancho = (long long)rango_max - rango_min + 1;
    for (int i = 0; i < n; i++) {
        original[i].original_id = i;
        original[i].value = (int)(rango_min + ((long long)rand() * 32768LL + rand()) % ancho);
    }
    memcpy(ordenado, original, (size_t)n * sizeof(Record));
    merge_sort_records(ordenado, n);
    BSTNode* arbol = buildBalancedBST(ordenado, n);   // bst balanceado desde la vista ordenada

    long long max_bin = 0, max_jump = 0;
    // objetivos: todos los valores presentes (hasta 2000) + varios ausentes
    int pasos = n < 2000 ? 1 : n / 2000;
    for (int k = 0; k <= n + 5; k += pasos) {
        int objetivo;
        int existe;
        if (k < n) { objetivo = original[k].value; existe = 1; }
        else {
            // valores que podrian no existir: se confirma con la lineal
            objetivo = rango_min - 1 - (k - n);
            if (k % 2) objetivo = rango_max + 1 + (k - n);
            existe = 0;
        }
        long long s_lin = 0, s_bin = 0, s_jump = 0, s_bst = 0;
        int id_lin = busqueda_lineal(original, n, objetivo, &s_lin);
        int id_bin = busqueda_binaria(ordenado, n, objetivo, &s_bin);
        int id_jump = busqueda_jump(ordenado, n, objetivo, &s_jump);
        int id_bst = busqueda_bst(arbol, objetivo, &s_bst);
        existe = (id_lin != NOT_FOUND);
        revisar("lineal", id_lin, objetivo, existe, original, n);
        revisar("binaria", id_bin, objetivo, existe, original, n);
        revisar("jump", id_jump, objetivo, existe, original, n);
        revisar("bst", id_bst, objetivo, existe, original, n);
        if (s_bin > max_bin) max_bin = s_bin;
        if (s_jump > max_jump) max_jump = s_jump;
    }
    printf("n=%-6d rango=[%d,%d]  max sondeos: binaria=%lld (techo log2: %d)  jump=%lld (2*raiz: %d)\n",
           n, rango_min, rango_max, max_bin, n > 0 ? (int)ceil(log2((double)n + 1)) : 0,
           max_jump, (int)(2 * sqrt((double)n)) + 1);
    freeBST(arbol);
    free(original);
    free(ordenado);
}

// pruebas de la politica de decision y del reuso de la vista ordenada
static void probar_decision(void) {
    int n = 1000;
    Record* a = (Record*)malloc((size_t)n * sizeof(Record));
    srand(5);
    for (int i = 0; i < n; i++) { a[i].original_id = i; a[i].value = rand() % 100000 - 50000; }
    EstadoBusqueda est;
    estado_iniciar(&est, a, n);
    if (decidir_busqueda(&est, 1).elegida != EST_LINEAL) { printf("ERROR decision: 1 consulta sin ordenar deberia ser Lineal\n"); errores++; }
    if (decidir_busqueda(&est, 100000).elegida == EST_LINEAL) { printf("ERROR decision: 100000 consultas deberia ordenar\n"); errores++; }
    double p1 = 0, p2 = 0;
    estado_preparar(&est, EST_BINARIA, &p1);
    const Record* v1 = est.vista;
    estado_preparar(&est, EST_BINARIA, &p2);          // segunda vez: reuso, no reconstruye
    if (est.vista != v1 || p2 > p1 + 1e-9 + 0.5) { printf("ERROR reuso: la vista se reconstruyo\n"); errores++; }
    if (decidir_busqueda(&est, 1).elegida == EST_LINEAL) { printf("ERROR decision: con vista existente no debe usar Lineal\n"); errores++; }
    estado_liberar(&est);
    merge_sort_records(a, n);                           // ya ordenado: no hace falta preparar nada
    estado_iniciar(&est, a, n);
    if (decidir_busqueda(&est, 1).elegida == EST_LINEAL) { printf("ERROR decision: original ordenado deberia usar Binaria\n"); errores++; }
    estado_liberar(&est);
    free(a);
    estado_iniciar(&est, NULL, 0);
    if (decidir_busqueda(&est, 5).elegida != EST_LINEAL) { printf("ERROR decision: N=0\n"); errores++; }
    printf("Politica de decision y reuso de vista: revisados\n");
}

int main(void) {
    int tamanos[] = {0, 1, 2, 3, 8, 50, 100, 5000, 50000, 500000};
    int cantidad = (int)(sizeof(tamanos) / sizeof(tamanos[0]));
    for (int t = 0; t < cantidad; t++) {
        probar(tamanos[t], -1000000000, 1000000000, 7u + (unsigned)t); // rango ancho
        probar(tamanos[t], -5, 5, 99u + (unsigned)t);                  // rango angosto: muchos duplicados
    }
    // el arreglo de ejemplo del enunciado
    Record ej[8] = {{0,12},{1,-3},{2,8},{3,12},{4,5},{5,0},{6,-3},{7,20}};
    Record ej_ord[8];
    memcpy(ej_ord, ej, sizeof(ej));
    merge_sort_records(ej_ord, 8);
    long long s = 0;
    printf("Ejemplo: lineal(-3)=%d, binaria(-3)=%d, jump(-3)=%d, binaria(7)=%d\n",
           busqueda_lineal(ej, 8, -3, &s), busqueda_binaria(ej_ord, 8, -3, &s),
           busqueda_jump(ej_ord, 8, -3, &s), busqueda_binaria(ej_ord, 8, 7, &s));
    probar_decision();
    printf(errores == 0 ? "TODO OK\n" : "HAY %d ERRORES\n", errores);
    return errores != 0;
}
