#include "benchmark.component.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <unordered_set>

#include "binarySearch.components.h"
#include "seedLoader.component.h"

namespace {

const std::uint32_t kSeed = 20261216;     // same seed -> same subsets and queries
const std::size_t kQueryCount = 100000;   // searches in one timed batch
const int kTrials = 31;                   // odd, so the median is a real trial
const int kWarmUps = 3;                   // untimed batches before measuring

using SearchFunction = std::size_t (*)(const std::vector<SequenceRecord>&, std::size_t);

// A number in [0, bound). std::shuffle and std::uniform_int_distribution differ
// between compilers, so we use the generator directly to stay reproducible.
std::size_t randomBelow(std::mt19937& rng, std::size_t bound) {
    return static_cast<std::size_t>(rng() % bound);
}

// Fisher-Yates shuffle.
template <typename T>
void shuffleItems(std::vector<T>& items, std::mt19937& rng) {
    for (std::size_t i = items.size(); i > 1; --i) {
        std::swap(items[i - 1], items[randomBelow(rng, i)]);
    }
}

// Half of the queries are lengths that exist in the subset, half are lengths
// that do not. Both kinds are spread like the data itself.
std::vector<std::size_t> makeQueries(const std::vector<SequenceRecord>& subset,
                                     std::mt19937& rng) {
    std::unordered_set<std::size_t> present;
    for (const SequenceRecord& r : subset) {
        present.insert(r.length);
    }

    std::vector<std::size_t> queries;
    queries.reserve(kQueryCount);
    for (std::size_t i = 0; i < kQueryCount; ++i) {
        std::size_t length = subset[randomBelow(rng, subset.size())].length;
        if (i % 2 == 1) {
            // Unsuccessful query: step away until the length is not in the subset.
            const bool upward = (rng() % 2 == 0);
            while (present.count(length) != 0) {
                if (upward) {
                    ++length;
                } else if (length > 1) {
                    --length;
                } else {
                    length = subset.back().length + 1;  // nothing free below
                }
            }
        }
        queries.push_back(length);
    }
    shuffleItems(queries, rng);  // no predictable hit/miss pattern
    return queries;
}

// Runs every query once. Only this loop is timed.
std::int64_t timeBatch(SearchFunction search,
                       const std::vector<SequenceRecord>& subset,
                       const std::vector<std::size_t>& queries,
                       std::uint64_t& checksum) {
    std::uint64_t sum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t target : queries) {
        sum += search(subset, target);
    }
    const auto stop = std::chrono::steady_clock::now();
    checksum = sum;  // using the results stops the compiler removing the searches
    return std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
}

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const std::size_t n = values.size();
    return n % 2 == 1 ? values[n / 2] : (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

std::vector<std::size_t> inputSizes(std::size_t available) {
    std::vector<std::size_t> sizes;
    for (std::size_t n : {1, 10, 20, 50, 100, 200, 500, 1000, 2000, 4000}) {
        if (n < available) {
            sizes.push_back(n);
        }
    }
    sizes.push_back(available);  // the full dataset
    return sizes;
}

}  // namespace

