#include "estructuras.h"
#include <string.h>
#include <time.h>

#define MAX_COUNTING_RANGE 2000000LL
#define SMALL_MAX 100
#define MEDIUM_MAX 10000
#define LARGE_MAX 100000
#define LOW_DISORDER_MAX 0.08

Record* load_and_validate(const char* filename, int* out_count) {
    *out_count = 0;
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "Error: No se pudo abrir '%s'.\n", filename);
        return NULL;
    }

    int count;
    if (fscanf(file, "%d", &count) != 1 || count < 0 || count > 1000000) {
        fprintf(stderr, "Error: Conteo inicial invalido.\n");
        fclose(file);
        return NULL;
    }
    *out_count = count;
    if (count == 0) {
        fclose(file);
        return NULL;
    }

    Record* array = (Record*)malloc((size_t)count * sizeof(Record));
    if (array == NULL) {
        fclose(file);
        return NULL;
    }
    long data_pos = ftell(file);
    int probe = 0;
    int total_ints = 0;
    while (total_ints < count * 2 && fscanf(file, "%d", &probe) == 1) {
        total_ints++;
    }
    fseek(file, data_pos, SEEK_SET);

    int two_cols = (count >= 2 && total_ints == count * 2);

    for (int i = 0; i < count; i++) {
        if (two_cols) {
            int id_val = 0, val = 0;
            if (fscanf(file, "%d %d", &id_val, &val) != 2) {
                free(array);
                fclose(file);
                *out_count = 0;
                return NULL;
            }
            array[i].original_id = id_val;
            array[i].value = val;
        } else {
            int val = 0;
            if (fscanf(file, "%d", &val) != 1) {
                free(array);
                fclose(file);
                *out_count = 0;
                return NULL;
            }
            array[i].original_id = i;
            array[i].value = val;
        }
    }

    fclose(file);
    return array;
}

int is_nondecreasing(const Record* arr, int n) {
    if (arr == NULL || n <= 1) return 1;
    for (int i = 0; i + 1 < n; i++) {
        if (arr[i].value > arr[i + 1].value) {
            return 0;
        }
    }
    return 1;
}

double out_of_order_ratio(const Record* arr, int n) {
    if (arr == NULL || n <= 1) return 0.0;
    int bad_pairs = 0;
    for (int i = 0; i + 1 < n; i++) {
        if (arr[i].value > arr[i + 1].value) {
            bad_pairs++;
        }
    }
    return (double)bad_pairs / (double)(n - 1);
}

static int cmp_record_exact(const void* a, const void* b) {
    const Record* ra = (const Record*)a;
    const Record* rb = (const Record*)b;
    if (ra->value != rb->value) {
        return (ra->value > rb->value) - (ra->value < rb->value);
    }
    return (ra->original_id > rb->original_id) - (ra->original_id < rb->original_id);
}

int verify_sorted_view(const Record* original, const Record* sorted, int n) {
    if (!is_nondecreasing(sorted, n)) {
        return 0;
    }
    if (n == 0) {
        return 1;
    }
    if (original == NULL || sorted == NULL) {
        return 0;
    }

    Record* copy_orig = (Record*)malloc((size_t)n * sizeof(Record));
    Record* copy_sort = (Record*)malloc((size_t)n * sizeof(Record));
    if (!copy_orig || !copy_sort) {
        free(copy_orig);
        free(copy_sort);
        return 0;
    }

    memcpy(copy_orig, original, (size_t)n * sizeof(Record));
    memcpy(copy_sort, sorted, (size_t)n * sizeof(Record));

    qsort(copy_orig, (size_t)n, sizeof(Record), cmp_record_exact);
    qsort(copy_sort, (size_t)n, sizeof(Record), cmp_record_exact);

    int valid = 1;
    for (int i = 0; i < n; i++) {
        if (copy_orig[i].original_id != copy_sort[i].original_id ||
            copy_orig[i].value != copy_sort[i].value) {
            valid = 0;
            break;
        }
    }

    free(copy_orig);
    free(copy_sort);
    return valid;
}

SizeClass classify_size(int n) {
    if (n <= 0) return SIZE_EMPTY;
    if (n <= SMALL_MAX) return SIZE_SMALL;
    if (n <= MEDIUM_MAX) return SIZE_MEDIUM;
    if (n <= LARGE_MAX) return SIZE_LARGE;
    return SIZE_VERY_LARGE;
}

const char* size_class_label(SizeClass sc) {
    switch (sc) {
        case SIZE_EMPTY: return "Vacia (N = 0)";
        case SIZE_SMALL: return "Pequena (N <= 100)";
        case SIZE_MEDIUM: return "Mediana (101 <= N <= 10,000)";
        case SIZE_LARGE: return "Grande (10,001 <= N <= 100,000)";
        case SIZE_VERY_LARGE: return "Muy grande (N > 100,000)";
        default: return "Desconocida";
    }
}

