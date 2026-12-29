#include "binarySearch.component.h"

int binarySearchIterative(SequenceRecord data[], int n, int target) {
    int left = 0;
    int right = n - 1;

    while (left <= right) {
        int mid = (left + right) / 2;
        if (data[mid].length == target) {
            return mid;
        } else if (data[mid].length < target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}

int binarySearchRecursive(SequenceRecord data[], int left, int right, int target) {
    if (left > right) {
        return -1;
    }
    int mid = (left + right) / 2;
    if (data[mid].length == target) {
        return mid;
    } else if (data[mid].length < target) {
        return binarySearchRecursive(data, mid + 1, right, target);
    } else {
        return binarySearchRecursive(data, left, mid - 1, target);
    }
}


int countMatches(SequenceRecord data[], int n, int first, int target) {
    int i = first;
    while (i < n && data[i].length == target) {
        i++;
    }
    return i - first;
}