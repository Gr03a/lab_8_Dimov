#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <queue>
#include <chrono>
#include <windows.h>

using namespace std;

bool verbose = false;

struct Node {
    int vertex;
    struct Node* next;
};

struct SvoQueue {
    struct Node* head;
    struct Node* tail;
};

static void sq_init(struct SvoQueue* q) {
    q->head = q->tail = NULL;
}

static bool sq_empty(const struct SvoQueue* q) {
    return q->head == NULL;
}

static void sq_push(struct SvoQueue* q, int v) {
    struct Node* n = (struct Node*)malloc(sizeof(struct Node));
    n->vertex = v;
    n->next = NULL;
    if (q->tail == NULL) q->head = n;
    else q->tail->next = n;
    q->tail = n;
}

static int sq_pop(struct SvoQueue* q) {
    struct Node* t = q->head;
    int v = t->vertex;
    q->head = t->next;
    if (q->head == NULL) q->tail = NULL;
    free(t);
    return v;
}

static void sq_free(struct SvoQueue* q) {
    while (q->head != NULL) {
        struct Node* t = q->head;
        q->head = t->next;
        free(t);
    }
    q->tail = NULL;
}

static int** build_matrix(int n, int edge_pct) {
    int** G = (int**)malloc(n * sizeof(int*));
    for (int i = 0; i < n; i++) G[i] = (int*)malloc(n * sizeof(int));

    for (int i = 0; i < n; i++) {
        G[i][i] = 0;
        for (int j = i + 1; j < n; j++) {
            int e = (rand() % 100 < edge_pct) ? 1 : 0;
            G[i][j] = G[j][i] = e;
        }
    }
    return G;
}

static void drop_matrix(int** G, int n) {
    for (int i = 0; i < n; i++) free(G[i]);
    free(G);
}

static void show_matrix(int** G, int n) {
    printf("     ");
    for (int j = 0; j < n; j++) printf("v%-3d", j);
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("v%-3d ", i);
        for (int j = 0; j < n; j++) printf("%-4d", G[i][j]);
        printf("\n");
    }
}

static struct Node* mk_node(int v) {
    struct Node* n = (struct Node*)malloc(sizeof(struct Node));
    n->vertex = v;
    n->next = NULL;
    return n;
}

static void lst_pop(struct Node** head) {
    struct Node* t = *head;
    *head = t->next;
    free(t);
}

static void show_lists(struct Node** adj, int n) {
    for (int i = 0; i < n; i++) {
        printf("v%d:", i);
        for (struct Node* t = adj[i]; t; t = t->next) printf(" %d", t->vertex);
        printf("\n");
    }
}

static struct Node** make_lists(int** G, int n) {
    struct Node** adj = (struct Node**)malloc(n * sizeof(struct Node*));
    for (int i = 0; i < n; i++) adj[i] = NULL;

    for (int i = 0; i < n; i++) {
        for (int j = n - 1; j >= 0; j--) {
            if (G[i][j] == 1) {
                struct Node* nd = mk_node(j);
                nd->next = adj[i];
                adj[i] = nd;
            }
        }
    }
    return adj;
}

static void drop_lists(struct Node** adj, int n) {
    for (int i = 0; i < n; i++) while (adj[i]) lst_pop(&adj[i]);
    free(adj);
}

static void reset_marks(bool* mark, int n) {
    for (int i = 0; i < n; i++) mark[i] = false;
}

static void bfs_matrix_std(int v, int n, int** G, bool* mark) {
    queue<int> Q;
    Q.push(v);
    mark[v] = true;
    while (!Q.empty()) {
        int u = Q.front(); Q.pop();
        if (verbose) printf("%d ", u);
        for (int i = 0; i < n; i++) {
            if (G[u][i] == 1 && !mark[i]) {
                mark[i] = true;
                Q.push(i);
            }
        }
    }
}

static void bfs_list_std(int v, struct Node** adj, bool* mark) {
    queue<int> Q;
    Q.push(v);
    mark[v] = true;
    while (!Q.empty()) {
        int u = Q.front(); Q.pop();
        if (verbose) printf("%d ", u);
        for (struct Node* t = adj[u]; t; t = t->next) {
            int w = t->vertex;
            if (!mark[w]) { mark[w] = true; Q.push(w); }
        }
    }
}

static void bfs_matrix_svo(int v, int n, int** G, bool* mark) {
    struct SvoQueue Q;
    sq_init(&Q);
    sq_push(&Q, v);
    mark[v] = true;
    while (!sq_empty(&Q)) {
        int u = sq_pop(&Q);
        if (verbose) printf("%d ", u);
        for (int i = 0; i < n; i++) {
            if (G[u][i] == 1 && !mark[i]) {
                mark[i] = true;
                sq_push(&Q, i);
            }
        }
    }
    sq_free(&Q);
}

static void bfs_list_svo(int v, struct Node** adj, bool* mark) {
    struct SvoQueue Q;
    sq_init(&Q);
    sq_push(&Q, v);
    mark[v] = true;
    while (!sq_empty(&Q)) {
        int u = sq_pop(&Q);
        if (verbose) printf("%d ", u);
        for (struct Node* t = adj[u]; t; t = t->next) {
            int w = t->vertex;
            if (!mark[w]) { mark[w] = true; sq_push(&Q, w); }
        }
    }
    sq_free(&Q);
}

