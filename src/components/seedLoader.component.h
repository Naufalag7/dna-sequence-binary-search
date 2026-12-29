#ifndef SEED_LOADER_COMPONENT_H
#define SEED_LOADER_COMPONENT_H

#include "sequenceRecord.component.h"

struct LoadReport {
    bool opened = false;
    bool headerOk = false;
    bool readError = false;
    int loaded = 0;
    int skippedBlank = 0;
    int skippedNoTab = 0;
    int skippedTooManyColumns = 0;
    int skippedEmptySequence = 0;
    int skippedInvalidLetter = 0;
    int skippedInvalidClass = 0;
    int skippedTooLong = 0;
    int skippedNoSpace = 0;
};

int countDataLines(const char* path);
LoadReport loadFile(const char* path, const char* species,
                    SequenceRecord records[], int& count, int capacity);
void sortByLength(SequenceRecord records[], int n);
bool parsePositiveNumber(const char* text, int& value);
void freeRecords(SequenceRecord records[], int n);

#endif