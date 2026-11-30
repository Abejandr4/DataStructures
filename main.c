#include "estructuras.h"

static void print_records_preview(const Record* arr, int n, int max_show) {
    if (!arr || n <= 0) {
        printf("[Sin registros]\n");
        return;
    }
    int limit = n < max_show ? n : max_show;
    for (int i = 0; i < limit; i++) {
        printf("  idx=%d | ID: %d | Valor: %d\n", i, arr[i].original_id, arr[i].value);
    }
    if (n > limit) {
        printf("  ... (%d registros mas; total=%d)\n", n - limit, n);
    }
}

static void print_policy_summary(const char* title, const SortDecision* dec, double elapsed_ms, int verified) {
    printf("\n--- %s ---\n", title);
    printf("  N = %d | Clase: %s\n", dec->n, size_class_label(dec->size_class));
    if (dec->n > 0) {
        printf("  Min=%d, Max=%d, Rango=%lld | Desorden adyacente=%.4f\n",
               dec->min_value, dec->max_value, dec->value_range, dec->out_of_order_ratio);
    }
    printf("  Se ejecuto ordenamiento?: %s\n", dec->ran_sorting ? "SI" : "NO");
    printf("  Algoritmo elegido: %s\n", sort_algorithm_label(dec->algorithm));
    if (dec->ran_sorting) {
        printf("  Tiempo: %.4f ms | Verificacion: %s\n",
               elapsed_ms, verified ? "OK (no decreciente + pares exactos)" : "FALLO");
    }
    printf("  Motivo: %s\n", dec->reason);
}

