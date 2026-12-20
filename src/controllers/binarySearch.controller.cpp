#include "binarySearch.components.h"

std::size_t lowerBoundIterative(const std::vector<SequenceRecord>& records,
                                std::size_t target) {
    // Half-open interval [left, right): left is included, right is not.
    std::size_t left = 0;
    std::size_t right = records.size();

    while (left < right) {
        const std::size_t mid = left + (right - left) / 2;  // cannot overflow
        if (records[mid].length < target) {
            left = mid + 1;  // mid and everything before it is too short
        } else {
            right = mid;     // mid may be the first match, keep it as the limit
        }
    }
    return left;  // left == right here
}

// Recursive helper: searches only inside [left, right).
static std::size_t lowerBoundRange(const std::vector<SequenceRecord>& records,
                                   std::size_t target,
                                   std::size_t left, std::size_t right) {
    if (left >= right) {
        return left;  // base case: the interval is empty
    }
    const std::size_t mid = left + (right - left) / 2;
    if (records[mid].length < target) {
        return lowerBoundRange(records, target, mid + 1, right);
    }
    return lowerBoundRange(records, target, left, mid);
}

std::size_t lowerBoundRecursive(const std::vector<SequenceRecord>& records,
                                std::size_t target) {
    return lowerBoundRange(records, target, 0, records.size());
}

std::size_t countMatches(const std::vector<SequenceRecord>& records,
                         std::size_t first, std::size_t target) {
    std::size_t i = first;
    while (i < records.size() && records[i].length == target) {
        ++i;
    }
    return i - first;
}
