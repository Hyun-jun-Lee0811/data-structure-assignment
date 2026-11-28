#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 32
#define LINE_LEN 256
#define CSV_FILE "dataset_id_ascending.csv"

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total;
} Student;

long long compareCount = 0;

int compareName(const char* a, const char* b)
{
    compareCount++;
    return strcmp(a, b);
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
    char pivot[NAME_LEN];

    if (left >= right) {
        return;
    }

    strcpy(pivot, arr[(left + right) / 2].name);

    while (i <= j) {
        while (compareName(arr[i].name, pivot) < 0) {
            i++;
        }
        while (compareName(arr[j].name, pivot) > 0) {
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

int sequentialSearch(Student* arr, int n, const char* name, int* matches)
{
    int count = 0;
    int i;

    for (i = 0; i < n; i++) {
        if (compareName(name, arr[i].name) == 0) {
            matches[count] = i;
            count++;
        }
    }

    return count;
}

int binarySearch(Student* arr, int n, const char* name, int* matches)
{
    int low = 0;
    int high = n - 1;
    int mid;
    int cmp;
    int found = -1;
    int start;
    int end;
    int count = 0;
    int i;

    while (low <= high) {
        mid = (low + high) / 2;
        cmp = compareName(name, arr[mid].name);
        if (cmp == 0) {
            found = mid;
            break;
        }
        else if (cmp < 0) {
            high = mid - 1;
        }
        else {
            low = mid + 1;
        }
    }

    if (found == -1) {
        return 0;
    }

    start = found;
    while (start > 0 && compareName(name, arr[start - 1].name) == 0) {
        start--;
    }

    end = found;
    while (end < n - 1 && compareName(name, arr[end + 1].name) == 0) {
        end++;
    }

    for (i = start; i <= end; i++) {
        matches[count] = i;
        count++;
    }

    return count;
}

void printStudent(Student* s)
{
    printf("ID      : %d\n", s->id);
    printf("Name    : %s\n", s->name);
    printf("Korean  : %d\n", s->korean);
    printf("English : %d\n", s->english);
    printf("Math    : %d\n", s->math);
    printf("Total   : %d\n", s->total);
}

int main(void)
{
    int kList[] = { 10, 50, 100, 200, 500, 1000 };
    int kCount = sizeof(kList) / sizeof(kList[0]);
    int maxK = kList[kCount - 1];
    long long seqTotal[sizeof(kList) / sizeof(kList[0])];
    long long binTotal[sizeof(kList) / sizeof(kList[0])];
    char (*names)[NAME_LEN];
    char searchName[NAME_LEN];
    Student* original = NULL;
    Student* sorted;
    int* matches;
    long long sortCost;
    int n;
    int count;
    int next;
    int i;

    n = readStudents(&original);
    if (n <= 0) {
        printf("Failed to read %s\n", CSV_FILE);
        return 1;
    }

    matches = (int*)malloc(sizeof(int) * n);
    sorted = (Student*)malloc(sizeof(Student) * n);
    names = malloc(sizeof(char[NAME_LEN]) * maxK);
    if (matches == NULL || sorted == NULL || names == NULL) {
        printf("Memory allocation failed\n");
        return 1;
    }

    if (fgets(searchName, sizeof(searchName), stdin) == NULL) {
        return 1;
    }
    searchName[strcspn(searchName, "\r\n")] = '\0';

    count = sequentialSearch(original, n, searchName, matches);
    printf("Search Result\n\n");
    if (count == 0) {
        printf("Not Found\n");
    }
    else {
        for (i = 0; i < count; i++) {
            printStudent(&original[matches[i]]);
            if (i < count - 1) {
                printf("\n");
            }
        }
    }

    srand(1);
    for (i = 0; i < maxK; i++) {
        if (i % 5 == 4) {
            sprintf(names[i], "NoName%d", i);
        }
        else {
            strcpy(names[i], original[rand() % n].name);
        }
    }

    memcpy(sorted, original, sizeof(Student) * n);
    compareCount = 0;
    quickSort(sorted, 0, n - 1);
    sortCost = compareCount;

    compareCount = 0;
    next = 0;
    for (i = 0; i < maxK; i++) {
        sequentialSearch(original, n, names[i], matches);
        if (i + 1 == kList[next]) {
            seqTotal[next] = compareCount;
            next++;
        }
    }

    compareCount = 0;
    next = 0;
    for (i = 0; i < maxK; i++) {
        binarySearch(sorted, n, names[i], matches);
        if (i + 1 == kList[next]) {
            binTotal[next] = sortCost + compareCount;
            next++;
        }
    }

    printf("\nComparison Results\n\n");
    printf("K      Sequential     Quick + Binary\n");
    printf("--------------------------------------\n");
    for (i = 0; i < kCount; i++) {
        printf("%-6d %-14lld %lld\n", kList[i], seqTotal[i], binTotal[i]);
    }

    free(original);
    free(sorted);
    free(matches);
    free(names);

    return 0;
}