const char* sort_algorithm_label(SortAlgorithm alg) {
    switch (alg) {
        case SORT_NONE: return "Ninguno (Omitido)";
        case SORT_INSERTION: return "Insertion Sort O(n^2) / O(n)";
        case SORT_MERGE: return "Merge Sort O(n log n)";
        case SORT_COUNTING: return "Counting Sort O(n + k)";
        default: return "Desconocido";
    }
}

SortDecision decide_sort_policy(const Record* arr, int n, int is_search_batch, int batch_size) {
    SortDecision dec = {0};
    dec.algorithm = SORT_NONE;
    dec.size_class = classify_size(n);
    dec.n = n;
    dec.out_of_order_ratio = out_of_order_ratio(arr, n);
    dec.ran_sorting = 0;
    dec.reason = "";

    if (n <= 0 || arr == NULL) {
        dec.reason = "No hay elementos (N = 0); se omite ordenamiento.";
        return dec;
    }

    int min_value = arr[0].value;
    int max_value = arr[0].value;

    for (int i = 1; i < n; i++) {
        if (arr[i].value < min_value) {
            min_value = arr[i].value;}
        if (arr[i].value > max_value) {
            max_value = arr[i].value;
        }
    }

    dec.min_value = min_value;
    dec.max_value = max_value;

    dec.value_range = (long long)dec.max_value - (long long)dec.min_value + 1LL;

    if (is_nondecreasing(arr, n)) {
        dec.ran_sorting = 0;
        dec.algorithm = SORT_NONE;
        dec.reason = "Los datos originales ya estan en orden no decreciente; se omite ordenar.";
        return dec;
    }

    if (is_search_batch && batch_size <= 2 && n > SMALL_MAX) {
        dec.ran_sorting = 0;
        dec.algorithm = SORT_NONE;
        dec.reason = "Lote de busquedas pequeno (<= 2) en entrada grande; buscar linealmente cuesta menos que ordenar.";
        return dec;
    }

    if (dec.size_class == SIZE_SMALL) {
        dec.ran_sorting = 1;
        dec.algorithm = SORT_INSERTION;
        dec.reason = "Tamano pequeno (N <= 100) con bajo costo de llamadas y memoria extra O(1).";
        return dec;
    }

    if (dec.size_class == SIZE_MEDIUM) {
        if (dec.value_range > 0 && dec.value_range <= MAX_COUNTING_RANGE && dec.out_of_order_ratio > 0.25) {
            dec.ran_sorting = 1;
            dec.algorithm = SORT_COUNTING;
            dec.reason = "Tamano mediano, rango acotado dentro del limite de memoria y desorden alto.";
        } else if (dec.out_of_order_ratio <= LOW_DISORDER_MAX) {
            dec.ran_sorting = 1;
            dec.algorithm = SORT_INSERTION;
            dec.reason = "Tamano mediano casi ordenado (baja fraccion de pares fuera de orden); Insertion Sort es eficiente.";
        } else {
            dec.ran_sorting = 1;
            dec.algorithm = SORT_MERGE;
            dec.reason = "Tamano mediano con rango amplio o desorden moderado; Merge Sort garantiza O(n log n).";
        }
        return dec;
    }

    if (dec.size_class == SIZE_LARGE) {
        if (dec.value_range > 0 && dec.value_range <= MAX_COUNTING_RANGE && dec.out_of_order_ratio > 0.25) {
            dec.ran_sorting = 1;
            dec.algorithm = SORT_COUNTING;
            dec.reason = "Tamano grande, rango estrecho dentro del limite de memoria y alto desorden.";
        } else {
            dec.ran_sorting = 1;
            dec.algorithm = SORT_MERGE;
            dec.reason = "Tamano grande: Merge Sort evita peor caso O(n^2) y no depende del rango de valores.";
        }
        return dec;
    }

    // SIZE_VERY_LARGE
    dec.ran_sorting = 1;
    dec.algorithm = SORT_MERGE;
    dec.reason = "Tamano muy grande (N > 100,000): Merge Sort garantiza O(n log n) predecible y evita exceso de memoria por rango.";
    return dec;
}

void insertion_sort_records(Record* arr, int n) {
    if (!arr || n <= 1) return;
    for (int i = 1; i < n; i++) {
        Record key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].value > key.value) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

