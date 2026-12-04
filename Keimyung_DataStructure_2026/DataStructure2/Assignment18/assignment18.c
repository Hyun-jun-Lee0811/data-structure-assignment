#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STUDENTS 1000
#define NAME_LEN 32
#define CSV_DEFAULT "C:\\Users\\user\\source\\repos\\data-structure-assignment\\Keimyung_DataStructure_2026\\DataStructure2\\Assignment18\\dataset_id_ascending(100 sampled).csv"
#define SEARCH_REPEAT 1000000

typedef struct {
    int  id;
    char name[NAME_LEN];
    char gender;
    int  korean, english, math;
    int  total;
} Student;

typedef struct {
    int     used;
    Student data;
} Slot;

typedef struct {
    int   m;
    int   s;
    Slot* slots;
} HashTable;

typedef unsigned long long u64;
typedef int (*HashFunc)(int id, int m);

typedef struct {
    int totalCollisions;
    int maxProbe;
    int home[512];
} InsertResult;

static long long elapsedNs(struct timespec a, struct timespec b)
{
    return (long long)(b.tv_sec - a.tv_sec) * 1000000000LL + (b.tv_nsec - a.tv_nsec);
}

static int readStudents(const char* path, Student* arr, int maxCount)
{
    FILE* fp = fopen(path, "r");
    char  line[256];
    int   n = 0;

    if (!fp) {
        printf("CSV 파일을 열 수 없습니다: %s\n", path);
        return -1;
    }

    fgets(line, sizeof(line), fp);
    while (n < maxCount && fgets(line, sizeof(line), fp)) {
        Student s;
        if (sscanf(line, "%d,%31[^,],%c,%d,%d,%d",
            &s.id, s.name, &s.gender, &s.korean, &s.english, &s.math) == 6) {
            s.total = s.korean + s.english + s.math;
            arr[n++] = s;
        }
    }
    fclose(fp);
    return n;
}

static int hashDivision(int id, int m)
{
    return id % m;
}

static int hashMidSquare(int id, int m)
{
    u64 sq = (u64)id * (u64)id;
    u64 mid = (sq / 1000ULL) % 100000ULL;
    return (int)(mid % (u64)m);
}

static int hashFolding(int id, int m)
{
    int sum = 0;
    int x = id;

    while (x > 0) {
        sum += x % 1000;
        x /= 1000;
    }
    return sum % m;
}

static void tableInit(HashTable* t, int m, int s)
{
    t->m = m;
    t->s = s;
    t->slots = (Slot*)calloc((size_t)m * s, sizeof(Slot));
}

static void tableFree(HashTable* t)
{
    free(t->slots);
    t->slots = NULL;
}

static int tableInsert(HashTable* t, const Student* st, HashFunc hf,
    int* collisions, int* probeLen)
{
    int capacity = t->m * t->s;
    int start = hf(st->id, t->m) * t->s;
    int coll = 0;
    int probe = 0;
    int i;

    for (i = 0; i < capacity; i++) {
        int idx = (start + i) % capacity;
        probe++;
        if (!t->slots[idx].used) {
            t->slots[idx].used = 1;
            t->slots[idx].data = *st;
            *collisions = coll;
            *probeLen = probe;
            return 0;
        }
        coll++;
    }

    *collisions = coll;
    *probeLen = probe;
    return -1;
}

static const Student* tableSearch(const HashTable* t, int id, HashFunc hf)
{
    int capacity = t->m * t->s;
    int start = hf(id, t->m) * t->s;
    int i;

    for (i = 0; i < capacity; i++) {
        int idx = (start + i) % capacity;
        if (!t->slots[idx].used) {
            break;
        }
        if (t->slots[idx].data.id == id) {
            return &t->slots[idx].data;
        }
    }
    return NULL;
}

static InsertResult buildTable(HashTable* t, const Student* arr, int n, HashFunc hf)
{
    InsertResult r;
    int i;

    memset(&r, 0, sizeof(r));
    for (i = 0; i < n; i++) {
        int coll;
        int probe;
        r.home[hf(arr[i].id, t->m)]++;
        tableInsert(t, &arr[i], hf, &coll, &probe);
        r.totalCollisions += coll;
        if (probe > r.maxProbe) {
            r.maxProbe = probe;
        }
    }
    return r;
}

static void quickSortById(Student* a, int lo, int hi)
{
    int i = lo;
    int j = hi;
    int pivot = a[(lo + hi) / 2].id;

    while (i <= j) {
        while (a[i].id < pivot) {
            i++;
        }
        while (a[j].id > pivot) {
            j--;
        }
        if (i <= j) {
            Student tmp = a[i];
            a[i] = a[j];
            a[j] = tmp;
            i++;
            j--;
        }
    }

    if (lo < j) {
        quickSortById(a, lo, j);
    }
    if (i < hi) {
        quickSortById(a, i, hi);
    }
}

static int binarySearchId(const Student* a, int n, int id)
{
    int low = 0;
    int high = n - 1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (a[mid].id == id) {
            return mid;
        }
        if (a[mid].id < id) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }
    return -1;
}

