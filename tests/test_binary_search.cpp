// Correctness tests. The small vectors here are SYNTHETIC test data, not Kaggle records.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "BinarySearch.h"
#include "DataLoader.h"

static int failures = 0;
static int checks = 0;

static void check(bool ok, const std::string& name) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cout << "FAIL: " << name << '\n';
    }
}

static std::vector<SequenceRecord> fromLengths(const std::vector<std::size_t>& lengths) {
    std::vector<SequenceRecord> out;
    for (std::size_t len : lengths) {
        out.push_back({static_cast<int>(out.size()) + 1, "test",
                       std::string(len, 'A'), len, "0"});
    }
    return out;
}

// Checks the returned INDEX of both versions, and the number of matches.
static void expect(const std::string& name, const std::vector<std::size_t>& lengths,
                   std::size_t target, std::size_t index, std::size_t matches) {
    const std::vector<SequenceRecord> r = fromLengths(lengths);
    check(lowerBoundIterative(r, target) == index, name + " (iterative index)");
    check(lowerBoundRecursive(r, target) == index, name + " (recursive index)");
    check(countMatches(r, index, target) == matches, name + " (match count)");
}

static void testLoaderAndInput() {
    const std::string path = "test_rows.tmp";  // synthetic rows, deleted below
    {
        std::ofstream out(path, std::ios::binary);
        out << "sequence\tclass\r\n"
            << "ACGTN\t4\r\n"    // valid, Windows line ending
            << "\n"               // blank line
            << "\t2\n"            // empty sequence
            << "ACGT\n"           // no tab
            << "AC1T\t3\n"        // not a nucleotide letter
            << "AC\t1\t9\n"       // too many columns
            << "acg\t\n";          // lower case kept, label may be empty
    }
    std::vector<SequenceRecord> r;
    const LoadReport rep = loadFile(path, "test", r);
    check(rep.opened && rep.headerOk, "loader opens file");
    check(rep.loaded == 2 && r.size() == 2, "loader keeps 2 valid rows");
    check(r.size() == 2 && r[0].sequence == "ACGTN" && r[0].length == 5 &&
          r[0].classLabel == "4" && r[0].id == 1, "loader fields");
    check(r.size() == 2 && r[1].sequence == "acg" && r[1].classLabel.empty() &&
          r[1].id == 2, "loader does not modify the sequence");
    std::size_t skippedTotal = 0;
    for (const auto& item : rep.skipped) skippedTotal += item.second;
    check(skippedTotal == 5 && rep.skipped.size() == 5, "loader counts each skip reason");

    sortByLength(r);
    check(r.size() == 2 && r[0].length == 3 && r[1].length == 5, "sort ascending");

    { std::ofstream out(path); out << "name,dna\nACGT,1\n"; }
    std::vector<SequenceRecord> bad;
    const LoadReport badRep = loadFile(path, "test", bad);
    check(badRep.opened && !badRep.headerOk && bad.empty(), "wrong format rejected");
    std::remove(path.c_str());
    check(!loadFile("no_such_file.txt", "test", bad).opened, "missing file reported");

    std::size_t v = 0;
    check(parsePositiveNumber("500", v) && v == 500, "input 500");
    check(parsePositiveNumber("  7 \r", v) && v == 7, "input with spaces");
    for (const char* text : {"", "   ", "0", "-5", "+5", "12a", "1.5", "1 2",
                             "99999999999999999999999"}) {
        check(!parsePositiveNumber(text, v), std::string("reject input '") + text + "'");
    }
}

// The same checks on the real Kaggle files, when they are in data/.
static void testRealDataset() {
    std::vector<SequenceRecord> r;
    for (const std::string species : {"human", "chimpanzee", "dog"}) {
        loadFile("data/" + species + ".txt", species, r);
    }
    if (r.empty()) {
        std::cout << "SKIPPED: real dataset tests (no files in data/)\n";
        return;
    }
    check(r.size() == 6882, "dataset has 6882 records");
    sortByLength(r);
    bool sorted = true;
    for (std::size_t i = 0; i < r.size(); ++i) {
        sorted = sorted && r[i].length == r[i].sequence.size() &&
                 (i == 0 || r[i - 1].length <= r[i].length);
    }
    check(sorted, "lengths correct and sorted");

    std::size_t truth = 0;  // linear-scan answer, moves forward with the target
    std::size_t wrong = 0;
    std::size_t matched = 0;
    for (std::size_t target = 0; target <= r.back().length + 2; ++target) {
        while (truth < r.size() && r[truth].length < target) ++truth;
        if (lowerBoundIterative(r, target) != truth) ++wrong;
        if (lowerBoundRecursive(r, target) != truth) ++wrong;
        matched += countMatches(r, truth, target);
    }
    check(wrong == 0, "every target 0..max+2 matches the linear scan");
    check(matched == r.size(), "every record is found through its own length");
    std::cout << "Real dataset: " << r.size() << " records, targets 0.."
              << r.back().length + 2 << " checked\n";
}

int main() {
    testRealDataset();
    testLoaderAndInput();
    expect("empty vector", {}, 5, 0, 0);
    expect("one record, hit", {5}, 5, 0, 1);
    expect("one record, below", {5}, 4, 0, 0);
    expect("one record, above", {5}, 6, 1, 0);
    expect("first record", {10, 20, 30, 40, 50}, 10, 0, 1);
    expect("middle record", {10, 20, 30, 40, 50}, 30, 2, 1);
    expect("last record", {10, 20, 30, 40, 50}, 50, 4, 1);
    expect("below smallest", {10, 20, 30}, 1, 0, 0);
    expect("above largest", {10, 20, 30}, 99, 3, 0);
    expect("absent value", {10, 20, 30, 40}, 25, 2, 0);
    expect("between two lengths", {10, 20}, 15, 1, 0);
    expect("duplicates", {10, 20, 20, 20, 30}, 20, 1, 3);
    expect("duplicates at the start", {7, 7, 9}, 7, 0, 2);
    expect("duplicates at the end", {7, 9, 9}, 9, 1, 2);
    expect("all identical", {8, 8, 8, 8, 8, 8}, 8, 0, 6);
    expect("all identical, miss above", {8, 8, 8}, 9, 3, 0);

    // Exhaustive equivalence: every size 0..64 with repeated and missing lengths,
    // compared against a plain linear scan.
    for (std::size_t n = 0; n <= 64; ++n) {
        std::vector<std::size_t> lengths;
        for (std::size_t i = 0; i < n; ++i) lengths.push_back(2 * (i / 3) + 2);
        const std::vector<SequenceRecord> r = fromLengths(lengths);
        for (std::size_t target = 0; target <= 50; ++target) {
            std::size_t truth = 0;
            while (truth < n && lengths[truth] < target) ++truth;
            const std::size_t a = lowerBoundIterative(r, target);
            const std::size_t b = lowerBoundRecursive(r, target);
            check(a == truth && b == truth,
                  "scan n=" + std::to_string(n) + " target=" + std::to_string(target));
            if (failures > 40) { std::cout << "too many failures, stopping\n"; return 1; }
        }
    }

    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
