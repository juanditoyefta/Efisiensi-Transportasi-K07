#ifndef K07_RANKING_H
#define K07_RANKING_H

#include "linked_list.h"

#include <iosfwd>
#include <vector>

namespace k07 {

bool rankingPrecedes(const Candidate& left, const Candidate& right);

void selectionSortRanking(std::vector<Node*>& refs);

std::vector<Node*> buildRanking(const LinkedList& list);

void printRanking(std::ostream& out, const LinkedList& list);

}

#endif