static void merge_halves(Record* arr, Record* tmp, int left, int mid, int right) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (arr[i].value <= arr[j].value) {
            tmp[k++] = arr[i++];
        } else {
            tmp[k++] = arr[j++];
        }
    }
    while (i <= mid) {
        tmp[k++] = arr[i++];
    }
    while (j <= right) {
        tmp[k++] = arr[j++];
    }
    for (int idx = left; idx <= right; idx++) {
        arr[idx] = tmp[idx];
    }
}

static void merge_sort_rec(Record* arr, Record* tmp, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    merge_sort_rec(arr, tmp, left, mid);
    merge_sort_rec(arr, tmp, mid + 1, right);
    merge_halves(arr, tmp, left, mid, right);
}

void merge_sort_records(Record* arr, int n) {
    if (!arr || n <= 1) return;
    Record* tmp = (Record*)malloc((size_t)n * sizeof(Record));
    if (!tmp) {
        insertion_sort_records(arr, n);
        return;
    }
    merge_sort_rec(arr, tmp, 0, n - 1);
    free(tmp);
}

int counting_sort_records(Record* arr, int n, long long max_range) {
    if (!arr || n <= 0) return 1;
    if (n == 1) return 1;

    int min_v = arr[0].value;
    int max_v = arr[0].value;
    for (int i = 1; i < n; i++) {
        if (arr[i].value < min_v) min_v = arr[i].value;
        if (arr[i].value > max_v) max_v = arr[i].value;
    }

    long long range = (long long)max_v - (long long)min_v + 1LL;
    if (range <= 0 || range > max_range) {
        return 0;
    }

    size_t k = (size_t)range;
    size_t* counts = (size_t*)calloc(k, sizeof(size_t));
    Record* output = (Record*)malloc((size_t)n * sizeof(Record));
    if (!counts || !output) {
        free(counts);
        free(output);
        return 0;
    }

    for (int i = 0; i < n; i++) {
        size_t idx = (size_t)((long long)arr[i].value - (long long)min_v);
        counts[idx]++;
    }

    for (size_t i = 1; i < k; i++) {
        counts[i] += counts[i - 1];
    }

    for (int i = n - 1; i >= 0; i--) {
        size_t idx = (size_t)((long long)arr[i].value - (long long)min_v);
        size_t pos = counts[idx] - 1;
        output[pos] = arr[i];
        counts[idx]--;
    }

    memcpy(arr, output, (size_t)n * sizeof(Record));
    free(counts);
    free(output);
    return 1;
}

int run_sort_algorithm(const Record* src, Record* dst, int n, SortAlgorithm alg, double* elapsed_ms) {
    if (elapsed_ms) *elapsed_ms = 0.0;
    if (n <= 0) return 1;
    if (!src || !dst) return 0;

    memcpy(dst, src, (size_t)n * sizeof(Record));

    clock_t t0 = clock();
    int ok = 1;

    if (alg == SORT_INSERTION) {
        insertion_sort_records(dst, n);
    } else if (alg == SORT_MERGE) {
        merge_sort_records(dst, n);
    } else if (alg == SORT_COUNTING) {
        ok = counting_sort_records(dst, n, MAX_COUNTING_RANGE);
        if (!ok) {
            memcpy(dst, src, (size_t)n * sizeof(Record));
            merge_sort_records(dst, n);
            ok = 1;
        }
    }

    clock_t t1 = clock();
    if (elapsed_ms) {
        *elapsed_ms = ((double)(t1 - t0) * 1000.0) / (double)CLOCKS_PER_SEC;
    }
    return ok;
}

Node* append_to_list(Node* head, Record record) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    if (!new_node) return head;
    new_node->data = record;
    new_node->next = NULL;

    if (head == NULL) return new_node;

    Node* current = head;
    while (current->next != NULL) {
        current = current->next;
    }
    current->next = new_node;
    return head;
}

void traverse_list(Node* head, int limit) {
    Node* current = head;
    int count = 0;
    while (current != NULL && count < limit) {
        printf("ID: %d | Valor: %d\n", current->data.original_id, current->data.value);
        current = current->next;
        count++;
    }
}

Node* remove_from_list(Node* head, int target_id) {
    if (head == NULL) return NULL;

    if (head->data.original_id == target_id) {
        Node* temp = head;
        head = head->next;
        free(temp);
        printf("Registro con ID %d eliminado.\n", target_id);
        return head;
    }

    Node* current = head;
    while (current->next != NULL && current->next->data.original_id != target_id) {
        current = current->next;
    }

    if (current->next != NULL) {
        Node* temp = current->next;
        current->next = current->next->next;
        free(temp);
        printf("Registro con ID %d eliminado.\n", target_id);
    } else {
        printf("ID %d no encontrado en la lista.\n", target_id);
    }
    return head;
}

void free_list(Node* head) {
    Node* current = head;
    while (current != NULL) {
        Node* temp = current;
        current = current->next;
        free(temp);
    }
}

