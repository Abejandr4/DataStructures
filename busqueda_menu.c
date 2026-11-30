#include "busqueda.h"

#define SEMILLA_LOTE 20261129ULL   // semilla fija: los lotes son reproducibles
#define CORRIDAS 5

static void limpiar_linea(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void imprimir_decision(const DecisionBusqueda* d) {
    printf("\n  Decision tomada ANTES de buscar:\n");
    printf("   N=%d | consultas=%d | vista ordenada: %s | BST: %s\n", d->n, d->consultas,
           d->vista_lista ? "ya existe" : "no existe", d->bst_listo ? "ya existe" : "no existe");
    for (int e = 0; e < EST_CANT; e++) {
        printf("   %-8s prep=%-12.0f por consulta=%-10.1f total=%.0f\n",
               estrategia_nombre((Estrategia)e), d->prep[e], d->por_consulta[e], d->total[e]);
    }
    printf("   Elegida: %s\n   Motivo: %s\n", estrategia_nombre(d->elegida), d->razon);
    if (d->equilibrio > 0) printf("   Segun el modelo, ordenar conviene desde ~%lld consultas.\n", d->equilibrio);
}

static void busqueda_unica(EstadoBusqueda* est) {
    int objetivo;
    printf("Valor a buscar: ");
    if (scanf("%d", &objetivo) != 1) { limpiar_linea(); printf("Entrada invalida.\n"); return; }

    DecisionBusqueda d = decidir_busqueda(est, 1);
    imprimir_decision(&d);
    if (est->n <= 0) { printf("  Resultado: NOT_FOUND\n"); return; }

    double prep = 0.0;
    if (!estado_preparar(est, d.elegida, &prep)) { printf("  Error de memoria al preparar.\n"); return; }
    long long sondeos = 0;
    double t0 = reloj_ms();
    int id = buscar_con(est, d.elegida, objetivo, &sondeos);
    double ms = reloj_ms() - t0;

    printf("\n  Preparacion: %.4f ms | Busqueda: %.4f ms | Sondeos/visitas: %lld\n", prep, ms, sondeos);
    if (id == NOT_FOUND) printf("  Resultado: NOT_FOUND\n");
    else printf("  Resultado: ID original %d (valor %d)\n", id, objetivo);
}

static void busqueda_lote(EstadoBusqueda* est) {
    int q;
    printf("Cantidad de consultas del lote (1..1000000): ");
    if (scanf("%d", &q) != 1 || q < 1 || q > 1000000) { limpiar_linea(); printf("Cantidad invalida.\n"); return; }

    int* cons = generar_consultas(est->original, est->n, q, SEMILLA_LOTE);
    if (cons == NULL) { printf("  Error de memoria.\n"); return; }

    DecisionBusqueda d = decidir_busqueda(est, q);
    imprimir_decision(&d);

    double prep = 0.0;
    if (!estado_preparar(est, d.elegida, &prep)) { printf("  Error de memoria al preparar.\n"); free(cons); return; }

    long long sondeos = 0;
    int aciertos = 0;
    double t0 = reloj_ms();
    for (int i = 0; i < q; i++) {
        if (buscar_con(est, d.elegida, cons[i], &sondeos) != NOT_FOUND) aciertos++;
    }
    double ms = reloj_ms() - t0;

    printf("\n  Preparacion (una vez por lote): %.4f ms | Lote: %.4f ms (%.4f us/consulta)\n",
           prep, ms, ms * 1000.0 / (double)q);
    printf("  Aciertos: %d | Fallos: %d | Sondeos/visitas totales: %lld\n", aciertos, q - aciertos, sondeos);
    printf("  Primeras consultas:\n");
    for (int i = 0; i < q && i < 5; i++) {
        int id = buscar_con(est, d.elegida, cons[i], NULL);
        if (id == NOT_FOUND) printf("    valor %d -> NOT_FOUND\n", cons[i]);
        else printf("    valor %d -> ID %d\n", cons[i], id);
    }
    if (q > 5) printf("    ... (%d consultas mas)\n", q - 5);
    free(cons);
}

static void comparar_todas(EstadoBusqueda* est) {
    int q;
    printf("Cantidad de consultas del lote (1..100000): ");
    if (scanf("%d", &q) != 1 || q < 1 || q > 100000) { limpiar_linea(); printf("Cantidad invalida.\n"); return; }
    if (est->n <= 0) { printf("  Arreglo vacio.\n"); return; }

    int* cons = generar_consultas(est->original, est->n, q, SEMILLA_LOTE);
    if (cons == NULL) { printf("  Error de memoria.\n"); return; }

    DecisionBusqueda d = decidir_busqueda(est, q);
    imprimir_decision(&d);

    MedicionBusqueda med[EST_CANT];
    printf("\n  Midiendo (%d corridas, orden rotado, mediana)...\n", CORRIDAS);
    if (!comparar_estrategias(est->original, est->n, cons, q, CORRIDAS, med)) {
        printf("  Error al medir.\n"); free(cons); return;
    }

    int con_vista = (est->vista != NULL);
    printf("\n  Reloj: %s | tiempos en ms (mediana de %d)\n", reloj_descripcion(), CORRIDAS);
    printf("  %-8s %10s %10s %10s %10s %12s %s\n", "Estrat.", "prep", "consultas", "e2e(1)", "e2e(q)", "sondeos", "ok");
    int mejor = -1;
    double mejor_t = 0.0;
    for (int e = 0; e < EST_CANT; e++) {
        // metrica relevante: si ya hay vista, solo cuenta lo que falta (consultas, y el bst si no existe)
        double rel = con_vista ? med[e].consulta_ms + (e == EST_BST && est->bst == NULL ? med[e].bst_vista_ms : 0.0)
                               : med[e].e2e_q_ms;
        if (mejor < 0 || rel < mejor_t) { mejor = e; mejor_t = rel; }
        printf("  %-8s %10.4f %10.4f %10.4f %10.4f %12lld %s\n", estrategia_nombre((Estrategia)e),
               med[e].prep_ms, med[e].consulta_ms, med[e].e2e_1_ms, med[e].e2e_q_ms, med[e].sondeos,
               med[e].correcto ? "OK" : "FALLO");
    }
    printf("\n  Metrica de comparacion: %s\n", con_vista ? "solo consultas (la vista ya existe)" : "punta a punta con q consultas");
    double rel_pred = con_vista ? med[d.elegida].consulta_ms + (d.elegida == EST_BST && est->bst == NULL ? med[d.elegida].bst_vista_ms : 0.0)
                                : med[d.elegida].e2e_q_ms;
    const char* ver = d.elegida == (Estrategia)mejor ? "COINCIDEN"
                    : (rel_pred <= mejor_t * 1.10 + 0.005 ? "EMPATE (dif < 10% o < 5 us)" : "NO coinciden (explicalo en el informe)");
    printf("  Prediccion del programa: %s | Mas rapida medida: %s | %s\n",
           estrategia_nombre(d.elegida), estrategia_nombre((Estrategia)mejor), ver);
    free(cons);
}

void menu_busqueda(EstadoBusqueda* est) {
    int op = -1;
    while (op != 0) {
        printf("\n=== BUSQUEDA EXACTA POR VALOR ===\n");
        printf("Vista ordenada: %s | BST: %s\n", est->vista ? "lista (se reusa)" : "no existe",
               est->bst ? "listo (se reusa)" : "no existe");
        printf("1. Busqueda unica\n");
        printf("2. Lote de busquedas (consultas generadas con semilla fija)\n");
        printf("3. Comparar todas las estrategias con un lote\n");
        printf("4. Olvidar vista ordenada y BST (para repetir demos)\n");
        printf("0. Volver\n");
        printf("Selecciona: ");
        if (scanf("%d", &op) != 1) { limpiar_linea(); printf("Entrada invalida.\n"); op = -1; continue; }
        switch (op) {
            case 1: busqueda_unica(est); break;
            case 2: busqueda_lote(est); break;
            case 3: comparar_todas(est); break;
            case 4: estado_reiniciar(est); printf("Estructuras liberadas.\n"); break;
            case 0: break;
            default: printf("Opcion invalida\n");
        }
    }
}
