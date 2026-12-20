#ifndef SEQUENCE_RECORD_COMPONENT_H
#define SEQUENCE_RECORD_COMPONENT_H

// One DNA sequence from the dataset.
struct SequenceRecord {
    int id;
    char species[16];
    char* sequence;
    int length;
    int classLabel;
};

#endif