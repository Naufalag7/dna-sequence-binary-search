#include "seedLoader.component.h"

#include <climits>
#include <cstdio>
#include <cstring>
#include <cctype>

static const int kMaxLine = 100000;

static void stripLineEnd(char* line) {
    int len = (int)strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}


static int readLine(FILE* f, char* buf, int size) {
    if (!fgets(buf, size, f)) {
        return 0;
    }
    int len = (int)strlen(buf);
    if (len == size - 1 && buf[len - 1] != '\n') {
        int c;
        while ((c = fgetc(f)) != '\n' && c != EOF) {}
        return 2;
    }
    stripLineEnd(buf);
    return 1;
}

static bool isNucleotideText(const char* s) {
    const char* allowed = "ACGTNRYSWKMBDHV";
    for (int i = 0; s[i] != '\0'; i++) {
        char upper = (char)toupper((unsigned char)s[i]);
        if (strchr(allowed, upper) == 0) {
            return false;
        }
    }
    return true;
}

static bool parseClass(const char* s, int& value) {
    int len = (int)strlen(s);
    if (len == 0 || len > 9) {
        return false;
    }
    int result = 0;
    for (int i = 0; i < len; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        result = result * 10 + (s[i] - '0');
    }
    value = result;
    return true;
}

int countDataLines(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        return -1;
    }
    static char block[65536];
    int lines = 0;
    int last = '\n';
    size_t got;
    while ((got = fread(block, 1, sizeof(block), f)) > 0) {
        for (size_t i = 0; i < got; i++) {
            if (block[i] == '\n') lines++;
        }
        last = (unsigned char)block[got - 1];
    }
    fclose(f);
    if (last != '\n') lines++;
    return lines > 0 ? lines - 1 : 0;
}

LoadReport loadFile(const char* path, const char* species,
                    SequenceRecord records[], int& count, int capacity) {
    LoadReport report;
    FILE* in = fopen(path, "rb");
    if (!in) {
        return report;
    }
    report.opened = true;

    static char line[kMaxLine];
    if (readLine(in, line, kMaxLine) != 1) {
        fclose(in);
        return report;
    }
    const char* header = line;
    if ((unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB &&
        (unsigned char)line[2] == 0xBF) {
        header = line + 3;
    }
    if (strcmp(header, "sequence\tclass") != 0) {
        fclose(in);
        return report;
    }
    report.headerOk = true;

    int status;
    while ((status = readLine(in, line, kMaxLine)) != 0) {
        if (status == 2) { report.skippedTooLong++; continue; }
        if (line[0] == '\0') { report.skippedBlank++; continue; }

        char* tab = strchr(line, '\t');
        if (!tab) { report.skippedNoTab++; continue; }
        if (strchr(tab + 1, '\t')) { report.skippedTooManyColumns++; continue; }
        *tab = '\0';
        const char* sequence = line;
        const char* classText = tab + 1;

        int length = (int)strlen(sequence);
        if (length == 0) { report.skippedEmptySequence++; continue; }
        if (!isNucleotideText(sequence)) { report.skippedInvalidLetter++; continue; }
        int classLabel;
        if (!parseClass(classText, classLabel)) { report.skippedInvalidClass++; continue; }
        if (count >= capacity) { report.skippedNoSpace++; continue; }

        SequenceRecord& r = records[count];
        r.id = count + 1;
        snprintf(r.species, sizeof(r.species), "%s", species);
        r.sequence = new char[length + 1];
        memcpy(r.sequence, sequence, length + 1);
        r.length = length;
        r.classLabel = classLabel;
        count++;
        report.loaded++;
    }
    if (ferror(in)) {
        report.readError = true;
    }
    fclose(in);
    return report;
}

static void mergeParts(SequenceRecord a[], SequenceRecord tmp[], int low, int mid, int high) {
    int i = low, j = mid + 1, k = low;
    while (i <= mid && j <= high) {
        if (a[i].length <= a[j].length) tmp[k++] = a[i++];
        else                            tmp[k++] = a[j++];
    }
    while (i <= mid)  tmp[k++] = a[i++];
    while (j <= high) tmp[k++] = a[j++];
    for (k = low; k <= high; k++) a[k] = tmp[k];
}

static void mergeSortRange(SequenceRecord a[], SequenceRecord tmp[], int low, int high) {
    if (low >= high) return;
    int mid = low + (high - low) / 2;
    mergeSortRange(a, tmp, low, mid);
    mergeSortRange(a, tmp, mid + 1, high);
    mergeParts(a, tmp, low, mid, high);
}

void sortByLength(SequenceRecord records[], int n) {
    if (n < 2) return;
    SequenceRecord* tmp = new SequenceRecord[n];
    mergeSortRange(records, tmp, 0, n - 1);
    delete[] tmp;
}

bool parsePositiveNumber(const char* text, int& value) {
    int i = 0;
    while (text[i] == ' ' || text[i] == '\t' || text[i] == '\r') i++;
    if (text[i] == '\0') return false;

    int result = 0;
    int digits = 0;
    while (text[i] >= '0' && text[i] <= '9') {
        int digit = text[i] - '0';
        if (result > (INT_MAX - digit) / 10) return false;
        result = result * 10 + digit;
        digits++;
        i++;
    }
    while (text[i] == ' ' || text[i] == '\t' || text[i] == '\r') i++;
    if (digits == 0 || text[i] != '\0' || result == 0) return false;
    value = result;
    return true;
}

void freeRecords(SequenceRecord records[], int n) {
    for (int i = 0; i < n; i++) {
        delete[] records[i].sequence;
        records[i].sequence = 0;
    }
}