bool runBenchmark(const std::vector<SequenceRecord>& records,
                  BenchmarkResult& result, std::string& error) {
    result = BenchmarkResult();
    if (records.empty()) {
        error = "No records loaded.";
        return false;
    }

    // One fixed-seed order of the dataset. The subset of size n is its first n
    // entries, so each size is a random sample that contains the smaller ones.
    std::mt19937 rng(kSeed);
    std::vector<std::size_t> order(records.size());
    for (std::size_t i = 0; i < order.size(); ++i) {
        order[i] = i;
    }
    // Sort by id first so the result does not depend on the current order.
    std::vector<const SequenceRecord*> byId;
    for (const SequenceRecord& r : records) {
        byId.push_back(&r);
    }
    std::sort(byId.begin(), byId.end(),
              [](const SequenceRecord* a, const SequenceRecord* b) { return a->id < b->id; });
    shuffleItems(order, rng);

    for (std::size_t n : inputSizes(records.size())) {
        // Everything here happens before timing: build, sort, make queries.
        std::vector<SequenceRecord> subset;
        subset.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            subset.push_back(*byId[order[i]]);
        }
        sortByLength(subset);
        const std::vector<std::size_t> queries = makeQueries(subset, rng);

        std::unordered_set<std::size_t> present;
        for (const SequenceRecord& r : subset) {
            present.insert(r.length);
        }
        std::size_t hits = 0;
        for (std::size_t q : queries) {
            hits += present.count(q);
        }

        // Both versions must return the same index for every query.
        std::uint64_t expected = 0;
        for (std::size_t q : queries) {
            const std::size_t a = lowerBoundIterative(subset, q);
            if (a != lowerBoundRecursive(subset, q)) {
                error = "Iterative and recursive results differ.";
                return false;
            }
            expected += a;
        }

        std::uint64_t checksum = 0;
        for (int w = 0; w < kWarmUps; ++w) {
            timeBatch(lowerBoundIterative, subset, queries, checksum);
            timeBatch(lowerBoundRecursive, subset, queries, checksum);
        }

        std::vector<double> iterativeTimes;
        std::vector<double> recursiveTimes;
        for (int trial = 1; trial <= kTrials; ++trial) {
            for (int turn = 0; turn < 2; ++turn) {
                // Odd trials run iterative first, even trials recursive first.
                const bool iterative = ((trial % 2 == 1) == (turn == 0));
                const std::int64_t ns = timeBatch(
                    iterative ? lowerBoundIterative : lowerBoundRecursive,
                    subset, queries, checksum);
                if (checksum != expected) {
                    error = "Checksum mismatch during timing.";
                    return false;
                }
                const double perQuery = static_cast<double>(ns) / kQueryCount;
                (iterative ? iterativeTimes : recursiveTimes).push_back(perQuery);
                result.trials.push_back({n, iterative ? "iterative" : "recursive", trial,
                                         kQueryCount, hits, kQueryCount - hits,
                                         ns, perQuery, checksum});
            }
        }
        result.summary.push_back({n, median(iterativeTimes), median(recursiveTimes)});
        std::cout << "  finished n = " << n << '\n';  // outside the timed section
    }
    return true;
}

bool exportBenchmark(const BenchmarkResult& result, const std::string& folder,
                     std::string& error) {
    if (result.summary.empty()) {
        error = "There are no benchmark results yet. Run the benchmark first.";
        return false;
    }
    std::ofstream summary(folder + "/benchmark_results.csv");
    std::ofstream raw(folder + "/benchmark_raw.csv");
    if (!summary || !raw) {
        error = "Cannot write into folder '" + folder + "'. Does it exist?";
        return false;
    }

    summary << "input_size,iterative_median_ns,recursive_median_ns\n"
            << std::fixed << std::setprecision(3);
    for (const SummaryRow& row : result.summary) {
        summary << row.inputSize << ',' << row.iterativeMedianNs << ','
                << row.recursiveMedianNs << '\n';
    }

    raw << "input_size,algorithm,trial,query_count,successful_queries,"
           "unsuccessful_queries,total_ns,ns_per_query,checksum\n"
        << std::fixed << std::setprecision(3);
    for (const TrialResult& t : result.trials) {
        raw << t.inputSize << ',' << t.algorithm << ',' << t.trial << ','
            << t.queryCount << ',' << t.successfulQueries << ','
            << t.unsuccessfulQueries << ',' << t.totalNanoseconds << ','
            << t.nanosecondsPerQuery << ',' << t.checksum << '\n';
    }

    summary.flush();
    raw.flush();
    if (!summary || !raw) {
        error = "Writing the CSV files failed.";
        return false;
    }
    return true;
}
