// Binary search on DNA sequence records by sequence length (menu application).
#include <cstdio>
#include <cstring>

#include "benchmark.component.h"
#include "binarySearch.component.h"
#include "seedLoader.component.h"

static const int kPreviewRows = 10;
static const int kPreviewLetters = 40;
static const int kMaxClassKinds = 32;
static const char* kSpecies[3] = {"human", "chimpanzee", "dog"};
static const char* kDefaultFolder = "src/seeders/data";

static bool ask(const char* prompt, char* answer, int size) {
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(answer, size, stdin)) {
        return false;
    }
    int len = (int)strlen(answer);
    if (len == size - 1 && answer[len - 1] != '\n') {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
    while (len > 0 && (answer[len - 1] == '\n' || answer[len - 1] == '\r')) {
        answer[--len] = '\0';
    }
    return true;
}

static void printSkipped(const char* reason, int count) {
    if (count > 0) {
        printf("    skipped %d row(s): %s\n", count, reason);
    }
}

static bool loadDatasets(const char* folder, SequenceRecord*& records, int& count) {
    freeRecords(records, count);
    delete[] records;
    records = 0;
    count = 0;

    char paths[3][512];
    int capacity = 0;
    for (int i = 0; i < 3; i++) {
        snprintf(paths[i], sizeof(paths[i]), "%s/%s.seeder.txt", folder, kSpecies[i]);
        int lines = countDataLines(paths[i]);
        if (lines > 0) capacity += lines;
    }
    records = new SequenceRecord[capacity > 0 ? capacity : 1];

    for (int i = 0; i < 3; i++) {
        LoadReport report = loadFile(paths[i], kSpecies[i], records, count, capacity);
        if (!report.opened) {
            printf("  WARNING: cannot open %s\n", paths[i]);
        } else if (!report.headerOk) {
            printf("  WARNING: %s does not start with the header \"sequence<TAB>class\"\n", paths[i]);
        } else {
            printf("  %s: %d records loaded\n", paths[i], report.loaded);
            printSkipped("blank line", report.skippedBlank);
            printSkipped("no tab separator", report.skippedNoTab);
            printSkipped("too many columns", report.skippedTooManyColumns);
            printSkipped("empty sequence", report.skippedEmptySequence);
            printSkipped("invalid nucleotide letter", report.skippedInvalidLetter);
            printSkipped("invalid class label", report.skippedInvalidClass);
            printSkipped("line too long", report.skippedTooLong);
            printSkipped("no space left in the records array", report.skippedNoSpace);
            if (report.readError) {
                printf("    file read error (file only partly loaded)\n");
            }
        }
    }
    if (count == 0) {
        printf("No records were loaded. See %s/README.md.\n", folder);
        delete[] records;
        records = 0;
        return false;
    }
    sortByLength(records, count);   // binary search needs sorted data
    printf("Total: %d records, sorted by length.\n", count);
    return true;
}

static void showStatistics(SequenceRecord records[], int n) {
    int speciesCount[3] = {0, 0, 0};
    int classValues[kMaxClassKinds];
    int classCounts[kMaxClassKinds];
    int classKinds = 0;
    int otherClassRecords = 0;
    long long totalLength = 0;
    int distinctLengths = 0;

    for (int i = 0; i < n; i++) {
        for (int s = 0; s < 3; s++) {
            if (strcmp(records[i].species, kSpecies[s]) == 0) speciesCount[s]++;
        }
        int k = 0;
        while (k < classKinds && classValues[k] != records[i].classLabel) k++;
        if (k < classKinds) {
            classCounts[k]++;
        } else if (classKinds < kMaxClassKinds) {
            classValues[classKinds] = records[i].classLabel;
            classCounts[classKinds] = 1;
            classKinds++;
        } else {
            otherClassRecords++;
        }
        totalLength += records[i].length;
        if (i == 0 || records[i].length != records[i - 1].length) distinctLengths++;
    }

    for (int i = 1; i < classKinds; i++) {
        int v = classValues[i], c = classCounts[i];
        int j = i - 1;
        while (j >= 0 && classValues[j] > v) {
            classValues[j + 1] = classValues[j];
            classCounts[j + 1] = classCounts[j];
            j--;
        }
        classValues[j + 1] = v;
        classCounts[j + 1] = c;
    }

    double medianLength = (n % 2 == 1)
        ? (double)records[n / 2].length
        : (records[n / 2 - 1].length + records[n / 2].length) / 2.0;

    printf("Records          : %d\n", n);
    for (int s = 0; s < 3; s++) {
        printf("  %-15s: %d\n", kSpecies[s], speciesCount[s]);
    }
    printf("Shortest length  : %d\n", records[0].length);
    printf("Longest length   : %d\n", records[n - 1].length);
    printf("Median length    : %g\n", medianLength);
    printf("Mean length      : %.1f\n", (double)totalLength / n);
    printf("Distinct lengths : %d\n", distinctLengths);
    printf("Records per class label:\n");
    for (int k = 0; k < classKinds; k++) {
        printf("  class %d: %d\n", classValues[k], classCounts[k]);
    }
    if (otherClassRecords > 0) {
        printf("  other classes: %d\n", otherClassRecords);
    }
}

