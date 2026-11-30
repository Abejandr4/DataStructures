#ifndef BUSQUEDA_H
#define BUSQUEDA_H

#include "estructuras.h"

// lo que regresan las busquedas cuando el valor no existe.
// los ids originales empiezan en 0, asi que -1 nunca se confunde con un id.
#define NOT_FOUND -1

// todas regresan el id original de un registro con ese valor (o not_found).
// "sondeos" es un contador opcional: cada vez que se mira un elemento del
// arreglo (o un nodo del bst) se le suma 1. si no lo quieres, pasa null.

// funciona con cualquier arreglo (ordenado o no).
int busqueda_lineal(const Record* arreglo, int n, int objetivo, long long* sondeos);

// estas dos solo funcionan si el arreglo esta ordenado de menor a mayor por valor.
int busqueda_binaria(const Record* ordenado, int n, int objetivo, long long* sondeos);
int busqueda_jump(const Record* ordenado, int n, int objetivo, long long* sondeos);

// bst de la seccion 5 (regresa el primer id guardado en el nodo). cuenta nodos visitados.
int busqueda_bst(const BSTNode* raiz, int objetivo, long long* visitas);

// ***
// estrategias y decision (punto 4)
// ***
typedef enum { EST_LINEAL = 0, EST_BINARIA, EST_JUMP, EST_BST, EST_CANT } Estrategia;
const char* estrategia_nombre(Estrategia e);

// estado de busqueda: guarda la vista ordenada y el bst para reusarlos
// mientras el dataset no cambie (no se vuelven a construir en cada lote).
typedef struct {
    const Record* original;   // arreglo maestro (no se modifica ni se libera aqui)
    int n;
    int original_ordenado;    // 1 si el original ya esta en orden no decreciente
    Record* vista_propia;     // copia ordenada propia (null si no hizo falta)
    const Record* vista;      // vista ordenada lista (original o vista_propia), null si no existe
    BSTNode* bst;             // bst balanceado construido desde la vista (null si no existe)
} EstadoBusqueda;

void estado_iniciar(EstadoBusqueda* est, const Record* original, int n);
void estado_liberar(EstadoBusqueda* est);
void estado_reiniciar(EstadoBusqueda* est);   // olvida vista y bst (para repetir demos)
int  estado_preparar(EstadoBusqueda* est, Estrategia e, double* prep_ms);  // 1 = ok

// decision tomada antes de buscar. metrica: trabajo total estimado
//   total = preparacion + consultas * costo_por_consulta
// en "sondeos equivalentes" (ver constantes en busqueda.c).
typedef struct {
    Estrategia elegida;
    int n, consultas;
    int vista_lista, bst_listo;
    SortAlgorithm alg_orden;      // algoritmo con el que se ordenaria (si hace falta)
    double prep[EST_CANT];
    double por_consulta[EST_CANT];
    double total[EST_CANT];
    long long equilibrio;         // consultas a partir de las que conviene ordenar (-1 = nunca)
    char razon[256];
} DecisionBusqueda;

DecisionBusqueda decidir_busqueda(const EstadoBusqueda* est, int consultas);

// busca con la estrategia dada. precondicion: estado_preparar() ya se llamo con esa estrategia.
int buscar_con(const EstadoBusqueda* est, Estrategia e, int objetivo, long long* sondeos);

// ***
// medicion (protocolo de tiempos)
// ***
double reloj_ms(void);                // reloj monotonico, en milisegundos
const char* reloj_descripcion(void);

// consultas reproducibles: 40% aciertos, 10% aciertos con valor duplicado (si hay),
// 50% fallos (la mitad dentro del rango, la mitad fuera). regresa arreglo malloc (liberalo).
int* generar_consultas(const Record* original, int n, int q, unsigned long long semilla);

typedef struct {
    double prep_ms;       // mediana: copiar + ordenar (+ bst) desde los registros cargados
    double bst_vista_ms;  // mediana: solo construir el bst con la vista ya lista (solo est_bst)
    double consulta_ms;   // mediana: solo las q consultas, con la estructura ya construida
    double e2e_1_ms;      // mediana: preparar + 1 consulta (de punta a punta)
    double e2e_q_ms;      // mediana: preparar + q consultas (preparacion cobrada una vez)
    long long sondeos;    // sondeos/visitas totales del lote (corrida de verificacion)
    int correcto;         // 1 si todas las respuestas son validas
} MedicionBusqueda;

// compara todas las estrategias con las mismas consultas: 'trials' corridas, orden rotado,
// medianas. i/o, impresion y verificacion quedan fuera de los intervalos medidos.
int comparar_estrategias(const Record* original, int n, const int* consultas, int q,
                         int trials, MedicionBusqueda out[EST_CANT]);

// menu interactivo del punto 4 (busqueda unica, lote, comparacion).
void menu_busqueda(EstadoBusqueda* est);

#endif
