#include "benchmark.component.h"

#include <chrono>
#include <cstdio>

#include "binarySearch.component.h"
#include "seedLoader.component.h"

static const unsigned int kSeed = 20261216;
static const int kQueryCount = 100000;
static const int kWarmUps = 3;

typedef int (*SearchFunction)(SequenceRecord[], int, int);

static unsigned int rngState = kSeed;

static unsigned int nextRandom() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

static int randomBelow(int bound) {
    return (int)(nextRandom() % (unsigned int)bound);
}

static void shuffleInts(int items[], int n) {
    for (int i = n; i > 1; i--) {
        int j = randomBelow(i);
        int tmp = items[i - 1];
        items[i - 1] = items[j];
        items[j] = tmp;
    }
}

static bool isPresent(bool present[], int maxLength, int length) {
    return length >= 0 && length <= maxLength && present[length];
}

static int makeQueries(SequenceRecord subset[], int m, int queries[]) {
    int maxLength = subset[m - 1].length;
    bool* present = new bool[maxLength + 1];
    for (int i = 0; i <= maxLength; i++) present[i] = false;
    for (int i = 0; i < m; i++) present[subset[i].length] = true;

    for (int i = 0; i < kQueryCount; i++) {
        int length = subset[randomBelow(m)].length;
        if (i % 2 == 1) {
            bool upward = (nextRandom() % 2 == 0);
            while (isPresent(present, maxLength, length)) {
                if (upward) {
                    length++;
                } else if (length > 1) {
                    length--;
                } else {
                    length = maxLength + 1;
                }
            }
        }
        queries[i] = length;
    }
    shuffleInts(queries, kQueryCount);

    int hits = 0;
    for (int i = 0; i < kQueryCount; i++) {
        if (isPresent(present, maxLength, queries[i])) hits++;
    }
    delete[] present;
    return hits;
}

static long long timeBatch(SearchFunction search, SequenceRecord subset[], int m,
                           int queries[], unsigned long long& checksum) {
    unsigned long long sum = 0;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    for (int i = 0; i < kQueryCount; i++) {
        sum += search(subset, m, queries[i]);
    }
    std::chrono::steady_clock::time_point stop = std::chrono::steady_clock::now();
    checksum = sum;
    return std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
}

