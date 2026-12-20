#include "binarySearch.components.h"

int lowerBoundIterative(SequenceRecord records[], int n, int target) {
    int left = 0;
    int right = n;

    while (left < right) {
        int mid = left + (right - left) / 2;
        if (records[mid].length < target) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left;
}

int lowerBoundRange(SequenceRecord records[], int target, int left, int right) {
    if (left >= right) {
        return left;
    }
    int mid = left + (right - left) / 2;
    if (records[mid].length < target) {
        return lowerBoundRange(records, target, mid + 1, right);
    }
    return lowerBoundRange(records, target, left, mid);
}

int lowerBoundRecursive(SequenceRecord records[], int n, int target) {
    return lowerBoundRange(records, target, 0, n);
}


int countMatches(SequenceRecord records[], int n, int first, int target) {
    int i = first;
    while (i < n && records[i].length == target) {
        i++;
    }
    return i - first;
}