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

// Function to perform pre-order traversal
void preOrder(const BSTNode *root)
{
    if (root != NULL)
    {
        printf(" %d ", root->data);
        preOrder(root->left);
        preOrder(root->right);
    }
}

// Height: empty tree = -1, single node = 0
int heightBST(const BSTNode *root){
    if (root == NULL) return -1;
    int l = heightBST(root->left), r = heightBST(root->right);
    return 1 + (l > r ? l : r);
}

// Balanced build from a sorted view: group equal values, middle group is the root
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
    if (root == NULL) return;
    freeBST(root->left);
    freeBST(root->right);
    IDNode *p = root->ids_head;
    while (p != NULL) { IDNode *nx = p->next; free(p); p = nx; }
    free(root);
}