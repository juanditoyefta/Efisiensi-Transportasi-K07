#ifndef K07_M1_H
#define K07_M1_H

#include "linked_list.h"

#include <iosfwd>
#include <string>

namespace k07 {

constexpr double kM1JarakWeight = 0.35;
constexpr double kM1WaktuWeight = 0.40;
constexpr double kM1KemacetanWeight = 0.25;

double m1WeightTotal();

bool costScore(double value, double min, double max, double& out);

bool ordinalCostScore(int level, double& out);

bool computeM1(LinkedList& list, std::string& message);

void printM1Table(std::ostream& out, const LinkedList& list);

}

#endif