Node* push_stack(Node* top, Record record) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    if (!new_node) return top;
    new_node->data = record;
    new_node->next = top;
    return new_node;
}

void peek_stack(Node* top) {
    if (top != NULL) {
        printf("Top de la pila -> ID: %d | Valor: %d\n", top->data.original_id, top->data.value);
    } else {
        printf("La pila esta vacia.\n");
    }
}

Node* pop_stack(Node* top) {
    if (top == NULL) {
        printf("Error: Pila vacia, no se puede hacer pop.\n");
        return NULL;
    }
    Node* temp = top;
    top = top->next;
    printf("Pop ejecutado -> ID sacado: %d\n", temp->data.original_id);
    free(temp);
    return top;
}

Node* enqueue(Node* rear, Node** front, Record record) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    if (!new_node) return rear;
    new_node->data = record;
    new_node->next = NULL;

    if (rear != NULL) {
        rear->next = new_node;
    }
    if (*front == NULL) {
        *front = new_node;
    }
    return new_node;
}

Node* dequeue(Node** front) {
    if (*front == NULL) return NULL;

    Node* temp = *front;
    *front = (*front)->next;

    printf("Dequeue ejecutado -> ID sacado: %d\n", temp->data.original_id);
    free(temp);
    return *front;
}

Node* append_to_circular(Node* head, Record record) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    if (!new_node) return head;
    new_node->data = record;

    if (head == NULL) {
        new_node->next = new_node;
        return new_node;
    }

    Node* current = head;
    while (current->next != head) {
        current = current->next;
    }
    current->next = new_node;
    new_node->next = head;
    return head;
}

void traverse_circular_special(Node* head) {
    if (head == NULL) {
        printf("Lista circular vacia.\n");
        return;
    }

    Node* current = head;
    printf("Dando una vuelta completa:\n");
    do {
        printf("ID: %d | Valor: %d\n", current->data.original_id, current->data.value);
        current = current->next;
    } while (current != head);

    printf("\nY un paso mas:\n");
    printf("ID: %d | Valor: %d\n", current->data.original_id, current->data.value);
}

void free_circular(Node* head) {
    if (head == NULL) return;
    Node* current = head->next;
    while (current != head) {
        Node* temp = current;
        current = current->next;
        free(temp);
    }
    free(head);
}

DoubleNode* append_to_double(DoubleNode* head, Record record) {
    DoubleNode* new_node = (DoubleNode*)malloc(sizeof(DoubleNode));
    if (!new_node) return head;
    new_node->data = record;
    new_node->next = NULL;
    new_node->prev = NULL;

    if (head == NULL) return new_node;

    DoubleNode* current = head;
    while (current->next != NULL) {
        current = current->next;
    }
    current->next = new_node;
    new_node->prev = current;
    return head;
}

void traverse_double_forward(DoubleNode* head, int limit) {
    DoubleNode* current = head;
    int count = 0;
    while (current != NULL && count < limit) {
        printf("ID: %d | Valor: %d\n", current->data.original_id, current->data.value);
        current = current->next;
        count++;
    }
}

void traverse_double_backward(DoubleNode* head, int limit) {
    if (head == NULL) return;
    DoubleNode* current = head;
    while (current->next != NULL) {
        current = current->next;
    }
    int count = 0;
    while (current != NULL && count < limit) {
        printf("ID: %d | Valor: %d\n", current->data.original_id, current->data.value);
        current = current->prev;
        count++;
    }
}

DoubleNode* remove_interior_double(DoubleNode* head, int target_id) {
    if (head == NULL) return NULL;

    DoubleNode* current = head;
    while (current != NULL) {
        if (current->data.original_id == target_id) {
            if (current->prev != NULL && current->next != NULL) {
                current->prev->next = current->next;
                current->next->prev = current->prev;
                free(current);
                printf("Nodo INTERIOR con ID %d eliminado correctamente.\n", target_id);
                return head;
            } else {
                printf("El ID %d existe, pero NO es un nodo interior (es el head o el tail).\n", target_id);
                return head;
            }
        }
        current = current->next;
    }
    printf("ID %d no encontrado en la lista doble.\n", target_id);
    return head;
}

void free_double_list(DoubleNode* head) {
    DoubleNode* current = head;
    while (current != NULL) {
        DoubleNode* temp = current;
        current = current->next;
        free(temp);
    }
}

// Binary search tree

BSTNode* CreateNodeBST(int data){
    BSTNode *temp = (BSTNode *)calloc(1, sizeof(BSTNode));
    if (temp == NULL) return NULL;
    temp->data = data;
    return temp;
}

