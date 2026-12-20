#ifndef BINARY_SEARCH_H
#define BINARY_SEARCH_H

#include <cstddef>
#include <vector>

#include "sequenceRecord.component.h"

// Both functions expect `records` to be sorted by length (ascending).
// They return the lower bound: the index of the first record whose length is
// >= target, or records.size() if there is no such record.
std::size_t lowerBoundIterative(const std::vector<SequenceRecord>& records,
                                std::size_t target);

std::size_t lowerBoundRecursive(const std::vector<SequenceRecord>& records,
                                std::size_t target);

// Number of records, starting at `first`, whose length equals target (the k in
// O(log n + k)). Returns 0 if `first` is not a match.
std::size_t countMatches(const std::vector<SequenceRecord>& records,
                         std::size_t first, std::size_t target);

#endif
