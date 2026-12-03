/* 과제 18: 해시 함수와 해시 테이블의 성능 비교 (C 구현)
 * 컴파일: gcc -O2 -o hash_experiment hash_experiment.c
 * 실행  : ./hash_experiment [csv경로]
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STU 1000
#define REPEAT  10000000L   /* 실험 3 반복 횟수 (두 방법 동일) */
#define SEED    18

typedef struct {
    long id;
    char name[32];
    int korean, english, math, total;
} Student;

typedef long (*HashFn)(long key, int m);

/* ------------------------------------------------ 데이터 읽기 */
static int load(const char *path, Student *st)
{
    FILE *f = fopen(path, "r");
    char line[256];
    int n = 0;
    if (!f) { perror("fopen"); exit(1); }
    if (!fgets(line, sizeof line, f)) { fclose(f); return 0; }   /* 헤더 건너뜀 */
    while (fgets(line, sizeof line, f) && n < MAX_STU) {
        char *id = strtok(line, ",\r\n");
        char *nm = strtok(NULL, ",\r\n");
        char *gd = strtok(NULL, ",\r\n");
        char *k  = strtok(NULL, ",\r\n");
        char *e  = strtok(NULL, ",\r\n");
        char *m  = strtok(NULL, ",\r\n");
        if (!id || !nm || !gd || !k || !e || !m) continue;
        st[n].id = atol(id);
        strncpy(st[n].name, nm, 31); st[n].name[31] = '\0';
        st[n].korean = atoi(k); st[n].english = atoi(e); st[n].math = atoi(m);
        st[n].total = st[n].korean + st[n].english + st[n].math;
        n++;
    }
    fclose(f);
    return n;
}

/* ------------------------------------------------ 해시 함수 */
/* 제산법: H = id mod m */
static long division(long key, int m) { return key % m; }

/* 중간 제곱법: id^2 을 12자리로 보고 가운데 4자리(인덱스 4~7)를 mod m */
static long mid_square(long key, int m)
{
    unsigned long long sq = (unsigned long long)key * (unsigned long long)key;
    return (long)((sq / 10000ULL) % 10000ULL) % m;
}

/* 폴딩법: 6자리 학번을 2자리씩 3등분하여 합산 후 mod m
 * 예) 100141 -> 10 + 01 + 41 = 52 */
static long folding(long key, int m)
{
    long a = (key / 10000) % 100, b = (key / 100) % 100, c = key % 100;
    return (a + b + c) % m;
}

/* ------------------------------------------------ 해시 테이블 */
typedef struct {
    int m, s, cap;
    HashFn h;
    const Student **slots;   /* 길이 m*s, NULL이면 빈 슬롯 */
    int *home;               /* 버킷별 해시 결과 개수 (키 값 밀도) */
    long collisions;
    int max_probe;
} HashTable;

static void ht_init(HashTable *t, int m, int s, HashFn h)
{
    t->m = m; t->s = s; t->cap = m * s; t->h = h;
    t->slots = calloc(t->cap, sizeof(Student *));
    t->home  = calloc(m, sizeof(int));
    t->collisions = 0; t->max_probe = 0;
}

static void ht_free(HashTable *t) { free(t->slots); free(t->home); }

/* 선형 조사: 해시 버킷의 첫 슬롯에서 시작, 한 칸씩 이동, 끝이면 0으로 순환 */
static void ht_insert(HashTable *t, const Student *r)
{
    int b = (int)t->h(r->id, t->m);
    int pos = b * t->s, probes = 0;
    t->home[b]++;
    for (;;) {
        probes++;
        if (t->slots[pos] == NULL) { t->slots[pos] = r; break; }
        t->collisions++;                         /* 다른 키가 있는 슬롯을 만남 */
        pos = (pos + 1) % t->cap;
        if (probes > t->cap) { fprintf(stderr, "table full\n"); exit(1); }
    }
    if (probes > t->max_probe) t->max_probe = probes;
}

static const Student *ht_search(const HashTable *t, long key)
{
    int pos = (int)t->h(key, t->m) * t->s;
    for (int i = 0; i < t->cap; i++) {
        const Student *r = t->slots[pos];
        if (r == NULL) return NULL;              /* 빈 슬롯 -> 없음 */
        if (r->id == key) return r;
        pos = (pos + 1) % t->cap;
    }
    return NULL;
}

static int ht_probes(const HashTable *t, long key)
{
    int pos = (int)t->h(key, t->m) * t->s, n = 0;
    for (int i = 0; i < t->cap; i++) {
        const Student *r = t->slots[pos];
        n++;
        if (r == NULL || r->id == key) break;
        pos = (pos + 1) % t->cap;
    }
    return n;
}