// Aumentar frecuencia 
int addIDBST(BSTNode *node, int id){
    IDNode *x = (IDNode *)malloc(sizeof(IDNode));
    if (x == NULL) return 0;
    x->id = id;
    x->next = NULL;
    if (node->ids_tail) node->ids_tail->next = x;
    else node->ids_head = x;
    node->ids_tail = x;
    node->freq++;
    return 1;
}

// Insertar 
BSTNode *insertNodeBST(BSTNode *node, Record r, int *ok)
{
    *ok = 1;
    BSTNode *root = node;
    BSTNode **link = &root;

    while (*link != NULL) {
        if (r.value == (*link)->data) {
            *ok = addIDBST(*link, r.original_id);
            return root;
        }
        link = (r.value < (*link)->data) ? &(*link)->left : &(*link)->right;
    }

    BSTNode *n = CreateNodeBST(r.value);
    if (n == NULL || !addIDBST(n, r.original_id)) {
        freeBST(n);               /* safe on NULL, frees partial node */
        *ok = 0;
        return root;
    }
    *link = n;
    return root;
}

BSTNode* LookUpBST(BSTNode* root, int target){
    if (root == NULL || root->data == target){
        return root;
    }
    if (root->data < target)
        return LookUpBST(root->right, target);
    return LookUpBST(root->left, target);
}

// Para los trazados 
BSTNode* LookUpBSTTrace(BSTNode *root, int target){
    BSTNode *cur = root;
    printf("  Claves visitadas:");
    while (cur != NULL) {
        printf(" %d", cur->data);
        if (cur->data == target) break;
        cur = (target < cur->data) ? cur->left : cur->right;
    }
    printf("%s\n", cur ? "  -> ENCONTRADO" : "  -> NOT_FOUND");
    return cur;
}

// Funcion post-order
void postOrder(const BSTNode *root)
{
    if (root != NULL)
    {
        postOrder(root->left);
        postOrder(root->right);
        printf(" %d ", root->data);
    }
}

// Funcion in-order: value and frequency, increasing order
void inOrder(const BSTNode *root)
{
    if (root != NULL)
    {
        inOrder(root->left);
        printf("  valor=%d  frecuencia=%d\n", root->data, root->freq);
        inOrder(root->right);
    }
}

// In-order con limite: imprime a lo mas *left claves para los archivos mas largos
void inOrderLimited(const BSTNode *root, int *left) {
    if (root == NULL || *left <= 0) return;
    inOrderLimited(root->left, left);
    if (*left > 0) {
        printf("  valor=%d  frecuencia=%d\n", root->data, root->freq);
        (*left)--;
    }
    inOrderLimited(root->right, left);
}

// preorder
void preOrder(const BSTNode *root)
{
    if (root != NULL)
    {
        printf(" %d ", root->data);
        preOrder(root->left);
        preOrder(root->right);
    }
}

// Altura
int heightBST(const BSTNode *root){
    if (root == NULL) return -1;
    // BFS como queue 
    size_t cap = 1024, head = 0, tail = 0;
    const BSTNode **q = (const BSTNode **)malloc(cap * sizeof(*q));
    if (!q) return -1;
    q[tail++] = root;
    int h = -1;
    while (head < tail) {
        size_t level = tail - head;
        h++;
        for (size_t i = 0; i < level; i++) {
            const BSTNode *n = q[head++];
            if (tail + 2 > cap) {
                if (head > 0) {                       /* compactar */
                    memmove(q, q + head, (tail - head) * sizeof(*q));
                    tail -= head; head = 0;
                }
                if (tail + 2 > cap) {
                    cap *= 2;
                    const BSTNode **tmp = (const BSTNode **)realloc(q, cap * sizeof(*q));
                    if (!tmp) { free(q); return -1; }
                    q = tmp;
                }
            }
            if (n->left)  q[tail++] = n->left;
            if (n->right) q[tail++] = n->right;
        }
    }
    free(q);
    return h;
}

static BSTNode* buildRecBST(const Record *s, const int *gs, const int *gl,
                            int lo, int hi, int *fail){
    if (lo > hi || *fail) return NULL;
    int mid = lo + (hi - lo) / 2;
    BSTNode *n = CreateNodeBST(s[gs[mid]].value);
    if (n == NULL) { *fail = 1; return NULL; }
    for (int k = 0; k < gl[mid]; k++) {
        if (!addIDBST(n, s[gs[mid] + k].original_id)) { *fail = 1; break; }
    }
    n->left  = buildRecBST(s, gs, gl, lo, mid - 1, fail);
    n->right = buildRecBST(s, gs, gl, mid + 1, hi, fail);
    return n;
}

