#include "seedLoader.component.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>

namespace {

// Removes a trailing '\r' left over from Windows line endings.
void stripCarriageReturn(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

// DNA letters, including the IUPAC ambiguity codes such as N.
bool isNucleotideText(const std::string& s) {
    const std::string allowed = "ACGTNRYSWKMBDHV";
    for (char c : s) {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (allowed.find(upper) == std::string::npos) {
            return false;
        }
    }
    return true;
}

}  // namespace

LoadReport loadFile(const std::string& path, const std::string& species,
                    std::vector<SequenceRecord>& records) {
    LoadReport report;
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return report;
    }
    report.opened = true;

    std::string line;
    if (!std::getline(in, line)) {
        return report;  // empty file: no header
    }
    stripCarriageReturn(line);
    if (line.rfind("\xEF\xBB\xBF", 0) == 0) {
        line.erase(0, 3);  // UTF-8 byte order mark added by some editors
    }
    if (line != "sequence\tclass") {
        return report;
    }
    report.headerOk = true;

    while (std::getline(in, line)) {
        stripCarriageReturn(line);
        if (line.empty()) {
            ++report.skipped["blank line"];
            continue;
        }
        const std::size_t tab = line.find('\t');
        if (tab == std::string::npos) {
            ++report.skipped["no tab separator"];
            continue;
        }
        if (line.find('\t', tab + 1) != std::string::npos) {
            ++report.skipped["too many columns"];
            continue;
        }
        const std::string sequence = line.substr(0, tab);
        if (sequence.empty()) {
            ++report.skipped["empty sequence"];
            continue;
        }
        if (!isNucleotideText(sequence)) {
            ++report.skipped["invalid nucleotide letter"];
            continue;
        }
        const int id = static_cast<int>(records.size()) + 1;
        records.push_back({id, species, sequence, sequence.size(), line.substr(tab + 1)});
        ++report.loaded;
    }
    if (in.bad()) {
        ++report.skipped["file read error (file only partly loaded)"];
    }
    return report;
}

void sortByLength(std::vector<SequenceRecord>& records) {
    std::stable_sort(records.begin(), records.end(),
                     [](const SequenceRecord& a, const SequenceRecord& b) {
                         return a.length < b.length;
                     });
}

bool parsePositiveNumber(const std::string& text, std::size_t& value) {
    const std::size_t begin = text.find_first_not_of(" \t\r");
    if (begin == std::string::npos) {
        return false;
    }
    const std::size_t end = text.find_last_not_of(" \t\r");

    std::size_t result = 0;
    for (std::size_t i = begin; i <= end; ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        const std::size_t digit = static_cast<std::size_t>(text[i] - '0');
        if (result > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
            return false;  // too large to store
        }
        result = result * 10 + digit;
    }
    if (result == 0) {
        return false;
    }
    value = result;
    return true;
}
