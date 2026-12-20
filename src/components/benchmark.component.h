#ifndef BENCHMARK_COMPONENT_H
#define BENCHMARK_COMPONENT_H

#include "sequenceRecord.component.h"

const int kMaxInputSizes = 16;
const int kTrialsPerSize = 31;

struct TrialResult {
    int inputSize;
    const char* algorithm;
    int trial;
    int queryCount;
    int successfulQueries;
    int unsuccessfulQueries;
    long long totalNanoseconds;
    double nanosecondsPerQuery;
    unsigned long long checksum;
};

struct SummaryRow {
    int inputSize;
    double iterativeMedianNs;
    double recursiveMedianNs;
};

struct BenchmarkResult {
    TrialResult trials[kMaxInputSizes * kTrialsPerSize * 2];
    int trialCount = 0;
    SummaryRow summary[kMaxInputSizes];
    int summaryCount = 0;
};

bool runBenchmark(SequenceRecord records[], int n, BenchmarkResult& result,
                  char* error, int errorSize);
bool exportBenchmark(BenchmarkResult& result, const char* folder,
                     char* error, int errorSize);

#endif