BSTNode* buildBalancedBST(const Record *sorted, int n){
    if (sorted == NULL || n <= 0) return NULL;
    int *gs = (int *)malloc((size_t)n * sizeof(int));
    int *gl = (int *)malloc((size_t)n * sizeof(int));
    if (!gs || !gl) { free(gs); free(gl); return NULL; }

    int g = 0;
    for (int i = 0; i < n; i++) {
        if (i == 0 || sorted[i].value != sorted[i-1].value) { gs[g] = i; gl[g] = 1; g++; }
        else gl[g-1]++;
    }

    int fail = 0;
    BSTNode *root = buildRecBST(sorted, gs, gl, 0, g - 1, &fail);
    free(gs); free(gl);
    if (fail) { freeBST(root); return NULL; }
    return root;
}

void freeBST(BSTNode *root){
    /* Liberacion iterativa sin memoria extra: rota el hijo izquierdo hacia arriba */
    while (root != NULL) {
        if (root->left != NULL) {
            BSTNode *l = root->left;
            root->left = l->right;
            l->right = root;
            root = l;
        } else {
            BSTNode *r = root->right;
            IDNode *p = root->ids_head;
            while (p != NULL) { IDNode *nx = p->next; free(p); p = nx; }
            free(root);
            root = r;
        }
    }
}

// Dibuja el arbol de lado: raiz a la izquierda, hijo derecho arriba, izquierdo abajo
void printTreeBST(const BSTNode *root, int depth) {
    if (root == NULL) return;
    printTreeBST(root->right, depth + 1);
    printf("%*s%d (x%d)\n", depth * 6, "", root->data, root->freq);
    printTreeBST(root->left, depth + 1);
}


//graph

Graph* createGraph(const Record *records, int n) {
    if (n < 0) return NULL;
    Graph *g = (Graph*)malloc(sizeof(Graph));
    if (!g) return NULL;
    size_t sz = (n > 0) ? (size_t)n : 1;
    g->head = (AdjNode**)calloc(sz, sizeof(AdjNode*));
    g->tail = (AdjNode**)calloc(sz, sizeof(AdjNode*));
    if (!g->head || !g->tail) { free(g->head); free(g->tail); free(g); return NULL; }
    g->V = n;
    g->rec = records;
    g->edges = 0;
    return g;
}

static int appendAdj(Graph *g, int u, int v) {
    AdjNode *x = (AdjNode*)malloc(sizeof(AdjNode));
    if (!x) return 0;
    x->vertex = v;
    x->next = NULL;
    if (g->tail[u]) g->tail[u]->next = x;
    else g->head[u] = x;
    g->tail[u] = x;
    return 1;
}

int addEdgeGraph(Graph *g, int u, int v) {
    if (!g || u < 0 || v < 0 || u >= g->V || v >= g->V) return 0;
    if (!appendAdj(g, u, v)) return 0;
    if (!appendAdj(g, v, u)) return 0;
    g->edges++;
    return 1;
}

Graph* buildGraphFromRecords(const Record *records, int n) {
    Graph *g = createGraph(records, n);
    if (!g) return NULL;
    for (int i = 0; i < n; i++) {
        for (int d = 1; d <= 2; d++) {
            int j = i + d;
            if (j >= n) break;
            long long diff = (long long)records[i].value - (long long)records[j].value;
            if (diff < 0) diff = -diff;
            if (diff <= 10) {
                if (!addEdgeGraph(g, i, j)) { freeGraph(g); return NULL; }
            }
        }
    }
    return g;
}

void freeGraph(Graph *g) {
    if (!g) return;
    for (int i = 0; i < g->V; i++) {
        AdjNode *p = g->head[i];
        while (p) { AdjNode *nx = p->next; free(p); p = nx; }
    }
    free(g->head);
    free(g->tail);
    free(g);
}

void printAdjacencyLists(const Graph *g, int max_show) {
    if (!g || g->V == 0) { printf("[Grafo vacio]\n"); return; }
    int limit = g->V < max_show ? g->V : max_show;
    for (int i = 0; i < limit; i++) {
        printf("  %d (%d):", i, g->rec[i].value);
        if (!g->head[i]) printf(" (sin vecinos)");
        for (AdjNode *p = g->head[i]; p; p = p->next) printf(" %d", p->vertex);
        printf("\n");
    }
    if (g->V > limit) printf("  ... (%d vertices mas; total=%d)\n", g->V - limit, g->V);
}

void printGraphSummary(const Graph *g) {
    if (!g) return;
    printf("  Vertices: %d | Aristas: %ld\n", g->V, g->edges);
}

/* ---------- int queue ---------- */

int enqueueInt(IntNode **front, IntNode **rear, int v) {
    IntNode *x = (IntNode*)malloc(sizeof(IntNode));
    if (!x) return 0;
    x->v = v;
    x->next = NULL;
    if (*rear) (*rear)->next = x;
    else *front = x;
    *rear = x;
    return 1;
}

