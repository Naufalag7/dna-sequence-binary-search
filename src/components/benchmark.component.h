#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "sequenceRecord.component.h"

struct TrialResult {
    std::size_t inputSize;
    std::string algorithm;  // "iterative" or "recursive"
    int trial;
    std::size_t queryCount;
    std::size_t successfulQueries;
    std::size_t unsuccessfulQueries;
    std::int64_t totalNanoseconds;
    double nanosecondsPerQuery;
    std::uint64_t checksum;
};

struct SummaryRow {
    std::size_t inputSize;
    double iterativeMedianNs;
    double recursiveMedianNs;
};

struct BenchmarkResult {
    std::vector<TrialResult> trials;
    std::vector<SummaryRow> summary;
};

// Runs the experiment on fixed-seed subsets of `records`.
// Returns false (with a message) if there is no data or the two versions disagree.
bool runBenchmark(const std::vector<SequenceRecord>& records,
                  BenchmarkResult& result, std::string& error);

// Writes benchmark_results.csv (medians) and benchmark_raw.csv (every trial).
bool exportBenchmark(const BenchmarkResult& result, const std::string& folder,
                     std::string& error);

#endif
