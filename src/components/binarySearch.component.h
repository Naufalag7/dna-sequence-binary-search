#ifndef BINARY_SEARCH_COMPONENT_H
#define BINARY_SEARCH_COMPONENT_H

#include "sequenceRecord.component.h"

int binarySearchIterative(SequenceRecord data[], int n, int target);
int binarySearchRecursive(SequenceRecord data[], int n, int target);
int countMatches(SequenceRecord data[], int n, int first, int target);

#endif