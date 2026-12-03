#include <stdio.h>
#include <stdlib.h>

/* Division Method */
long division(long key, int m) { return key % m; }

/* Mid-Square Method */
long mid_square(long key, int m)
{
    unsigned long long sq = (unsigned long long)key * (unsigned long long)key;
    return (long)((sq / 10000ULL) % 10000ULL) % m;
}

/* Folding Method */
long folding(long key, int m)
{
    long a = (key / 10000) % 100, b = (key / 100) % 100, c = key % 100;
    return (a + b + c) % m;
}

void ht_init(HashTable *t, int m, int s, HashFn h)
{
    t->m = m; t->s = s; t->cap = m * s; t->h = h;
    t->slots = calloc(t->cap, sizeof(Student *));
    t->home = calloc(m, sizeof(int));
    if (!t->slots || !t->home) { fprintf(stderr, "memory allocation failed\n"); exit(1); }
    t->collisions = 0; t->max_probe = 0;
}

void ht_free(HashTable *t) { free(t->slots); free(t->home); }

void ht_insert(HashTable *t, const Student *r)
{
    int b = (int)t->h(r->id, t->m);
    int pos = b * t->s, probes = 0;
    t->home[b]++;
    for (;;) {
        probes++;
        if (t->slots[pos] == NULL) { t->slots[pos] = r; break; }
        t->collisions++;
        pos = (pos + 1) % t->cap;
        if (probes > t->cap) { fprintf(stderr, "table full\n"); exit(1); }
    }
    if (probes > t->max_probe) t->max_probe = probes;
}

const Student *ht_search(const HashTable *t, long key)
{
    int pos = (int)t->h(key, t->m) * t->s;
    for (int i = 0; i < t->cap; i++) {
        const Student *r = t->slots[pos];
        if (r == NULL) return NULL;
        if (r->id == key) return r;
        pos = (pos + 1) % t->cap;
    }
    return NULL;
}

int ht_probes(const HashTable *t, long key)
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

void build(HashTable *t, const Student *st, int n, int m, int s, HashFn f)
{
    ht_init(t, m, s, f);
    for (int i = 0; i < n; i++) ht_insert(t, &st[i]);
}

void print_distribution(const HashTable *t)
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