static void build(HashTable *t, const Student *st, int n, int m, int s, HashFn f)
{
    ht_init(t, m, s, f);
    for (int i = 0; i < n; i++) ht_insert(t, &st[i]);   /* 항상 같은 순서로 삽입 */
}

/* ------------------------------------------------ 이진 탐색 */
static const Student *binary_search(const Student *arr, int n, long key)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (arr[mid].id == key) return &arr[mid];
        if (arr[mid].id < key) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}

static int binary_steps(const Student *arr, int n, long key)
{
    int lo = 0, hi = n - 1, c = 0;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        c++;
        if (arr[mid].id == key) break;
        if (arr[mid].id < key) lo = mid + 1; else hi = mid - 1;
    }
    return c;
}

static int cmp_id(const void *a, const void *b)
{
    long x = ((const Student *)a)->id, y = ((const Student *)b)->id;
    return (x > y) - (x < y);
}

/* ------------------------------------------------ 출력 도우미 */
static void print_distribution(const HashTable *t)
{
    int hist[64] = {0}, used = 0, maxc = 0, items = 0;
    for (int b = 0; b < t->m; b++) {
        int c = t->home[b];
        if (c) used++;
        if (c > maxc) maxc = c;
        if (c < 64) hist[c]++;
    }
    printf("    사용 버킷 %d/%d, 빈 버킷 %d, 한 버킷 최대 키 수 %d\n", used, t->m, t->m - used, maxc);
    printf("    [키 개수별 버킷 수] ");
    int first = 1;
    for (int k = 0; k <= maxc; k++)
        if (hist[k]) { printf("%s%d개:%d버킷", first ? "" : ", ", k, hist[k]); first = 0; }
    printf("\n    [버킷별 해시 키 수] (버킷:개수, 0개 버킷 생략)\n      ");
    for (int b = 0; b < t->m; b++) {
        if (!t->home[b]) continue;
        printf("%d:%d  ", b, t->home[b]);
        if (++items % 12 == 0) printf("\n      ");
    }
    printf("\n    [버킷 10개 구간별 키 수]\n");
    for (int lo = 0; lo < t->m; lo += 10) {
        int hi = lo + 9 < t->m - 1 ? lo + 9 : t->m - 1, c = 0;
        for (int b = lo; b <= hi; b++) c += t->home[b];
        printf("      %3d-%3d | ", lo, hi);
        for (int i = 0; i < c; i++) putchar('#');
        printf(" %d\n", c);
    }
}

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* 최적화로 반복이 제거되지 않도록 volatile 사용 */
static volatile long g_sink;
static volatile long g_key;

static double time_hash(const HashTable *t)
{
    long sum = 0;
    double t0 = now_sec();
    for (long i = 0; i < REPEAT; i++) {
        const Student *r = ht_search(t, g_key);
        sum += r ? r->total : 0;
    }
    double e = now_sec() - t0;
    g_sink = sum;
    return e;
}

static double time_binary(const Student *arr, int n)
{
    long sum = 0;
    double t0 = now_sec();
    for (long i = 0; i < REPEAT; i++) {
        const Student *r = binary_search(arr, n, g_key);
        sum += r ? r->total : 0;
    }
    double e = now_sec() - t0;
    g_sink = sum;
    return e;
}

static double median3(double a, double b, double c)
{
    if (a > b) { double t = a; a = b; b = t; }
    if (b > c) { b = c; }
    return a > b ? a : b;
}

