#include <stddef.h>

const Student *binary_search(const Student *arr, int n, long key)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (arr[mid].id == key) return &arr[mid];
        if (arr[mid].id < key) lo = mid + 1; else hi = mid - 1;
    }
    return NULL;
}

int binary_steps(const Student *arr, int n, long key)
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

int cmp_id(const void *a, const void *b)
{
    long x = ((const Student *)a)->id, y = ((const Student *)b)->id;
    return (x > y) - (x < y);
}
