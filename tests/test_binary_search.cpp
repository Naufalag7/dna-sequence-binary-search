#include <climits>
#include <cstdio>
#include <cstring>

#include "binarySearch.component.h"
#include "seedLoader.component.h"

static const char* kDataFolder = "src/seeders/data";
static const char* kSpecies[3] = {"human", "chimpanzee", "dog"};

static int failures = 0;
static int checks = 0;

static void check(bool ok, const char* name) {
    checks++;
    if (!ok) {
        failures++;
        printf("FAIL: %s\n", name);
    }
}

static SequenceRecord* fromLengths(const int lengths[], int n) {
    SequenceRecord* out = new SequenceRecord[n > 0 ? n : 1];
    for (int i = 0; i < n; i++) {
        out[i].id = i + 1;
        snprintf(out[i].species, sizeof(out[i].species), "test");
        out[i].sequence = new char[lengths[i] + 1];
        memset(out[i].sequence, 'A', lengths[i]);
        out[i].sequence[lengths[i]] = '\0';
        out[i].length = lengths[i];
        out[i].classLabel = 0;
    }
    return out;
}

static void freeAll(SequenceRecord* records, int n) {
    freeRecords(records, n);
    delete[] records;
}

static void expect(const char* name, const int lengths[], int n,
                   int target, int index, int matches) {
    SequenceRecord* r = fromLengths(lengths, n);
    char label[160];
    snprintf(label, sizeof(label), "%s (iterative index)", name);
    check(binarySearchIterative(r, n, target) == index, label);
    snprintf(label, sizeof(label), "%s (recursive index)", name);
    check(binarySearchRecursive(r, n, target) == index, label);
    snprintf(label, sizeof(label), "%s (match count)", name);
    check(countMatches(r, n, index, target) == matches, label);
    freeAll(r, n);
}

#define EXPECT(name, target, index, matches, ...) \
    { int arr[] = {__VA_ARGS__}; \
      expect(name, arr, (int)(sizeof(arr) / sizeof(arr[0])), target, index, matches); }

