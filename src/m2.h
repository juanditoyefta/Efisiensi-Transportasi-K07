#ifndef K07_M2_H
#define K07_M2_H

#include "linked_list.h"

#include <iosfwd>
#include <string>

namespace k07 {

constexpr double kM2KapasitasWeight = 0.50;
constexpr double kM2OkupansiWeight = 0.30;
constexpr double kM2FrekuensiWeight = 0.20;
constexpr double kM2TargetOkupansi = 70.0;

double m2WeightTotal();

bool benefitScore(double value, double min, double max, double& out);

bool occupancyPercent(int penumpangAktual, int kapasitas, double& out);

bool occupancyScore(double okupansiPersen, double& out);

bool computeM2(LinkedList& list, std::string& message);

void printM2Table(std::ostream& out, const LinkedList& list);

}

#endif