int dequeueInt(IntNode **front, IntNode **rear, int *v) {
    if (!*front) return 0;
    IntNode *x = *front;
    *v = x->v;
    *front = x->next;
    if (!*front) *rear = NULL;
    free(x);
    return 1;
}

void freeIntQueue(IntNode *front) {
    while (front) { IntNode *nx = front->next; free(front); front = nx; }
}

//breadth first

int bfsGraph(const Graph *g, int source, int *pred, int *dist, int verbose) {
    if (!g || source < 0 || source >= g->V) return -1;
    for (int i = 0; i < g->V; i++) { pred[i] = -1; dist[i] = -1; }

    IntNode *front = NULL, *rear = NULL;
    int reached = 0, u;

    dist[source] = 0;
    if (!enqueueInt(&front, &rear, source)) return -1;
    reached = 1;
    if (verbose) printf("  Fuente %d descubierta (dist=0)\n", source);

    while (dequeueInt(&front, &rear, &u)) {
        if (verbose) printf("  Dequeue: %d\n", u);
        for (AdjNode *p = g->head[u]; p; p = p->next) {
            int v = p->vertex;
            if (dist[v] == -1) {
                dist[v] = dist[u] + 1;
                pred[v] = u;
                reached++;
                if (verbose) printf("    Nuevo: %d (pred=%d, dist=%d)\n", v, u, dist[v]);
                if (!enqueueInt(&front, &rear, v)) { freeIntQueue(front); return -1; }
            }
        }
    }
    return reached;
}

int reconstructPath(const int *pred, int source, int target, int *path_out) {
    if (!pred || !path_out || source < 0 || target < 0) return 0;
    if (target == source) { path_out[0] = source; return 1; }
    if (pred[target] == -1) return 0;
    int len = 0;
    for (int v = target; v != -1; v = pred[v]) path_out[len++] = v;
    for (int i = 0, j = len - 1; i < j; i++, j--) {
        int t = path_out[i]; path_out[i] = path_out[j]; path_out[j] = t;
    }
    return len;
}

void printPath(const Graph *g, const int *path, int len) {
    (void)g;
    if (len == 0) { printf("  Ruta: INALCANZABLE\n"); return; }
    printf("  Ruta:");
    int limit = len < 20 ? len : 20;
    for (int i = 0; i < limit; i++) printf("%s%d", i ? " -> " : " ", path[i]);
    if (len > limit) printf(" -> ... -> %d", path[len - 1]);
    printf("\n  Aristas: %d\n", len - 1);
}

void traceBFS(const Graph *g, int source, int target) {
    if (!g || source < 0 || target < 0 || source >= g->V || target >= g->V) {
        printf("  IDs invalidos.\n");
        return;
    }
    int *pred = (int*)malloc((size_t)g->V * sizeof(int));
    int *dist = (int*)malloc((size_t)g->V * sizeof(int));
    int *path = (int*)malloc((size_t)g->V * sizeof(int));
    if (!pred || !dist || !path) { printf("  Sin memoria.\n"); free(pred); free(dist); free(path); return; }

    printf("\n  BFS de %d a %d:\n", source, target);
    int reached = bfsGraph(g, source, pred, dist, 1);
    if (reached < 0) printf("  Error en BFS.\n");
    else {
        printf("  Alcanzables desde %d: %d\n", source, reached);
        int len = reconstructPath(pred, source, target, path);
        printPath(g, path, len);
    }
    free(pred); free(dist); free(path);
}

//dfs 
int dfsGraph(const Graph *g, int source, int *order, int *visited) {
    if (!g || source < 0 || source >= g->V) return -1;
    int *stack = (int*)malloc((size_t)g->V * sizeof(int));
    AdjNode **cur = (AdjNode**)malloc((size_t)g->V * sizeof(AdjNode*));
    if (!stack || !cur) { free(stack); free(cur); return -1; }

    for (int i = 0; i < g->V; i++) { visited[i] = 0; cur[i] = g->head[i]; }

    int sp = 0, count = 0;
    visited[source] = 1;
    order[count++] = source;
    stack[sp++] = source;

    while (sp > 0) {
        int u = stack[sp - 1];
        AdjNode *e = cur[u];
        if (!e) { sp--; continue; }
        cur[u] = e->next;
        int v = e->vertex;
        if (!visited[v]) {
            visited[v] = 1;
            order[count++] = v;
            stack[sp++] = v;
        }
    }
    free(stack);
    free(cur);
    return count;
}


