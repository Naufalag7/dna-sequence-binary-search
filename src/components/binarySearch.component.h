#ifndef BINARY_SEARCH_COMPONENT_H
#define BINARY_SEARCH_COMPONENT_H

#include "sequenceRecord.component.h"

int lowerBoundIterative(SequenceRecord records[], int n, int target);
int lowerBoundRecursive(SequenceRecord records[], int n, int target);
int countMatches(SequenceRecord records[], int n, int first, int target);

#endif