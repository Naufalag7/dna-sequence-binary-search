#include "binarySearch.component.h"

int binarySearchIterative(SequenceRecord data[], int n, int target) {
    int low = 0;
    int high = n - 1;

    while (low <= high) {
        int mid = (low + high) / 2;
        if (data[mid].length == target) {
            return mid;
        } else if (data[mid].length < target) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

int binarySearchRecursive(SequenceRecord data[], int low, int high, int target) {
    if (low > high) {
        return -1;
    }
    int mid = (low + high) / 2;
    if (data[mid].length == target) {
        return mid;
    } else if (data[mid].length < target) {
        return binarySearchRecursive(data, mid + 1, high, target);
    } else {
        return binarySearchRecursive(data, low, mid - 1, target);
    }
}


int countMatches(SequenceRecord data[], int n, int first, int target) {
    int i = first;
    while (i < n && data[i].length == target) {
        i++;
    }
    return i - first;
}