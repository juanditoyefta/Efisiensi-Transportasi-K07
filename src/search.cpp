#include "search.h"

#include <cctype>
#include <cstddef>
#include <ostream>

namespace k07 {
namespace {

char lowerChar(char ch) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
}

}

bool equalsIgnoreCase(const std::string& left, const std::string& right) {
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t i = 0; i < left.size(); ++i) {
        if (lowerChar(left[i]) != lowerChar(right[i])) {
            return false;
        }
    }
    return true;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    if (needle.size() > haystack.size()) {
        return false;
    }
    const std::size_t last = haystack.size() - needle.size();
    for (std::size_t start = 0; start <= last; ++start) {
        bool matched = true;
        for (std::size_t offset = 0; offset < needle.size(); ++offset) {
            if (lowerChar(haystack[start + offset]) !=
                lowerChar(needle[offset])) {
                matched = false;
                break;
            }
        }
        if (matched) {
            return true;
        }
    }
    return false;
}

std::vector<Node*> linearSearchById(const LinkedList& list,
                                    const std::string& id) {
    std::vector<Node*> results;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (equalsIgnoreCase(current->data.idRute, id)) {
            results.push_back(current);
        }
    }
    return results;
}

std::vector<Node*> linearSearchByName(const LinkedList& list,
                                      const std::string& keyword) {
    std::vector<Node*> results;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (containsIgnoreCase(current->data.namaRute, keyword)) {
            results.push_back(current);
        }
    }
    return results;
}

std::vector<Node*> linearSearchByKeyword(const LinkedList& list,
                                         const std::string& keyword) {
    std::vector<Node*> results;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (equalsIgnoreCase(current->data.idRute, keyword) ||
            containsIgnoreCase(current->data.namaRute, keyword)) {
            results.push_back(current);
        }
    }
    return results;
}

void printSearchResults(std::ostream& out,
                        const std::vector<Node*>& results,
                        const std::string& keyword) {
    if (results.empty()) {
        out << "Tidak ada rute yang cocok dengan kata kunci: " << keyword
            << '\n';
        return;
    }
    out << "Ditemukan " << results.size() << " rute untuk kata kunci: "
        << keyword << '\n';
    out << formatCandidateHeader() << '\n';
    for (const Node* node : results) {
        out << formatCandidate(node->data) << '\n';
    }
}

}
