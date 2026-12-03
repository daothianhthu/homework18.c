/* HW18: C 파일만으로 구성한 실행용 파일. main.c만 컴파일하세요. */
#define _POSIX_C_SOURCE 199309L
#include "common.c"
#include "student.c"
#include "hash.c"
#include "search.c"
#include "benchmark.c"
#include <stdlib.h>
#include <string.h>
#include <time.h>
int main(int argc, char **argv)
{
const char *path = argc > 1 ? argv[1] : "dataset_id_ascending(100 sampled).csv";
    static Student students[MAX_STU];
    int n = load(path, students);
    if (n <= 0) { fprintf(stderr, "No student data loaded.\n"); return 1; }
    printf("데이터: %d명 (%s)\n\n", n, path);

    /* Experiment 1 */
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

    /* Experiment 1-B: regular keys */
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

    /* Experiment 2 */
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

    /* Experiment 3 */
    const int M = 101, S = 2;
    HashTable table;
    build(&table, students, n, M, S, division);

    static Student sorted[MAX_STU];
    memcpy(sorted, students, sizeof(Student) * n);
    qsort(sorted, n, sizeof(Student), cmp_id);

    srand(SEED);
    long target = students[rand() % n].id;
    g_key = target;

    const Student *hr = ht_search(&table, target);
    const Student *br = binary_search(sorted, n, target);
    if (!hr || !br || hr->id != br->id) {
        fprintf(stderr, "search error\n");
        ht_free(&table);
        return 1;
    }

    time_hash(&table); time_binary(sorted, n); /* warm-up */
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
    printf("%-16s%8.4f s     %8.2f ns\n", "Hash Search", h_t, h_t / REPEAT * 1e9);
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
