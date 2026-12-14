#ifndef K07_CSV_LOADER_H
#define K07_CSV_LOADER_H

#include "linked_list.h"

#include <string>
#include <vector>

namespace k07 {

struct LoadIssue {
    int lineNumber = 0;
    Status status = Status::DataIncomplete;
    std::string detail;
};

struct LoadReport {
    bool success = false;
    int loadedCount = 0;
    int dataLineCount = 0;
    std::vector<LoadIssue> issues;
    std::string message;
};

struct SaveReport {
    bool success = false;
    int savedCount = 0;
    std::string message;
};

LoadReport loadCsvIntoList(const std::string& path, LinkedList& target);

SaveReport saveListToCsv(const std::string& path, const LinkedList& list);

}

#endif
