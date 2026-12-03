#define _POSIX_C_SOURCE 199309L
#include <time.h>

volatile long g_sink;
volatile long g_key;

double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

double time_hash(const HashTable *t)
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

double time_binary(const Student *arr, int n)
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

double median3(double a, double b, double c)
{
    if (a > b) { double t = a; a = b; b = t; }
    if (b > c) { b = c; }
    return a > b ? a : b;
}
