#include "ranking.h"

#include <cstddef>
#include <iomanip>
#include <ostream>

namespace k07 {

bool rankingPrecedes(const Candidate& left, const Candidate& right) {
    if (left.s != right.s) {
        return left.s > right.s;
    }
    if (left.m1 != right.m1) {
        return left.m1 > right.m1;
    }
    if (left.m2 != right.m2) {
        return left.m2 > right.m2;
    }
    return left.idRute < right.idRute;
}

void selectionSortRanking(std::vector<Node*>& refs) {
    const std::size_t n = refs.size();
    for (std::size_t i = 0; i + 1 < n; ++i) {
        std::size_t best = i;
        for (std::size_t j = i + 1; j < n; ++j) {
            if (rankingPrecedes(refs[j]->data, refs[best]->data)) {
                best = j;
            }
        }
        if (best != i) {
            Node* temporary = refs[i];
            refs[i] = refs[best];
            refs[best] = temporary;
        }
    }
}

std::vector<Node*> buildRanking(const LinkedList& list) {
    std::vector<Node*> refs;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.status == Status::Valid) {
            refs.push_back(current);
        }
    }
    selectionSortRanking(refs);
    return refs;
}

void printRanking(std::ostream& out, const LinkedList& list) {
    const std::vector<Node*> refs = buildRanking(list);
    if (refs.empty()) {
        out << "(tidak ada record VALID untuk diranking)\n";
        return;
    }
    out << "Peringkat | id | nama | S | M1 | M2\n";
    for (std::size_t i = 0; i < refs.size(); ++i) {
        const Candidate& candidate = refs[i]->data;
        out << (i + 1) << " | " << candidate.idRute << " | "
            << candidate.namaRute << " | " << std::fixed
            << std::setprecision(2) << candidate.s << " | " << candidate.m1
            << " | " << candidate.m2 << '\n';
    }
}

}