void dfsRecursive(const Graph *g, int u, int *visited, int *order, int *count) {
    visited[u] = 1;
    order[(*count)++] = u;
    for (AdjNode *p = g->head[u]; p; p = p->next)
        if (!visited[p->vertex]) dfsRecursive(g, p->vertex, visited, order, count);
}

void printDFSOrder(const int *order, int count, int max_show) {
    int limit = count < max_show ? count : max_show;
    printf("  Orden DFS:");
    for (int i = 0; i < limit; i++) printf(" %d", order[i]);
    if (count > limit) printf(" ... (+%d)", count - limit);
    printf("\n");
}

int readSourceTarget(int V, int *src, int *dst) {
    printf("ID origen (0..%d): ", V - 1);
    if (scanf("%d", src) != 1) { while (getchar() != '\n') {} return 0; }
    printf("ID destino (0..%d): ", V - 1);
    if (scanf("%d", dst) != 1) { while (getchar() != '\n') {} return 0; }
    if (*src < 0 || *src >= V || *dst < 0 || *dst >= V) {
        printf("ID fuera de rango.\n");
        return 0;
    }
    return 1;
}

void graphMenuOption(const Record *master, int count) {
    if (count <= 0) { printf("Arreglo vacio: no hay grafo.\n"); return; }

    Graph *g = buildGraphFromRecords(master, count);
    if (!g) { printf("Sin memoria para el grafo.\n"); return; }

    printGraphSummary(g);
    printf("Listas de adyacencia (ID (lectura): vecinos):\n");
    printAdjacencyLists(g, 20);

    int src, dst;
    if (readSourceTarget(count, &src, &dst)) {
        int *pred  = (int*)malloc((size_t)count * sizeof(int));
        int *dist  = (int*)malloc((size_t)count * sizeof(int));
        int *path  = (int*)malloc((size_t)count * sizeof(int));
        int *order = (int*)malloc((size_t)count * sizeof(int));
        int *vis   = (int*)malloc((size_t)count * sizeof(int));

        if (pred && dist && path && order && vis) {
            int verbose = (count <= 20);
            printf("\n--- BFS desde %d ---\n", src);
            int reached = bfsGraph(g, src, pred, dist, verbose);
            if (reached >= 0) {
                printf("  Alcanzables: %d de %d\n", reached, count);
                int len = reconstructPath(pred, src, dst, path);
                printPath(g, path, len);
            } else printf("  Error en BFS.\n");

            printf("\n--- DFS desde %d ---\n", src);
            int vc = dfsGraph(g, src, order, vis);
            if (vc >= 0) {
                printf("  Alcanzables: %d de %d\n", vc, count);
                printDFSOrder(order, vc, 20);

                if (count <= 5000) {          /* check iterative == recursive */
                    int *order2 = (int*)malloc((size_t)count * sizeof(int));
                    if (order2) {
                        for (int i = 0; i < count; i++) vis[i] = 0;
                        int c2 = 0;
                        dfsRecursive(g, src, vis, order2, &c2);
                        int same = (c2 == vc);
                        for (int i = 0; same && i < vc; i++) if (order[i] != order2[i]) same = 0;
                        printf("  Orden iterativo == recursivo?: %s\n", same ? "SI" : "NO");
                        free(order2);
                    }
                }
            } else printf("  Error en DFS.\n");
        } else printf("Sin memoria.\n");

        free(pred); free(dist); free(path); free(order); free(vis);
    }
    freeGraph(g);
    printf("\nMemoria del grafo liberada.\n");
}

void graphBenchmarkReport(const Record *master, int count) {
    if (count <= 0) { printf("Arreglo vacio.\n"); return; }
    Graph *g = buildGraphFromRecords(master, count);
    if (!g) { printf("Sin memoria.\n"); return; }

    int *pred  = (int*)malloc((size_t)count * sizeof(int));
    int *dist  = (int*)malloc((size_t)count * sizeof(int));
    int *order = (int*)malloc((size_t)count * sizeof(int));
    int *vis   = (int*)malloc((size_t)count * sizeof(int));

    if (pred && dist && order && vis) {
        int bfs_reach = bfsGraph(g, 0, pred, dist, 0);
        int dfs_reach = dfsGraph(g, 0, order, vis);
        printf("\n--- Reporte de grafo (fuente 0) ---\n");
        printf("  Vertices: %d | Aristas: %ld\n", g->V, g->edges);
        printf("  Alcanzables BFS: %d | Alcanzables DFS: %d\n", bfs_reach, dfs_reach);
        printDFSOrder(order, dfs_reach, 15);
        printf("  Vista previa de adyacencia:\n");
        printAdjacencyLists(g, 5);
    } else printf("Sin memoria.\n");

    free(pred); free(dist); free(order); free(vis);
    freeGraph(g);
}