static double median(double values[], int n) {
    for (int i = 1; i < n; i++) {
        double key = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > key) {
            values[j + 1] = values[j];
            j--;
        }
        values[j + 1] = key;
    }
    return n % 2 == 1 ? values[n / 2] : (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

static int inputSizes(int available, int sizes[]) {
    int fixed[] = {1, 10, 20, 50, 100, 200, 500, 1000, 2000, 4000};
    int count = 0;
    for (int i = 0; i < 10; i++) {
        if (fixed[i] < available) sizes[count++] = fixed[i];
    }
    sizes[count++] = available;
    return count;
}

static bool benchmarkOneSize(SequenceRecord subset[], int m, int queries[],
                             BenchmarkResult& result, char* error, int errorSize) {
    int hits = makeQueries(subset, m, queries);

    unsigned long long expected = 0;
    for (int i = 0; i < kQueryCount; i++) {
        int a = binarySearchIterative(subset, m, queries[i]);
        if (a != binarySearchRecursive(subset, m, queries[i])) {
            snprintf(error, errorSize, "Iterative and recursive results differ.");
            return false;
        }
        expected += a;
    }

    unsigned long long checksum = 0;
    for (int w = 0; w < kWarmUps; w++) {
        timeBatch(binarySearchIterative, subset, m, queries, checksum);
        timeBatch(binarySearchRecursive, subset, m, queries, checksum);
    }

    double iterativeTimes[kTrialsPerSize];
    double recursiveTimes[kTrialsPerSize];
    for (int trial = 1; trial <= kTrialsPerSize; trial++) {
        for (int turn = 0; turn < 2; turn++) {
            bool iterative = ((trial % 2 == 1) == (turn == 0));
            long long ns = timeBatch(iterative ? binarySearchIterative : binarySearchRecursive,
                                     subset, m, queries, checksum);
            if (checksum != expected) {
                snprintf(error, errorSize, "Checksum mismatch during timing.");
                return false;
            }
            double perQuery = (double)ns / kQueryCount;
            if (iterative) iterativeTimes[trial - 1] = perQuery;
            else           recursiveTimes[trial - 1] = perQuery;

            TrialResult& t = result.trials[result.trialCount++];
            t.inputSize = m;
            t.algorithm = iterative ? "iterative" : "recursive";
            t.trial = trial;
            t.queryCount = kQueryCount;
            t.successfulQueries = hits;
            t.unsuccessfulQueries = kQueryCount - hits;
            t.totalNanoseconds = ns;
            t.nanosecondsPerQuery = perQuery;
            t.checksum = checksum;
        }
    }

    SummaryRow& row = result.summary[result.summaryCount++];
    row.inputSize = m;
    row.iterativeMedianNs = median(iterativeTimes, kTrialsPerSize);
    row.recursiveMedianNs = median(recursiveTimes, kTrialsPerSize);
    printf("  finished n = %d\n", m);   // outside the timed section
    return true;
}

bool runBenchmark(SequenceRecord records[], int n, BenchmarkResult& result,
                  char* error, int errorSize) {
    result.trialCount = 0;
    result.summaryCount = 0;
    if (n <= 0) {
        snprintf(error, errorSize, "No records loaded.");
        return false;
    }

    int maxId = 0;
    for (int i = 0; i < n; i++) {
        if (records[i].id > maxId) maxId = records[i].id;
    }
    int* indexOfId = new int[maxId + 1];
    for (int id = 0; id <= maxId; id++) indexOfId[id] = -1;
    for (int i = 0; i < n; i++) indexOfId[records[i].id] = i;

    int* order = new int[n];
    int found = 0;
    for (int id = 0; id <= maxId; id++) {
        if (indexOfId[id] >= 0) order[found++] = indexOfId[id];
    }
    delete[] indexOfId;
    if (found != n) {
        delete[] order;
        snprintf(error, errorSize, "Record ids must be unique.");
        return false;
    }

    rngState = kSeed;
    shuffleInts(order, n);

    SequenceRecord* subset = new SequenceRecord[n];
    int* queries = new int[kQueryCount];
    int sizes[kMaxInputSizes];
    int sizeCount = inputSizes(n, sizes);

    bool ok = true;
    for (int s = 0; s < sizeCount && ok; s++) {
        int m = sizes[s];
        for (int i = 0; i < m; i++) subset[i] = records[order[i]];
        sortByLength(subset, m);
        ok = benchmarkOneSize(subset, m, queries, result, error, errorSize);
    }

    delete[] queries;
    delete[] subset;
    delete[] order;
    return ok;
}

bool exportBenchmark(BenchmarkResult& result, const char* folder,
                     char* error, int errorSize) {
    if (result.summaryCount == 0) {
        snprintf(error, errorSize, "There are no benchmark results yet. Run the benchmark first.");
        return false;
    }
    char summaryPath[512];
    char rawPath[512];
    snprintf(summaryPath, sizeof(summaryPath), "%s/benchmark_results.csv", folder);
    snprintf(rawPath, sizeof(rawPath), "%s/benchmark_raw.csv", folder);

    FILE* summary = fopen(summaryPath, "w");
    FILE* raw = fopen(rawPath, "w");
    if (!summary || !raw) {
        if (summary) fclose(summary);
        if (raw) fclose(raw);
        snprintf(error, errorSize, "Cannot write into folder '%s'. Does it exist?", folder);
        return false;
    }

    fprintf(summary, "input_size,iterative_median_ns,recursive_median_ns\n");
    for (int i = 0; i < result.summaryCount; i++) {
        SummaryRow& row = result.summary[i];
        fprintf(summary, "%d,%.3f,%.3f\n", row.inputSize, row.iterativeMedianNs,
                row.recursiveMedianNs);
    }

    fprintf(raw, "input_size,algorithm,trial,query_count,successful_queries,"
                 "unsuccessful_queries,total_ns,ns_per_query,checksum\n");
    for (int i = 0; i < result.trialCount; i++) {
        TrialResult& t = result.trials[i];
        fprintf(raw, "%d,%s,%d,%d,%d,%d,%lld,%.3f,%llu\n", t.inputSize, t.algorithm,
                t.trial, t.queryCount, t.successfulQueries, t.unsuccessfulQueries,
                t.totalNanoseconds, t.nanosecondsPerQuery, t.checksum);
    }

    bool failed = ferror(summary) || ferror(raw);
    failed = (fclose(summary) != 0) || failed;
    failed = (fclose(raw) != 0) || failed;
    if (failed) {
        snprintf(error, errorSize, "Writing the CSV files failed.");
        return false;
    }
    return true;
}