/* 공통 자료형, 상수 및 함수 선언 */
#ifndef HW18_COMMON_C
#define HW18_COMMON_C
#include <stdio.h>
#define MAX_STU 1000
#define REPEAT 10000000L
#define SEED 18

typedef struct {
    long id;
    char name[32];
    int korean, english, math, total;
} Student;

typedef long (*HashFn)(long key, int m);
typedef struct {
    int m, s, cap;
    HashFn h;
    const Student **slots;
    int *home;
    long collisions;
    int max_probe;
} HashTable;

int load(const char *path, Student *st);
long division(long key, int m);
long mid_square(long key, int m);
long folding(long key, int m);
void ht_init(HashTable *t, int m, int s, HashFn h);
void ht_free(HashTable *t);
void ht_insert(HashTable *t, const Student *r);
const Student *ht_search(const HashTable *t, long key);
int ht_probes(const HashTable *t, long key);
void build(HashTable *t, const Student *st, int n, int m, int s, HashFn f);
void print_distribution(const HashTable *t);
const Student *binary_search(const Student *arr, int n, long key);
int binary_steps(const Student *arr, int n, long key);
int cmp_id(const void *a, const void *b);
double now_sec(void);
double time_hash(const HashTable *t);
double time_binary(const Student *arr, int n);
double median3(double a, double b, double c);
extern volatile long g_sink;
extern volatile long g_key;
#endif
