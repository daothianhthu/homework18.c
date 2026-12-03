#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int load(const char *path, Student *st)
{
    FILE *f = fopen(path, "r");
    char line[256];
    int n = 0;
    if (!f) { perror("fopen"); exit(1); }
    if (!fgets(line, sizeof line, f)) { fclose(f); return 0; }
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
