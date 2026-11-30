#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Definición del registro principal
typedef struct {
    int original_id;
    int value;
} Record;

// Nodo para listas simples, pilas y colas
typedef struct Node {
    Record data;
    struct Node* next;
} Node;

// Nodo para listas doblemente ligadas
typedef struct DoubleNode {
    Record data;
    struct DoubleNode* next;
    struct DoubleNode* prev;
} DoubleNode;

// Nodos para arbol binario

typedef struct IDNode {
    int id;
    struct IDNode *next;
} IDNode;

typedef struct BSTNode {
    int data;
    int freq;
    IDNode *ids_head, *ids_tail;
    struct BSTNode * left, *right;
} BSTNode;


BSTNode* CreateNodeBST(int data);
int      addIDBST(BSTNode *node, int id);
BSTNode* insertNodeBST(BSTNode *node, Record r, int *ok);
BSTNode* LookUpBST(BSTNode *root, int target);
BSTNode* LookUpBSTTrace(BSTNode *root, int target);
void     inOrder(const BSTNode *root);
void     preOrder(const BSTNode *root);
void     postOrder(const BSTNode *root);
int      heightBST(const BSTNode *root);
BSTNode* buildBalancedBST(const Record *sorted, int n);
void     freeBST(BSTNode *root);
void inOrderLimited(const BSTNode *root, int *left);
void     printTreeBST(const BSTNode *root, int depth);

typedef enum{
    SORT_NONE = 0,
    SORT_INSERTION,
    SORT_MERGE,
    SORT_COUNTING,
} SortAlgorithm;

typedef enum {
    SIZE_EMPTY = 0,
    SIZE_SMALL,
    SIZE_MEDIUM,
    SIZE_LARGE,
    SIZE_VERY_LARGE,
}SizeClass;

typedef struct{
    SortAlgorithm algorithm;
    SizeClass size_class;
    int n;
    int min_value;
    int max_value;
    long long value_range;
    double out_of_order_ratio;
    int ran_sorting;
    const char*reason;
}SortDecision;
// prototipos
Record* load_and_validate(const char* filename, int* out_count);
int is_nondecreasing(const Record*arr, int n);
double out_of_order_ratio(const Record* arr, int n);
int verify_sorted_view(const Record* original, const Record* sorted, int n);

SizeClass classify_size(int n);
const char* size_class_label(SizeClass sc);
const char* sort_algorithm_label(SortAlgorithm alg);
SortDecision decide_sort_policy(const Record* arr, int n, int is_search_batch, int batch_size);

void insertion_sort_records(Record* arr, int n);
void merge_sort_records(Record* arr, int n);
int counting_sort_records(Record* arr, int n, long long max_range);
int run_sort_algorithm(const Record* src, Record* dst, int n, SortAlgorithm alg, double* elapsed_ms);

Node* append_to_list(Node* head, Record record);
void traverse_list(Node* head, int limit);
Node* remove_from_list(Node* head, int target_id);
void free_list(Node* head);

// prototipos pila
Node* push_stack(Node* top, Record record);
Node* pop_stack(Node* top);
void peek_stack(Node* top);

// prototipos cola
Node* enqueue(Node* rear, Node** front, Record record);
Node* dequeue(Node** front);


// propotipos lista circular
Node* append_to_circular(Node* head, Record record);
void traverse_circular_special(Node* head);
void free_circular(Node* head);

// prototipos lista doblemente ligada
DoubleNode* append_to_double(DoubleNode* head, Record record);
void traverse_double_forward(DoubleNode* head, int limit);
void traverse_double_backward(DoubleNode* head, int limit);
DoubleNode* remove_interior_double(DoubleNode* head, int target_id);
void free_double_list(DoubleNode* head);

// Codigo para graphs

typedef struct AdjNode {
    int vertex;
    struct AdjNode *next;
} AdjNode;

typedef struct Graph {
    int V;
    AdjNode **head;
    AdjNode **tail;
    const Record *rec;
    long edges;
} Graph;

typedef struct IntNode {
    int v;
    struct IntNode *next;
} IntNode;

Graph* createGraph(const Record *records, int n);
int    addEdgeGraph(Graph *g, int u, int v);
Graph* buildGraphFromRecords(const Record *records, int n);
void   freeGraph(Graph *g);
void   printAdjacencyLists(const Graph *g, int max_show);
void   printGraphSummary(const Graph *g);
int    enqueueInt(IntNode **front, IntNode **rear, int v);
int    dequeueInt(IntNode **front, IntNode **rear, int *v);
void   freeIntQueue(IntNode *front);
int    bfsGraph(const Graph *g, int source, int *pred, int *dist, int verbose);
int    reconstructPath(const int *pred, int source, int target, int *path_out);
void   printPath(const Graph *g, const int *path, int len);
void   traceBFS(const Graph *g, int source, int target);
int    dfsGraph(const Graph *g, int source, int *order, int *visited);
void   dfsRecursive(const Graph *g, int u, int *visited, int *order, int *count);
void   printDFSOrder(const int *order, int count, int max_show);
int    readSourceTarget(int V, int *src, int *dst);
void   graphMenuOption(const Record *master, int count);
void   graphBenchmarkReport(const Record *master, int count);

#endif