static void printRecords(SequenceRecord records[], int first, int count) {
    printf("%-8s%-13s%-9s%-7s%s\n", "ID", "Species", "Length", "Class", "Sequence");
    for (int i = first; i < first + count; i++) {
        SequenceRecord& r = records[i];
        int shown = r.length < kPreviewLetters ? r.length : kPreviewLetters;
        printf("%-8d%-13s%-9d%-7d%.*s%s\n", r.id, r.species, r.length, r.classLabel,
               shown, r.sequence, r.length > kPreviewLetters ? "..." : "");
    }
}

struct LastSearch {
    int first = 0;
    int count = 0;
};

static void search(SequenceRecord records[], int n, bool recursive, LastSearch& last) {
    char text[64];
    if (!ask("Target sequence length: ", text, sizeof(text))) {
        return;
    }
    int target = 0;
    if (!parsePositiveNumber(text, target)) {
        printf("Please type a positive whole number, for example 500.\n");
        return;
    }
    int index = recursive ? binarySearchRecursive(records, n, target)
                          : binarySearchIterative(records, n, target);
    last.first = index;
    last.count = countMatches(records, n, index, target);

    printf("%s binary search: lower-bound index = %d\n",
           recursive ? "Recursive" : "Iterative", index);
    if (last.count == 0) {
        printf("No record has length %d.\n", target);
        return;
    }
    printf("Found %d record(s) with length %d.\n", last.count, target);
    printRecords(records, last.first, last.count < kPreviewRows ? last.count : kPreviewRows);
    if (last.count > kPreviewRows) {
        printf("(first %d shown; option 5 lists all)\n", kPreviewRows);
    }
}

static void showMatches(SequenceRecord records[], LastSearch& last) {
    if (last.count == 0) {
        printf("Nothing to show. Run a successful search first (option 3 or 4).\n");
        return;
    }
    printRecords(records, last.first, last.count);
    char text[64];
    if (!ask("Record ID to see its full sequence (Enter to go back): ", text, sizeof(text)) ||
        text[0] == '\0') {
        return;
    }
    int id = 0;
    if (parsePositiveNumber(text, id)) {
        for (int i = last.first; i < last.first + last.count; i++) {
            if (records[i].id == id) {
                printf("%s\n", records[i].sequence);
                return;
            }
        }
    }
    printf("That ID is not in the list.\n");
}

static bool benchmarkAndReport(SequenceRecord records[], int n, BenchmarkResult& result) {
    printf("Running the benchmark, please close other programs...\n");
    char error[256];
    if (!runBenchmark(records, n, result, error, sizeof(error))) {
        printf("%s\n", error);
        return false;
    }
    printf("%10s%18s%18s\n", "n", "iterative (ns)", "recursive (ns)");
    for (int i = 0; i < result.summaryCount; i++) {
        SummaryRow& row = result.summary[i];
        printf("%10d%18.2f%18.2f\n", row.inputSize, row.iterativeMedianNs, row.recursiveMedianNs);
    }
    return true;
}

static bool exportTo(BenchmarkResult& result, const char* folder) {
    char error[256];
    if (!exportBenchmark(result, folder, error, sizeof(error))) {
        printf("%s\n", error);
        return false;
    }
    printf("Saved benchmark_results.csv and benchmark_raw.csv in %s\n", folder);
    return true;
}

int main(int argc, char* argv[]) {
    SequenceRecord* records = 0;
    int count = 0;
    static BenchmarkResult result;

    if (argc > 1) {
        if (strcmp(argv[1], "--benchmark") != 0) {
            printf("Usage: %s [--benchmark [data_folder] [out_folder]]\n", argv[0]);
            return 1;
        }
        bool ok = loadDatasets(argc > 2 ? argv[2] : kDefaultFolder, records, count) &&
                  benchmarkAndReport(records, count, result) &&
                  exportTo(result, argc > 3 ? argv[3] : "results");
        freeRecords(records, count);
        delete[] records;
        return ok ? 0 : 1;
    }

    LastSearch last;
    char choice[64];
    while (true) {
        printf("\n=== DNA Sequence Length Search ===\n"
               "1. Load DNA datasets\n"
               "2. Display dataset statistics\n"
               "3. Search using Iterative Binary Search\n"
               "4. Search using Recursive Binary Search\n"
               "5. Display matching DNA records\n"
               "6. Run performance benchmarks\n"
               "7. Export benchmark results to CSV\n"
               "8. Exit\n");
        if (!ask("Choose 1-8: ", choice, sizeof(choice))) {
            break;
        }
        int option = 0;
        if (!parsePositiveNumber(choice, option) || option > 8) {
            printf("Invalid choice. Type a number from 1 to 8.\n");
            continue;
        }
        if (option == 8) {
            break;
        }
        if (option == 1) {
            char folder[256];
            char prompt[300];
            snprintf(prompt, sizeof(prompt), "Data folder (Enter for \"%s\"): ", kDefaultFolder);
            if (!ask(prompt, folder, sizeof(folder))) {
                break;
            }
            loadDatasets(folder[0] == '\0' ? kDefaultFolder : folder, records, count);
            last = LastSearch();
            result.trialCount = 0;
            result.summaryCount = 0;
        } else if (option == 7) {
            exportTo(result, "results");
        } else if (count == 0) {
            printf("Load the datasets first (option 1).\n");
        } else if (option == 2) {
            showStatistics(records, count);
        } else if (option == 3 || option == 4) {
            search(records, count, option == 4, last);
        } else if (option == 5) {
            showMatches(records, last);
        } else if (option == 6) {
            benchmarkAndReport(records, count, result);
        }
    }
    printf("Goodbye.\n");
    freeRecords(records, count);
    delete[] records;
    return 0;
}