static void writeFile(const char* path, const char* text) {
    FILE* f = fopen(path, "wb");
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

static void testLoader() {
    const char* path = "test_rows.tmp";
    writeFile(path,
        "sequence\tclass\r\n"
        "ACGTN\t4\r\n"
        "\n"
        "\t2\n"
        "ACGT\n"
        "AC1T\t3\n"
        "AC\t1\t9\n"
        "acg\t\n"
        "ACG\tx\n"
        "acg\t1\n");

    SequenceRecord records[8];
    int count = 0;
    LoadReport rep = loadFile(path, "test", records, count, 8);
    check(rep.opened && rep.headerOk, "loader opens file");
    check(rep.loaded == 2 && count == 2, "loader keeps 2 valid rows");
    check(count == 2 && strcmp(records[0].sequence, "ACGTN") == 0 && records[0].length == 5 &&
          records[0].classLabel == 4 && records[0].id == 1 &&
          strcmp(records[0].species, "test") == 0, "loader fields");
    check(count == 2 && strcmp(records[1].sequence, "acg") == 0 && records[1].classLabel == 1 &&
          records[1].id == 2, "loader does not modify the sequence");
    check(rep.skippedBlank == 1 && rep.skippedEmptySequence == 1 && rep.skippedNoTab == 1 &&
          rep.skippedInvalidLetter == 1 && rep.skippedTooManyColumns == 1 &&
          rep.skippedInvalidClass == 2, "loader counts each skip reason");

    sortByLength(records, count);
    check(count == 2 && records[0].length == 3 && records[1].length == 5, "sort ascending");
    freeRecords(records, count);

    count = 0;
    SequenceRecord small[1];
    rep = loadFile(path, "test", small, count, 1);
    check(rep.loaded == 1 && rep.skippedNoSpace == 1 && count == 1, "full array is reported");
    freeRecords(small, count);

    writeFile(path, "sequence\tclass\nAC\t1\nGT\t2\nAA\t3");   // last line has no newline
    check(countDataLines(path) == 3, "countDataLines (no final newline)");
    writeFile(path, "sequence\tclass\n");
    check(countDataLines(path) == 0, "countDataLines (header only)");
    check(countDataLines("no_such_file.txt") == -1, "countDataLines (missing file)");

    writeFile(path, "\xEF\xBB\xBF" "sequence\tclass\nACGT\t1\n");
    count = 0;
    rep = loadFile(path, "test", small, count, 1);
    check(rep.headerOk && rep.loaded == 1, "header with byte order mark");
    freeRecords(small, count);

    writeFile(path, "name,dna\nACGT,1\n");
    count = 0;
    rep = loadFile(path, "test", small, count, 1);
    check(rep.opened && !rep.headerOk && count == 0, "wrong format rejected");

    FILE* f = fopen(path, "wb");
    fputs("sequence\tclass\n", f);
    for (int i = 0; i < 100100; i++) fputc('A', f);
    fputs("\t1\nGG\t2\n", f);
    fclose(f);
    count = 0;
    rep = loadFile(path, "test", small, count, 1);
    check(rep.skippedTooLong == 1 && rep.loaded == 1 && count == 1 && small[0].length == 2,
          "too long line skipped, next line loaded");
    freeRecords(small, count);

    remove(path);
    count = 0;
    check(!loadFile("no_such_file.txt", "test", small, count, 1).opened, "missing file reported");
}

static void testSortIsStable() {
    int lengths[] = {5, 3, 5, 3, 4};
    SequenceRecord* r = fromLengths(lengths, 5);
    sortByLength(r, 5);
    int expectedIds[] = {2, 4, 5, 1, 3};
    bool ok = true;
    for (int i = 0; i < 5; i++) ok = ok && r[i].id == expectedIds[i];
    check(ok, "sort keeps equal lengths in original order");
    freeAll(r, 5);
}

static void testInput() {
    int v = 0;
    check(parsePositiveNumber("500", v) && v == 500, "input 500");
    check(parsePositiveNumber("  7 \r", v) && v == 7, "input with spaces");
    check(parsePositiveNumber("2147483647", v) && v == INT_MAX, "input INT_MAX");
    const char* rejected[] = {"", "   ", "0", "-5", "+5", "12a", "1.5", "1 2",
                              "2147483648", "99999999999999999999999"};
    for (int i = 0; i < 10; i++) {
        char label[80];
        snprintf(label, sizeof(label), "reject input '%s'", rejected[i]);
        check(!parsePositiveNumber(rejected[i], v), label);
    }
}

static void testRealDataset() {
    char paths[3][512];
    int capacity = 0;
    for (int i = 0; i < 3; i++) {
        snprintf(paths[i], sizeof(paths[i]), "%s/%s.seeder.txt", kDataFolder, kSpecies[i]);
        int lines = countDataLines(paths[i]);
        if (lines > 0) capacity += lines;
    }
    if (capacity == 0) {
        printf("SKIPPED: real dataset tests (no files in %s)\n", kDataFolder);
        return;
    }
    SequenceRecord* r = new SequenceRecord[capacity];
    int n = 0;
    for (int i = 0; i < 3; i++) loadFile(paths[i], kSpecies[i], r, n, capacity);

    check(n == 6882, "dataset has 6882 records");
    sortByLength(r, n);
    bool sorted = true;
    for (int i = 0; i < n; i++) {
        sorted = sorted && r[i].length == (int)strlen(r[i].sequence) &&
                 (i == 0 || r[i - 1].length <= r[i].length);
    }
    check(sorted, "lengths correct and sorted");

    int truth = 0;
    int wrong = 0;
    int matched = 0;
    for (int target = 0; target <= r[n - 1].length + 2; target++) {
        while (truth < n && r[truth].length < target) truth++;
        if (binarySearchIterative(r, n, target) != truth) wrong++;
        if (binarySearchRecursive(r, n, target) != truth) wrong++;
        matched += countMatches(r, n, truth, target);
    }
    check(wrong == 0, "every target 0..max+2 matches the linear scan");
    check(matched == n, "every record is found through its own length");
    printf("Real dataset: %d records, targets 0..%d checked\n", n, r[n - 1].length + 2);
    freeAll(r, capacity);
}

int main() {
    testRealDataset();
    testLoader();
    testSortIsStable();
    testInput();

    int none[1] = {0};
    expect("empty array", none, 0, 5, 0, 0);
    EXPECT("one record, hit", 5, 0, 1, 5)
    EXPECT("one record, below", 4, 0, 0, 5)
    EXPECT("one record, above", 6, 1, 0, 5)
    EXPECT("first record", 10, 0, 1, 10, 20, 30, 40, 50)
    EXPECT("middle record", 30, 2, 1, 10, 20, 30, 40, 50)
    EXPECT("last record", 50, 4, 1, 10, 20, 30, 40, 50)
    EXPECT("below smallest", 1, 0, 0, 10, 20, 30)
    EXPECT("above largest", 99, 3, 0, 10, 20, 30)
    EXPECT("absent value", 25, 2, 0, 10, 20, 30, 40)
    EXPECT("between two lengths", 15, 1, 0, 10, 20)
    EXPECT("duplicates", 20, 1, 3, 10, 20, 20, 20, 30)
    EXPECT("duplicates at the start", 7, 0, 2, 7, 7, 9)
    EXPECT("duplicates at the end", 9, 1, 2, 7, 9, 9)
    EXPECT("all identical", 8, 0, 6, 8, 8, 8, 8, 8, 8)
    EXPECT("all identical, miss above", 9, 3, 0, 8, 8, 8)

    for (int n = 0; n <= 64; n++) {
        int lengths[64];
        for (int i = 0; i < n; i++) lengths[i] = 2 * (i / 3) + 2;
        SequenceRecord* r = fromLengths(lengths, n);
        for (int target = 0; target <= 50; target++) {
            int truth = 0;
            while (truth < n && lengths[truth] < target) truth++;
            int a = binarySearchIterative(r, n, target);
            int b = binarySearchRecursive(r, n, target);
            char label[80];
            snprintf(label, sizeof(label), "scan n=%d target=%d", n, target);
            check(a == truth && b == truth, label);
            if (failures > 40) {
                printf("too many failures, stopping\n");
                freeAll(r, n);
                return 1;
            }
        }
        freeAll(r, n);
    }

    printf("%d/%d checks passed\n", checks - failures, checks);
    return failures == 0 ? 0 : 1;
}