static void bfs_all_matrix(int n, int start, int** G, bool* mark,
    void (*fn)(int, int, int**, bool*)) {
    fn(start, n, G, mark);
    for (int i = 0; i < n; i++)
        if (!mark[i]) fn(i, n, G, mark);
}

static void bfs_all_lists(int n, int start, struct Node** adj, bool* mark,
    void (*fn)(int, struct Node**, bool*)) {
    fn(start, adj, mark);
    for (int i = 0; i < n; i++)
        if (!mark[i]) fn(i, adj, mark);
}

static double now_sec() {
    return chrono::duration<double>(
        chrono::high_resolution_clock::now().time_since_epoch()).count();
}

static void run_std_queue(int n, int** G, struct Node** adj, int start) {
    bool* mark = (bool*)calloc(n, sizeof(bool));
    printf("\nBFS (std::queue, матрица). Старт: %d. Порядок: ", start);
    bfs_all_matrix(n, start, G, mark, bfs_matrix_std);
    printf("\n");
    free(mark);

    mark = (bool*)calloc(n, sizeof(bool));
    printf("\nBFS (std::queue, списки). Старт: %d. Порядок: ", start);
    bfs_all_lists(n, start, adj, mark, bfs_list_std);
    printf("\n");
    free(mark);
}

static void run_svo_queue(int n, int** G, struct Node** adj, int start) {
    bool* mark = (bool*)calloc(n, sizeof(bool));
    printf("\nBFS (своя очередь, матрица). Старт: %d. Порядок: ", start);
    bfs_all_matrix(n, start, G, mark, bfs_matrix_svo);
    printf("\n");
    free(mark);

    mark = (bool*)calloc(n, sizeof(bool));
    printf("\nBFS (своя очередь, списки). Старт: %d. Порядок: ", start);
    bfs_all_lists(n, start, adj, mark, bfs_list_svo);
    printf("\n");
    free(mark);
}

static void bench_one_case(int n, int edge_pct) {
    printf("\n=== Замеры BFS: std::queue vs своя очередь ===\n");
    printf("Вершин: %d | вероятность ребра: %d%%\n\n", n, edge_pct);
    printf("%-32s %12s\n", "Реализация", "мкс");
    printf("--------------------------------------------\n");

    int** G = build_matrix(n, edge_pct);
    struct Node** adj = make_lists(G, n);
    bool* mark = (bool*)calloc(n, sizeof(bool));

    bool saved = verbose;
    verbose = false;

    double a, b;

    reset_marks(mark, n);
    a = now_sec();
    bfs_all_matrix(n, 0, G, mark, bfs_matrix_std);
    b = now_sec();
    printf("%-32s %12.2f\n", "std::queue + матрица", (b - a) * 1000000.0);

    reset_marks(mark, n);
    a = now_sec();
    bfs_all_lists(n, 0, adj, mark, bfs_list_std);
    b = now_sec();
    printf("%-32s %12.2f\n", "std::queue + списки", (b - a) * 1000000.0);

    reset_marks(mark, n);
    a = now_sec();
    bfs_all_matrix(n, 0, G, mark, bfs_matrix_svo);
    b = now_sec();
    printf("%-32s %12.2f\n", "своя очередь + матрица", (b - a) * 1000000.0);

    reset_marks(mark, n);
    a = now_sec();
    bfs_all_lists(n, 0, adj, mark, bfs_list_svo);
    b = now_sec();
    printf("%-32s %12.2f\n", "своя очередь + списки", (b - a) * 1000000.0);

    printf("--------------------------------------------\n");

    verbose = saved;
    free(mark);
    drop_lists(adj, n);
    drop_matrix(G, n);
}

static void bench_fixed_cases() {
    int ns[] = { 50, 100, 200 };
    int ps[] = { 25, 80 };

    for (int pi = 0; pi < 2; pi++) {
        for (int ni = 0; ni < 3; ni++) {
            bench_one_case(ns[ni], ps[pi]);
        }
    }
}

int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    setvbuf(stdin, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);
    srand((unsigned int)time(NULL));

    int n, edge_pct, start;

    printf("Количество вершин: ");
    scanf("%d", &n);

    printf("Вероятность ребра, 0..100: ");
    scanf("%d", &edge_pct);

    int** G = build_matrix(n, edge_pct);
    struct Node** adj = make_lists(G, n);

    printf("\nМатрица смежности G (%d вершин, %d%%):\n", n, edge_pct);
    show_matrix(G, n);
    printf("\nСписки смежности:\n");
    show_lists(adj, n);

    printf("\nСтартовая вершина (0..%d): ", n - 1);
    scanf("%d", &start);

    verbose = true;

    printf("\n--- Задание 1: std::queue ---\n");
    double a = now_sec();
    run_std_queue(n, G, adj, start);
    double b = now_sec();
    printf("Время: %.6f сек.\n", b - a);

    printf("\n--- Задание 2: своя очередь ---\n");
    a = now_sec();
    run_svo_queue(n, G, adj, start);
    b = now_sec();
    printf("Время: %.6f сек.\n", b - a);

    verbose = false;

    bench_one_case(n, edge_pct);
    bench_fixed_cases();

    drop_lists(adj, n);
    drop_matrix(G, n);

    printf("\n");
    system("pause");
    return 0;
}