static void printBucketDistribution(const char* name, const InsertResult* r, int m)
{
    int b;

    printf("\n<%s>\n", name);
    for (b = 0; b < m; b++) {
        printf("%3d:%d ", b, r->home[b]);
        if ((b + 1) % 10 == 0) {
            printf("\n");
        }
    }
    if (m % 10 != 0) {
        printf("\n");
    }
}

static void runExperiment1(const Student* arr, int n)
{
    int ms[2] = { 101, 100 };
    int s = 2;
    int k;

    printf("\n[Experiment 1] Prime vs Non-Prime\n\n");
    printf("%-6s%-6s%-10s%-12s\n", "m", "s", "Capacity", "Collisions");
    printf("-----------------------------------\n");
    for (k = 0; k < 2; k++) {
        HashTable t;
        InsertResult r;
        tableInit(&t, ms[k], s);
        r = buildTable(&t, arr, n, hashDivision);
        tableFree(&t);
        printf("%-6d%-6d%-10d%-12d\n", ms[k], s, ms[k] * s, r.totalCollisions);
    }
}

static void runExperiment2(const Student* arr, int n)
{
    const int m = 101;
    const int s = 2;
    const char* names[3] = { "Division", "Mid-Square", "Folding" };
    HashFunc funcs[3] = { hashDivision, hashMidSquare, hashFolding };
    InsertResult res[3];
    int k;

    for (k = 0; k < 3; k++) {
        HashTable t;
        tableInit(&t, m, s);
        res[k] = buildTable(&t, arr, n, funcs[k]);
        tableFree(&t);
    }

    printf("\n[Experiment 2] Hash Functions\n\n");
    printf("%-13s%-14s%-18s\n", "Method", "Collisions", "Max Probe Length");
    printf("--------------------------------------------\n");
    for (k = 0; k < 3; k++) {
        printf("%-13s%-14d%-18d\n", names[k], res[k].totalCollisions, res[k].maxProbe);
    }

    printf("\n* Bucket key distribution (bucket:keys)\n");
    for (k = 0; k < 3; k++) {
        printBucketDistribution(names[k], &res[k], m);
    }
}

static void runExperiment3(const Student* unsorted, int n)
{
    const int m = 101;
    const int s = 2;
    HashTable t;
    Student* sorted = (Student*)malloc(sizeof(Student) * n);
    struct timespec t0;
    struct timespec t1;
    long long hashTotal;
    long long binTotal;
    volatile long long sink = 0;
    int key;
    int i;
    const Student* found;

    tableInit(&t, m, s);
    buildTable(&t, unsorted, n, hashDivision);
    memcpy(sorted, unsorted, sizeof(Student) * n);
    quickSortById(sorted, 0, n - 1);

    srand((unsigned)time(NULL));
    key = unsorted[rand() % n].id;

    found = tableSearch(&t, key, hashDivision);
    if (!found) {
        free(sorted);
        tableFree(&t);
        return;
    }

    printf("\n[Experiment 3] Search Performance\n\n");
    printf("ID : %d, Name : %s, Korean : %d, English : %d, Math : %d, Total : %d\n\n",
        found->id, found->name, found->korean, found->english, found->math, found->total);
    printf("Searches : %d\n\n", SEARCH_REPEAT);

    for (i = 0; i < 1000; i++) {
        sink += tableSearch(&t, key, hashDivision)->total;
        sink += sorted[binarySearchId(sorted, n, key)].total;
    }

    timespec_get(&t0, TIME_UTC);
    for (i = 0; i < SEARCH_REPEAT; i++) {
        sink += tableSearch(&t, key, hashDivision)->total;
    }
    timespec_get(&t1, TIME_UTC);
    hashTotal = elapsedNs(t0, t1);

    timespec_get(&t0, TIME_UTC);
    for (i = 0; i < SEARCH_REPEAT; i++) {
        sink += sorted[binarySearchId(sorted, n, key)].total;
    }
    timespec_get(&t1, TIME_UTC);
    binTotal = elapsedNs(t0, t1);

    printf("%-16s%-18s%-16s\n", "Method", "Total Time(ns)", "Average Time(ns)");
    printf("----------------------------------------------------\n");
    printf("%-16s%-18lld%-16.2f\n", "Hash Search", hashTotal, (double)hashTotal / SEARCH_REPEAT);
    printf("%-16s%-18lld%-16.2f\n", "Binary Search", binTotal, (double)binTotal / SEARCH_REPEAT);

    free(sorted);
    tableFree(&t);
}

int main(int argc, char** argv)
{
    Student arr[MAX_STUDENTS];
    const char* path = (argc > 1) ? argv[1] : CSV_DEFAULT;
    int n = readStudents(path, arr, MAX_STUDENTS);

    if (n <= 0) {
        return 1;
    }

    runExperiment1(arr, n);
    runExperiment2(arr, n);
    runExperiment3(arr, n);
    return 0;
}