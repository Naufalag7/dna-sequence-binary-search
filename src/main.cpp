// Binary search on DNA sequence records by sequence length (menu application).
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "benchmark.component.h"
#include "binarySearch.components.h"
#include "seedLoader.component.h"

namespace {

const std::size_t kPreviewRows = 10;     // rows shown right after a search
const std::size_t kPreviewLetters = 40;  // letters of each sequence shown in lists

// Reads one line. Returns false when the input stream is closed.
bool ask(const std::string& prompt, std::string& answer) {
    std::cout << prompt;
    if (!std::getline(std::cin, answer)) {
        return false;
    }
    if (!answer.empty() && answer.back() == '\r') {
        answer.pop_back();
    }
    return true;
}

// Loads the three species files and sorts the records by length.
bool loadDatasets(const std::string& folder, std::vector<SequenceRecord>& records) {
    records.clear();
    for (const std::string species : {"human", "chimpanzee", "dog"}) {
        const std::string path = folder + "/" + species + ".txt";
        const LoadReport report = loadFile(path, species, records);
        if (!report.opened) {
            std::cout << "  WARNING: cannot open " << path << '\n';
        } else if (!report.headerOk) {
            std::cout << "  WARNING: " << path
                      << " does not start with the header \"sequence<TAB>class\"\n";
        } else {
            std::cout << "  " << path << ": " << report.loaded << " records loaded\n";
            for (const auto& item : report.skipped) {
                std::cout << "    skipped " << item.second << " row(s): " << item.first << '\n';
            }
        }
    }
    if (records.empty()) {
        std::cout << "No records were loaded. See data/README.md.\n";
        return false;
    }
    sortByLength(records);  // binary search needs sorted data
    std::cout << "Total: " << records.size() << " records, sorted by length.\n";
    return true;
}

void showStatistics(const std::vector<SequenceRecord>& records) {
    std::map<std::string, std::size_t> perSpecies;
    std::map<std::string, std::size_t> perClass;
    std::size_t totalLength = 0;
    std::size_t distinctLengths = 0;
    for (std::size_t i = 0; i < records.size(); ++i) {
        ++perSpecies[records[i].species];
        ++perClass[records[i].classLabel];
        totalLength += records[i].length;
        if (i == 0 || records[i].length != records[i - 1].length) {
            ++distinctLengths;
        }
    }
    const std::size_t n = records.size();
    const double medianLength =
        n % 2 == 1 ? static_cast<double>(records[n / 2].length)
                   : (records[n / 2 - 1].length + records[n / 2].length) / 2.0;

    std::cout << "Records          : " << n << '\n';
    for (const auto& item : perSpecies) {
        std::cout << "  " << std::left << std::setw(15) << item.first << ": " << item.second << '\n';
    }
    std::cout << "Shortest length  : " << records.front().length << '\n'
              << "Longest length   : " << records.back().length << '\n'
              << "Median length    : " << medianLength << '\n'
              << "Mean length      : " << std::fixed << std::setprecision(1)
              << static_cast<double>(totalLength) / n << std::defaultfloat
              << std::setprecision(6) << '\n'
              << "Distinct lengths : " << distinctLengths << '\n'
              << "Records per class label:\n";
    for (const auto& item : perClass) {
        std::cout << "  class " << item.first << ": " << item.second << '\n';
    }
}

void printRecords(const std::vector<SequenceRecord>& records,
                  std::size_t first, std::size_t count) {
    std::cout << std::left << std::setw(8) << "ID" << std::setw(13) << "Species"
              << std::setw(9) << "Length" << std::setw(7) << "Class" << "Sequence\n";
    for (std::size_t i = first; i < first + count; ++i) {
        const SequenceRecord& r = records[i];
        std::cout << std::setw(8) << r.id << std::setw(13) << r.species
                  << std::setw(9) << r.length << std::setw(7) << r.classLabel
                  << r.sequence.substr(0, kPreviewLetters)
                  << (r.sequence.size() > kPreviewLetters ? "..." : "") << '\n';
    }
}

// Where the last search found its matches.
struct LastSearch {
    std::size_t first = 0;
    std::size_t count = 0;
};

void search(const std::vector<SequenceRecord>& records, bool recursive, LastSearch& last) {
    std::string text;
    if (!ask("Target sequence length: ", text)) {
        return;
    }
    std::size_t target = 0;
    if (!parsePositiveNumber(text, target)) {
        std::cout << "Please type a positive whole number, for example 500.\n";
        return;
    }
    const std::size_t index = recursive ? lowerBoundRecursive(records, target)
                                        : lowerBoundIterative(records, target);
    last.first = index;
    last.count = countMatches(records, index, target);

    std::cout << (recursive ? "Recursive" : "Iterative")
              << " binary search: lower-bound index = " << index << '\n';
    if (last.count == 0) {
        std::cout << "No record has length " << target << ".\n";
        return;
    }
    std::cout << "Found " << last.count << " record(s) with length " << target << ".\n";
    printRecords(records, last.first, std::min(last.count, kPreviewRows));
    if (last.count > kPreviewRows) {
        std::cout << "(first " << kPreviewRows << " shown; option 5 lists all)\n";
    }
}

void showMatches(const std::vector<SequenceRecord>& records, const LastSearch& last) {
    if (last.count == 0) {
        std::cout << "Nothing to show. Run a successful search first (option 3 or 4).\n";
        return;
    }
    printRecords(records, last.first, last.count);
    std::string text;
    if (!ask("Record ID to see its full sequence (Enter to go back): ", text) || text.empty()) {
        return;
    }
    std::size_t id = 0;
    if (parsePositiveNumber(text, id)) {
        for (std::size_t i = last.first; i < last.first + last.count; ++i) {
            if (static_cast<std::size_t>(records[i].id) == id) {
                std::cout << records[i].sequence << '\n';
                return;
            }
        }
    }
    std::cout << "That ID is not in the list.\n";
}

bool benchmarkAndReport(const std::vector<SequenceRecord>& records, BenchmarkResult& result) {
    std::cout << "Running the benchmark, please close other programs...\n";
    std::string error;
    if (!runBenchmark(records, result, error)) {
        std::cout << error << '\n';
        return false;
    }
    std::cout << std::right << std::setw(10) << "n" << std::setw(18) << "iterative (ns)"
              << std::setw(18) << "recursive (ns)" << '\n' << std::fixed << std::setprecision(2);
    for (const SummaryRow& row : result.summary) {
        std::cout << std::setw(10) << row.inputSize << std::setw(18) << row.iterativeMedianNs
                  << std::setw(18) << row.recursiveMedianNs << '\n';
    }
    std::cout << std::defaultfloat << std::setprecision(6);
    return true;
}

bool exportTo(const BenchmarkResult& result, const std::string& folder) {
    std::string error;
    if (!exportBenchmark(result, folder, error)) {
        std::cout << error << '\n';
        return false;
    }
    std::cout << "Saved benchmark_results.csv and benchmark_raw.csv in " << folder << '\n';
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::vector<SequenceRecord> records;
    BenchmarkResult result;

    // Non-interactive mode: app --benchmark [data folder] [output folder]
    if (argc > 1) {
        if (std::string(argv[1]) != "--benchmark") {
            std::cout << "Usage: " << argv[0] << " [--benchmark [data_folder] [out_folder]]\n";
            return 1;
        }
        const bool ok = loadDatasets(argc > 2 ? argv[2] : "data", records) &&
                        benchmarkAndReport(records, result) &&
                        exportTo(result, argc > 3 ? argv[3] : "results");
        return ok ? 0 : 1;
    }

    LastSearch last;
    std::string choice;
    while (true) {
        std::cout << "\n=== DNA Sequence Length Search ===\n"
                     "1. Load DNA datasets\n"
                     "2. Display dataset statistics\n"
                     "3. Search using Iterative Binary Search\n"
                     "4. Search using Recursive Binary Search\n"
                     "5. Display matching DNA records\n"
                     "6. Run performance benchmarks\n"
                     "7. Export benchmark results to CSV\n"
                     "8. Exit\n";
        if (!ask("Choose 1-8: ", choice)) {
            break;
        }
        std::size_t option = 0;
        if (!parsePositiveNumber(choice, option) || option > 8) {
            std::cout << "Invalid choice. Type a number from 1 to 8.\n";
            continue;
        }
        if (option == 8) {
            break;
        }
        if (option == 1) {
            std::string folder;
            if (!ask("Data folder (Enter for \"data\"): ", folder)) {
                break;
            }
            loadDatasets(folder.empty() ? "data" : folder, records);
            last = LastSearch();
            result = BenchmarkResult();
        } else if (option == 7) {
            exportTo(result, "results");
        } else if (records.empty()) {
            std::cout << "Load the datasets first (option 1).\n";
        } else if (option == 2) {
            showStatistics(records);
        } else if (option == 3 || option == 4) {
            search(records, option == 4, last);
        } else if (option == 5) {
            showMatches(records, last);
        } else if (option == 6) {
            benchmarkAndReport(records, result);
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}
