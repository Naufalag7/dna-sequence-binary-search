#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "sequenceRecord.component.h"

// What happened while reading one dataset file.
struct LoadReport {
    bool opened = false;
    bool headerOk = false;
    std::size_t loaded = 0;
    std::map<std::string, std::size_t> skipped;  // reason -> number of rows
};

// Reads a tab-separated file with the header "sequence<TAB>class" and appends the
// valid rows to `records`.
LoadReport loadFile(const std::string& path, const std::string& species,
                    std::vector<SequenceRecord>& records);

// Sorts by length. Records with equal length keep their original (file) order.
void sortByLength(std::vector<SequenceRecord>& records);

// Accepts only a whole positive number such as "500" (spaces around it are fine).
bool parsePositiveNumber(const std::string& text, std::size_t& value);

#endif
