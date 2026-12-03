#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NAME_LEN 32
#define LINE_LEN 256
#define CSV_FILE "dataset_id_ascending.csv"
#define EXP1_REPEAT 10000
#define EXP2_REPEAT 1000
#define BUILD_REPEAT 1000
#define MAX_RESULTS 20

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total;
} Student;

typedef struct {
    int maxTotal;
    int start;
} IndexEntry;

typedef struct {
    int m;
    double indexComp;
    double blockComp;
    double indexTime;
    double blockTime;
    double buildTime;
} IndexResult;

long long compareCount = 0;
volatile long long sink = 0;

int compareKey(int key, int value)
{
    compareCount++;
    if (key < value) {
        return -1;
    }
    if (key > value) {
        return 1;
    }
    return 0;
}

double elapsedNs(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) * 1000000000.0
        + (double)(end.tv_nsec - start.tv_nsec);
}

int readStudents(Student** students)
{
    FILE* fp = fopen(CSV_FILE, "r");
    char line[LINE_LEN];
    int lines = 0;
    int count = 0;
    Student* arr;
    Student s;

    if (fp == NULL) {
        perror("CSV file open error");
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        lines++;
    }
    rewind(fp);

    if (lines <= 1) {
        fclose(fp);
        return 0;
    }

    arr = (Student*)malloc(sizeof(Student) * lines);
    if (arr == NULL) {
        fclose(fp);
        return -1;
    }

    if (fgets(line, sizeof(line), fp) == NULL) {
        free(arr);
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, "%d,%31[^,],%c,%d,%d,%d",
            &s.id, s.name, &s.gender, &s.korean, &s.english, &s.math) == 6) {
            s.total = s.korean + s.english + s.math;
            arr[count] = s;
            count++;
        }
    }

    fclose(fp);
    *students = arr;
    return count;
}

void swapStudent(Student* a, Student* b)
{
    Student temp = *a;
    *a = *b;
    *b = temp;
}

void quickSort(Student* arr, int left, int right)
{
    int i = left;
    int j = right;
    int pivot;

    if (left >= right) {
        return;
    }

    pivot = arr[(left + right) / 2].total;

    while (i <= j) {
        while (arr[i].total < pivot) {
            i++;
        }
        while (arr[j].total > pivot) {
            j--;
        }
        if (i <= j) {
            swapStudent(&arr[i], &arr[j]);
            i++;
            j--;
        }
    }

    quickSort(arr, left, j);
    quickSort(arr, i, right);
}

int binaryFind(Student* arr, int n, int key)
{
    int low = 0;
    int high = n - 1;
    int mid;
    int cmp;

    while (low <= high) {
        mid = (low + high) / 2;
        cmp = compareKey(key, arr[mid].total);
        if (cmp == 0) {
            return mid;
        }
        else if (cmp < 0) {
            high = mid - 1;
        }
        else {
            low = mid + 1;
        }
    }

    return -1;
}

int interpolationFind(Student* arr, int n, int key)
{
    int low = 0;
    int high = n - 1;
    int pos;
    int cmp;

    while (low <= high) {
        if (compareKey(key, arr[low].total) < 0) {
            return -1;
        }
        if (compareKey(key, arr[high].total) > 0) {
            return -1;
        }

        if (arr[high].total == arr[low].total) {
            pos = low;
        }
        else {
            pos = low + (int)((long long)(key - arr[low].total) * (high - low)
                / (arr[high].total - arr[low].total));
        }

        cmp = compareKey(key, arr[pos].total);
        if (cmp == 0) {
            return pos;
        }
        else if (cmp < 0) {
            high = pos - 1;
        }
        else {
            low = pos + 1;
        }
    }

    return -1;
}

int countEqual(Student* arr, int n, int key, int pos)
{
    int start = pos;
    int end = pos;

    while (start > 0 && compareKey(key, arr[start - 1].total) == 0) {
        start--;
    }

    while (end < n - 1 && compareKey(key, arr[end + 1].total) == 0) {
        end++;
    }

    return end - start + 1;
}

int searchByMethod(Student* arr, int n, int key, int method)
{
    int pos;

    if (method == 0) {
        pos = binaryFind(arr, n, key);
    }
    else {
        pos = interpolationFind(arr, n, key);
    }

    if (pos == -1) {
        return 0;
    }

    return countEqual(arr, n, key, pos);
}