/* ------------------------------------------------ main */
int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "dataset_id_ascending(100 sampled).csv";
    static Student students[MAX_STU];
    int n = load(path, students);
    printf("데이터: %d명 (%s)\n\n", n, path);

    /* ---------------- 실험 1 */
    printf("[Experiment 1] Prime vs Non-Prime  (Division Method)\n\n");
    printf("%-6s%-6s%-12s%-12s%s\n", "m", "s", "Capacity", "Collisions", "MaxProbe");
    printf("---------------------------------------------\n");
    int ms1[2] = {101, 100};
    for (int i = 0; i < 2; i++) {
        HashTable t;
        build(&t, students, n, ms1[i], 2, division);
        printf("%-6d%-6d%-12d%-12ld%d\n", t.m, t.s, t.cap, t.collisions, t.max_probe);
        ht_free(&t);
    }
    printf("\n");

    /* 보조 실험: 규칙적인 키 (학번 x 10) */
    static Student reg[MAX_STU];
    memcpy(reg, students, sizeof(Student) * n);
    for (int i = 0; i < n; i++) reg[i].id *= 10;
    printf("[Experiment 1-B] 보조: 키가 규칙적인 경우 (학번 x 10)\n\n");
    printf("%-6s%-6s%-12s%-12s%s\n", "m", "s", "Capacity", "Collisions", "MaxProbe");
    printf("---------------------------------------------\n");
    for (int i = 0; i < 2; i++) {
        HashTable t;
        build(&t, reg, n, ms1[i], 2, division);
        printf("%-6d%-6d%-12d%-12ld%d\n", t.m, t.s, t.cap, t.collisions, t.max_probe);
        ht_free(&t);
    }
    printf("\n");

    /* ---------------- 실험 2 */
    const char *names[3] = {"Division", "Mid-Square", "Folding"};
    HashFn fns[3] = {division, mid_square, folding};
    int cfg[3][2] = {{101, 2}, {100, 2}, {53, 2}};
    for (int c = 0; c < 3; c++) {
        int m = cfg[c][0], s = cfg[c][1];
        HashTable tabs[3];
        printf("[Experiment 2] Hash Functions  (m=%d, s=%d, Capacity=%d)%s\n\n",
               m, s, m * s, c == 0 ? "" : "  (보조 실험)");
        printf("%-13s%-13s%s\n", "Method", "Collisions", "Max Probe Length");
        printf("--------------------------------------------\n");
        for (int f = 0; f < 3; f++) {
            build(&tabs[f], students, n, m, s, fns[f]);
            printf("%-13s%-13ld%d\n", names[f], tabs[f].collisions, tabs[f].max_probe);
        }
        printf("\n* Bucket key distribution\n");
        for (int f = 0; f < 3; f++) {
            printf("  - %s\n", names[f]);
            print_distribution(&tabs[f]);
            ht_free(&tabs[f]);
        }
        printf("\n");
    }

    /* ---------------- 실험 3 */
    const int M = 101, S = 2;
    HashTable table;
    build(&table, students, n, M, S, division);

    static Student sorted[MAX_STU];                 /* 정렬 시간은 측정 제외 */
    memcpy(sorted, students, sizeof(Student) * n);
    qsort(sorted, n, sizeof(Student), cmp_id);

    srand(SEED);
    long target = students[rand() % n].id;
    g_key = target;

    const Student *hr = ht_search(&table, target);
    const Student *br = binary_search(sorted, n, target);
    if (!hr || !br || hr->id != br->id) { fprintf(stderr, "search error\n"); return 1; }

    time_hash(&table); time_binary(sorted, n);      /* 워밍업 */
    double hs[3], bs[3];
    for (int i = 0; i < 3; i++) {
        hs[i] = time_hash(&table);
        bs[i] = time_binary(sorted, n);
    }
    double h_t = median3(hs[0], hs[1], hs[2]);
    double b_t = median3(bs[0], bs[1], bs[2]);

    printf("[Experiment 3] Search Performance\n\n");
    printf("검색 대상 학번: %ld  (이름=%s, 국어=%d, 영어=%d, 수학=%d, 총점=%d)\n",
           target, hr->name, hr->korean, hr->english, hr->math, hr->total);
    printf("Table: m=%d, s=%d, Hash=Division | 3회 측정 중앙값 사용\n\n", M, S);
    printf("Searches : %ld\n\n", REPEAT);
    printf("%-16s%-16s%s\n", "Method", "Total Time", "Average Time");
    printf("------------------------------------------------\n");
    printf("%-16s%8.4f s     %8.2f ns\n", "Hash Search",   h_t, h_t / REPEAT * 1e9);
    printf("%-16s%8.4f s     %8.2f ns\n", "Binary Search", b_t, b_t / REPEAT * 1e9);
    printf("\n(3회 측정 원시값) Hash: [%.4f, %.4f, %.4f]  Binary: [%.4f, %.4f, %.4f]\n",
           hs[0], hs[1], hs[2], bs[0], bs[1], bs[2]);
    printf("이 학번의 탐사 횟수: Hash=%d 슬롯, Binary=%d 단계\n",
           ht_probes(&table, target), binary_steps(sorted, n, target));
    double ph = 0, pb = 0;
    for (int i = 0; i < n; i++) {
        ph += ht_probes(&table, students[i].id);
        pb += binary_steps(sorted, n, students[i].id);
    }
    printf("전체 %d개 키 평균 탐사 횟수: Hash=%.2f 슬롯, Binary=%.2f 단계\n", n, ph / n, pb / n);
    ht_free(&table);
    return 0;
}