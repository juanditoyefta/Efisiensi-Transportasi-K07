#ifndef K07_SCORING_H
#define K07_SCORING_H

#include "linked_list.h"

#include <iosfwd>
#include <string>

namespace k07 {

constexpr double kFinalM1Weight = 0.50;
constexpr double kFinalM2Weight = 0.50;

double finalWeightTotal();

bool computeAllScores(LinkedList& list, std::string& message);

void printScoreTable(std::ostream& out, const LinkedList& list);

void printDetailedRanking(std::ostream& out, const LinkedList& list);

void printExcludedReasons(std::ostream& out, const LinkedList& list);

}

#endif