void buildIndex(Student* arr, int n, IndexEntry* index, int m)
{
    int base = n / m;
    int extra = n % m;
    int start = 0;
    int size;
    int b;

    for (b = 0; b < m; b++) {
        size = base;
        if (b < extra) {
            size++;
        }
        index[b].start = start;
        index[b].maxTotal = arr[start + size - 1].total;
        start += size;
    }
}

int findBlock(IndexEntry* index, int m, int key)
{
    int b;

    for (b = 0; b < m; b++) {
        if (compareKey(key, index[b].maxTotal) <= 0) {
            return b;
        }
    }

    return -1;
}

int scanBlock(Student* arr, int n, IndexEntry* index, int block, int key)
{
    int pos = index[block].start;
    int count = 0;
    int cmp;

    while (pos < n) {
        cmp = compareKey(key, arr[pos].total);
        if (cmp == 0) {
            count++;
        }
        else if (cmp < 0) {
            break;
        }
        pos++;
    }

    return count;
}

void runExperiment1(Student* arr, int n, int* keys, int keyCount)
{
    const char* names[2] = { "Binary Search", "Interpolation Search" };
    struct timespec start, end;
    long long total = (long long)EXP1_REPEAT * keyCount;
    double avgComp;
    double avgTime;
    int method;
    int r;
    int k;

    printf("[Experiment 1]\n");
    printf("Method                Avg.Comparisons    Avg.Time(ns)\n");
    printf("------------------------------------------------\n");

    for (method = 0; method < 2; method++) {
        for (k = 0; k < keyCount; k++) {
            sink += searchByMethod(arr, n, keys[k], method);
        }

        compareCount = 0;
        timespec_get(&start, TIME_UTC);
        for (r = 0; r < EXP1_REPEAT; r++) {
            for (k = 0; k < keyCount; k++) {
                sink += searchByMethod(arr, n, keys[k], method);
            }
        }
        timespec_get(&end, TIME_UTC);

        avgComp = (double)compareCount / total;
        avgTime = elapsedNs(start, end) / total;
        printf("%-21s %-18.2f %.2f\n", names[method], avgComp, avgTime);
    }

    printf("\n");
}

void runExperiment1Detail(Student* arr, int n, int* keys, int keyCount)
{
    int pos;
    int matches;
    long long dupComp;
    long long binaryLocate;
    long long interpLocate;
    int k;

    printf("[Experiment 1 Detail]\n");
    printf("Key    Result    Matches  Dup.Comp  Binary.Locate  Interp.Locate\n");
    printf("--------------------------------------------------------------\n");

    for (k = 0; k < keyCount; k++) {
        compareCount = 0;
        pos = binaryFind(arr, n, keys[k]);
        binaryLocate = compareCount;

        matches = 0;
        dupComp = 0;
        if (pos != -1) {
            compareCount = 0;
            matches = countEqual(arr, n, keys[k], pos);
            dupComp = compareCount;
        }

        compareCount = 0;
        interpolationFind(arr, n, keys[k]);
        interpLocate = compareCount;

        printf("%-6d %-9s %-8d %-9lld %-14lld %lld\n",
            keys[k], matches > 0 ? "Found" : "NotFound", matches,
            dupComp, binaryLocate, interpLocate);
    }

    printf("\n");
}