static int binary_search_sorted(const Record* sorted, int n, int target) {
    if (!sorted || n <= 0) return -1;
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (sorted[mid].value == target) return mid;
        if (sorted[mid].value < target) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

static int linear_search_unsorted(const Record* arr, int n, int target) {
    if (!arr || n <= 0) return -1;
    for (int i = 0; i < n; i++) {
        if (arr[i].value == target) return i;
    }
    return -1;
}

int main(int argc, char** argv) {
    const char* filename = (argc > 1) ? argv[1] : "readings.txt";
    int count = 0;
    Record* master_array = load_and_validate(filename, &count);

    if (master_array == NULL && count > 0) {
        printf("Fallo al inicializar los datos.\n");
        return 1;
    }

    Record* ranked_view = NULL;
    int ranked_ready = 0;

    printf("Archivo: %s | Registros cargados: %d\n", filename, count);

    int opcion = -1;
    while (opcion != 0) {
        printf("\n=== MENU PRINCIPAL ===\n");
        printf("1. Mostrar lecturas en orden de llegada\n");
        printf("2. Mostrar lecturas ordenadas por valor creciente\n");
        printf("3. Preparar vista ordenada para un lote de busquedas\n");
        printf("4. Lista Ligada Simple (crear, mostrar y borrar por ID)\n");
        printf("5. Pila / Stack (push, peek, pop x2)\n");
        printf("6. Cola / Queue (enqueue, dequeue total, enqueue de nuevo)\n");
        printf("7. Lista Circular (vuelta completa + 1 paso)\n");
        printf("8. Lista Doble (recorrer y borrar nodo interior)\n");
        printf("9. Arbol BST (indice de valores, busqueda, in-order)\n");
        printf("10. Comparar alturas: BST por orden de archivo vs. por valor creciente\n");
        printf("11. Grafo (listas de adyacencia, BFS, DFS)\n");
        printf("12. Reporte de grafo (conteos, fuente 0)\n");
        printf("0. Salir\n");
        printf("Selecciona: ");

        if (scanf("%d", &opcion) != 1) {
            printf("Entrada invalida.\n");
            while (getchar() != '\n') {}
            continue;
        }

        switch (opcion) {
            case 1: {
                printf("\n[Solicitud 1] Lecturas en orden de llegada:\n");
                print_records_preview(master_array, count, 10);
                int nondec = is_nondecreasing(master_array, count);
                printf("  Original ya en orden no decreciente?: %s\n", nondec ? "SI" : "NO");
                SortDecision dec = decide_sort_policy(master_array, count, 0, 0);
                dec.ran_sorting = 0;
                dec.algorithm = SORT_NONE;
                dec.reason = "Solicitud 1: muestra la secuencia original sin ordenar.";
                print_policy_summary("Solicitud 1", &dec, 0.0, 1);
                break;
            }

            case 2: {
                SortDecision dec = decide_sort_policy(master_array, count, 0, 0);
                double ms = 0.0;
                int ok = 1;
                ranked_ready = 0;

                if (count > 0) {
                    free(ranked_view);
                    ranked_view = (Record*)malloc((size_t)count * sizeof(Record));
                    if (ranked_view != NULL) {
                        if (dec.ran_sorting) {
                            run_sort_algorithm(master_array, ranked_view, count, dec.algorithm, &ms);
                        } else {
                            memcpy(ranked_view, master_array, (size_t)count * sizeof(Record));
                        }
                        ranked_ready = 1;
                        ok = verify_sorted_view(master_array, ranked_view, count);
                        printf("\n[Solicitud 2] Vista ordenada por valor creciente:\n");
                        print_records_preview(ranked_view, count, 10);
                    } else {
                        ok = 0;
                        printf("\n[Solicitud 2] No se pudo asignar memoria.\n");
                    }
                } else {
                    printf("\n[Solicitud 2] Arreglo vacio (N = 0).\n");
                }
                print_policy_summary("Solicitud 2", &dec, ms, ok);
                break;
            }

            case 3: {
                int batch_size = 0;
                printf("Cantidad de busquedas en el lote: ");
                if (scanf("%d", &batch_size) != 1) batch_size = 1;

                SortDecision dec = decide_sort_policy(master_array, count, 1, batch_size);
                double ms = 0.0;
                int ok = 1;
                ranked_ready = 0;

                if (count > 0) {
                    free(ranked_view);
                    ranked_view = (Record*)malloc((size_t)count * sizeof(Record));
                    if (ranked_view != NULL) {
                        if (dec.ran_sorting) {
                            run_sort_algorithm(master_array, ranked_view, count, dec.algorithm, &ms);
                        } else {
                            memcpy(ranked_view, master_array, (size_t)count * sizeof(Record));
                        }
                        ranked_ready = 1;
                        ok = verify_sorted_view(master_array, ranked_view, count);
                    } else {
                        ok = 0;
                    }
                }

                print_policy_summary("Solicitud 3", &dec, ms, ok);

                if (count > 0 && ranked_ready) {
                    int target = master_array[0].value;
                    int pos = dec.ran_sorting ? binary_search_sorted(ranked_view, count, target)
                                              : linear_search_unsorted(master_array, count, target);
                    printf("  Prueba de busqueda para valor %d -> indice %d\n", target, pos);
                }
                break;
            }

            case 4: {
                printf("\n-- Operando sobre Lista Ligada Simple --\n");
                Node* head = NULL;
                for (int i = 0; i < count; i++) {
                    head = append_to_list(head, master_array[i]);
                }
                printf("Lista creada. Mostrando primeros 5 elementos:\n");
                traverse_list(head, 5);

                int target;
                printf("\nIngresa el ID que deseas eliminar de esta lista temporal: ");
                if (scanf("%d", &target) == 1) {
                    head = remove_from_list(head, target);
                    printf("\nMostrando lista despues de eliminacion:\n");
                    traverse_list(head, 5);
                }
                free_list(head);
                printf("\nMemoria de la lista temporal liberada.\n");
                break;
            }

            case 5: {
                printf("\n-- Operando sobre Pila Ligada (Stack) --\n");
                Node* top = NULL;
                for (int i = 0; i < count; i++) {
                    top = push_stack(top, master_array[i]);
                }
                peek_stack(top);
                top = pop_stack(top);
                top = pop_stack(top);
                free_list(top);
                printf("\nMemoria de la pila temporal liberada.\n");
                break;
            }

            case 6: {
                printf("\n-- Operando sobre Cola Ligada (Queue) --\n");
                Node* front = NULL;
                Node* rear = NULL;
                for (int i = 0; i < count; i++) {
                    rear = enqueue(rear, &front, master_array[i]);
                }
                printf("Vaciando la cola:\n");
                while (front != NULL) {
                    dequeue(&front);
                }
                rear = NULL;
                printf("\nEncolando un registro nuevamente:\n");
                if (count > 0) {
                    rear = enqueue(rear, &front, master_array[0]);
                    printf("Encolado ID: %d\n", front->data.original_id);
                }
                free_list(front);
                printf("\nMemoria de la cola temporal liberada.\n");
                break;
            }

            case 7: {
                printf("\n-- Operando sobre Lista Circular --\n");
                Node* head_circ = NULL;
                for (int i = 0; i < count; i++) {
                    head_circ = append_to_circular(head_circ, master_array[i]);
                }
                traverse_circular_special(head_circ);
                free_circular(head_circ);
                printf("\nMemoria de la lista circular liberada.\n");
                break;
            }

            case 8: {
                printf("\n-- Operando sobre Lista Doblemente Ligada --\n");
                DoubleNode* head_double = NULL;
                for (int i = 0; i < count; i++) {
                    head_double = append_to_double(head_double, master_array[i]);
                }
                printf("Recorrido hacia ADELANTE (limitado a 5):\n");
                traverse_double_forward(head_double, 5);
                printf("\nRecorrido hacia ATRAS (limitado a 5):\n");
                traverse_double_backward(head_double, 5);

                int target;
                printf("\nIngresa el ID de un nodo INTERIOR que desees eliminar: ");
                if (scanf("%d", &target) == 1) {
                    head_double = remove_interior_double(head_double, target);
                    printf("\nLista despues de la operacion (hacia adelante):\n");
                    traverse_double_forward(head_double, 5);
                }
                free_double_list(head_double);
                printf("\nMemoria de la lista doble liberada.\n");
                break;
            }
            case 9: {
                    printf("\n-- Arbol Binario de Busqueda --\n");
                    if (count == 0) { printf("Arreglo vacio.\n"); break; }
                    BSTNode *root = NULL;
                    int ok = 1;

                    if (count <= 10000) {                       /* pequeno/mediano: insertar en orden de archivo */
                        for (int i = 0; i < count && ok; i++)
                            root = insertNodeBST(root, master_array[i], &ok);
                        printf("Construido insertando en orden de archivo.\n");
                    } else {                                    /* grande/muy grande: balanceado desde vista ordenada */
                        SortDecision dec = decide_sort_policy(master_array, count, 0, 0);
                        Record *tmp = (Record*)malloc((size_t)count * sizeof(Record));
                        double ms = 0.0;
                        if (!tmp) { printf("Sin memoria.\n"); break; }
                        if (dec.ran_sorting) {
                            if (!run_sort_algorithm(master_array, tmp, count, dec.algorithm, &ms)) {
                                printf("Fallo el ordenamiento.\n");
                                free(tmp);
                                break;
                            }
                        } else {
                            memcpy(tmp, master_array, (size_t)count * sizeof(Record));
                            if (!is_nondecreasing(tmp, count)) {
                                if (!run_sort_algorithm(master_array, tmp, count, SORT_MERGE, &ms)) {
                                    printf("Fallo el ordenamiento.\n");
                                    free(tmp);
                                    break;
                                }
                            }
                        }
                        root = buildBalancedBST(tmp, count);
                        ok = (root != NULL);
                        free(tmp);
                        printf("Construido balanceado desde vista ordenada.\n");
                    }
                    if (!ok) { printf("Error de memoria.\n"); freeBST(root); break; }

                    printf("Altura del arbol: %d\n", heightBST(root));

                    if (count <= 50) {
                        printf("\nClaves distintas con frecuencia (in-order):\n");
                        inOrder(root);

                        printf("\nPre-order:");
                        preOrder(root);
                        printf("\n");

                        printf("Post-order:");
                        postOrder(root);
                        printf("\n");

                        printf("\nArbol (girado 90 grados: derecha arriba, izquierda abajo):\n");
                        printTreeBST(root, 0);
                    } else {
                        printf("\nVista previa in-order (primeras 20 claves distintas):\n");
                        int left = 20;
                        inOrderLimited(root, &left);
                    }

                int target;
                printf("\nValor a buscar: ");
                if (scanf("%d", &target) == 1) {
                    BSTNode *f = LookUpBSTTrace(root, target);
                    if (f) {
                        printf("  IDs asociados (%d):", f->freq);
                        int shown = 0;
                        for (IDNode *p = f->ids_head; p && shown < 20; p = p->next, shown++)
                            printf(" %d", p->id);
                        if (f->freq > 20) printf(" ... (+%d)", f->freq - 20);
                        printf("\n");
                    } else {
                        printf("  NOT_FOUND\n");
                    }
                } else {
                    while (getchar() != '\n') {}
                    printf("Entrada invalida.\n");
                }
                freeBST(root);
                printf("\nMemoria del BST liberada.\n");
                break;
            }
            case 10: {
                printf("\n-- Comparacion de alturas --\n");
                if (count == 0 || count > 10000) {
                    printf("Usa un archivo pequeno/mediano (1..10000).\n"); break; }
                    BSTNode *t1 = NULL, *t2 = NULL;
                    int ok = 1;
                    for (int i = 0; i < count && ok; i++) t1 = insertNodeBST(t1, master_array[i], &ok);
                    SortDecision dec = decide_sort_policy(master_array, count, 0, 0);
                    Record *tmp = (Record*)malloc((size_t)count * sizeof(Record));
                    double ms = 0.0;
                    if (!tmp || !ok) { printf("Error de memoria.\n"); freeBST(t1); free(tmp); break; }
                    if (dec.ran_sorting) run_sort_algorithm(master_array, tmp, count, dec.algorithm, &ms);
                    else memcpy(tmp, master_array, (size_t)count * sizeof(Record));
                    for (int i = 0; i < count && ok; i++) t2 = insertNodeBST(t2, tmp[i], &ok);
                    printf("Altura (orden de archivo):  %d\n", heightBST(t1));
                    printf("Altura (orden creciente):   %d  <- degenerado, parece lista\n", heightBST(t2));
                    printf("Costo de busqueda en el peor caso = altura + 1 visitas.\n");
                    BSTNode *t3 = buildBalancedBST(tmp, count);
                    printf("Altura (balanceado desde el centro): %d\n", heightBST(t3));
                    freeBST(t3);
                    freeBST(t1); freeBST(t2); free(tmp);
                    break;
            }
            case 11:
            graphMenuOption(master_array, count);
            break;
            case 12:
            graphBenchmarkReport(master_array, count);
            break;
            case 0:
                printf("Saliendo...\n");
                break;
            default:
                printf("Opcion invalida\n");
        }
    }

    free(ranked_view);
    free(master_array);
    return 0;
}