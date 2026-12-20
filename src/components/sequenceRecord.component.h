#ifndef SEQUENCE_RECORD_H
#define SEQUENCE_RECORD_H

#include <cstddef>
#include <string>

// One DNA sequence from the dataset.
struct SequenceRecord {
    int id;                  // our own running number (not a GenBank accession)
    std::string species;     // taken from the file the row came from
    std::string sequence;    // exactly as written in the file
    std::size_t length;      // sequence.size(), the search key
    std::string classLabel;  // "class" column of the file
};

#endif