int runExperiment2(Student* arr, int n, int* keys, int keyCount,
    int* mList, int mCount, IndexEntry* index, int* blocks, IndexResult* results)
{
    struct timespec start, end;
    long long total = (long long)EXP2_REPEAT * keyCount;
    long long indexComp;
    long long blockComp;
    int bestIndex = 0;
    int m;
    int i;
    int r;
    int k;

    for (i = 0; i < mCount; i++) {
        m = mList[i];

        timespec_get(&start, TIME_UTC);
        for (r = 0; r < BUILD_REPEAT; r++) {
            buildIndex(arr, n, index, m);
        }
        timespec_get(&end, TIME_UTC);
        results[i].buildTime = elapsedNs(start, end) / BUILD_REPEAT;

        indexComp = 0;
        blockComp = 0;
        for (k = 0; k < keyCount; k++) {
            compareCount = 0;
            blocks[k] = findBlock(index, m, keys[k]);
            indexComp += compareCount;
            if (blocks[k] != -1) {
                compareCount = 0;
                scanBlock(arr, n, index, blocks[k], keys[k]);
                blockComp += compareCount;
            }
        }

        for (k = 0; k < keyCount; k++) {
            sink += findBlock(index, m, keys[k]);
        }
        timespec_get(&start, TIME_UTC);
        for (r = 0; r < EXP2_REPEAT; r++) {
            for (k = 0; k < keyCount; k++) {
                sink += findBlock(index, m, keys[k]);
            }
        }
        timespec_get(&end, TIME_UTC);
        results[i].indexTime = elapsedNs(start, end) / total;

        for (k = 0; k < keyCount; k++) {
            if (blocks[k] != -1) {
                sink += scanBlock(arr, n, index, blocks[k], keys[k]);
            }
        }
        timespec_get(&start, TIME_UTC);
        for (r = 0; r < EXP2_REPEAT; r++) {
            for (k = 0; k < keyCount; k++) {
                if (blocks[k] != -1) {
                    sink += scanBlock(arr, n, index, blocks[k], keys[k]);
                }
            }
        }
        timespec_get(&end, TIME_UTC);
        results[i].blockTime = elapsedNs(start, end) / total;

        results[i].m = m;
        results[i].indexComp = (double)indexComp / keyCount;
        results[i].blockComp = (double)blockComp / keyCount;

        if (results[i].indexComp + results[i].blockComp
            < results[bestIndex].indexComp + results[bestIndex].blockComp) {
            bestIndex = i;
        }
    }

    return bestIndex;
}

void printExperiment2(IndexResult* results, int mCount, int bestIndex)
{
    int i;

    printf("[Experiment 2]\n");
    printf("Index Size (m)    Avg.Comparisons    Avg.Time(ns)\n");
    printf("------------------------------------------------\n");

    for (i = 0; i < mCount; i++) {
        printf("%-17d %-18.2f %.2f\n", results[i].m,
            results[i].indexComp + results[i].blockComp,
            results[i].indexTime + results[i].blockTime);
    }

    printf("\nBest Index Size : %d\n\n", results[bestIndex].m);
}

void printExperiment2Detail(IndexResult* results, int mCount)
{
    int i;

    printf("[Experiment 2 Detail]\n");
    printf("m      Index.Comp    Block.Comp    Index.Time(ns)    Block.Time(ns)    Build.Time(ns)\n");
    printf("----------------------------------------------------------------------------------\n");

    for (i = 0; i < mCount; i++) {
        printf("%-6d %-13.2f %-13.2f %-17.2f %-17.2f %.2f\n", results[i].m,
            results[i].indexComp, results[i].blockComp,
            results[i].indexTime, results[i].blockTime, results[i].buildTime);
    }
}

int main(void)
{
    int successKeys[] = { 5, 20, 40, 60, 80, 100, 120, 140, 153, 170, 190, 210, 230, 250, 270, 295 };
    int failKeys[] = { 1, 6, 10, 292, 294, 300 };
    int mList[] = { 5, 10, 20, 50, 100, 150, 200, 300, 500, 1000 };
    int successCount = sizeof(successKeys) / sizeof(successKeys[0]);
    int failCount = sizeof(failKeys) / sizeof(failKeys[0]);
    int mCount = sizeof(mList) / sizeof(mList[0]);
    int keyCount = successCount + failCount;
    int keys[sizeof(successKeys) / sizeof(successKeys[0]) + sizeof(failKeys) / sizeof(failKeys[0])];
    IndexResult results[MAX_RESULTS];
    Student* students = NULL;
    IndexEntry* index;
    int* blocks;
    int bestIndex;
    int n;
    int i;

    n = readStudents(&students);
    if (n <= 0) {
        printf("Failed to read %s\n", CSV_FILE);
        return 1;
    }

    index = (IndexEntry*)malloc(sizeof(IndexEntry) * mList[mCount - 1]);
    blocks = (int*)malloc(sizeof(int) * keyCount);
    if (index == NULL || blocks == NULL) {
        printf("Memory allocation failed\n");
        return 1;
    }

    quickSort(students, 0, n - 1);

    for (i = 0; i < successCount; i++) {
        keys[i] = successKeys[i];
    }
    for (i = 0; i < failCount; i++) {
        keys[successCount + i] = failKeys[i];
    }

    runExperiment1(students, n, keys, keyCount);
    bestIndex = runExperiment2(students, n, keys, keyCount, mList, mCount, index, blocks, results);
    printExperiment2(results, mCount, bestIndex);
    runExperiment1Detail(students, n, keys, keyCount);
    printExperiment2Detail(results, mCount);

    free(students);
    free(index);
    free(blocks);

    return 0;
}