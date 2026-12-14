#include "m1.h"

#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>
#include <string>

namespace k07 {
namespace {

bool computeScoreJarak(const Candidate& candidate, double minJarak,
                       double maxJarak, double& out, std::string& message) {
    if (!costScore(candidate.jarakKm, minJarak, maxJarak, out)) {
        message = "Gagal menghitung skor jarak untuk " + candidate.idRute;
        return false;
    }
    return true;
}

bool computeScoreWaktu(const Candidate& candidate, double minWaktu,
                       double maxWaktu, double& out, std::string& message) {
    if (!costScore(candidate.waktuTempuhMenit, minWaktu, maxWaktu, out)) {
        message = "Gagal menghitung skor waktu untuk " + candidate.idRute;
        return false;
    }
    return true;
}

bool computeScoreKemacetan(const Candidate& candidate, double& out,
                           std::string& message) {
    if (!ordinalCostScore(candidate.tingkatKemacetan, out)) {
        message = "Tingkat kemacetan tidak dikenal untuk " + candidate.idRute;
        return false;
    }
    return true;
}

}

double m1WeightTotal() {
    return kM1JarakWeight + kM1WaktuWeight + kM1KemacetanWeight;
}

bool costScore(double value, double min, double max, double& out) {
    if (!std::isfinite(value) || !std::isfinite(min) || !std::isfinite(max)) {
        return false;
    }
    if (max < min) {
        return false;
    }
    if (max == min) {
        out = 50.0;
        return true;
    }
    out = 100.0 * (max - value) / (max - min);
    return true;
}

bool ordinalCostScore(int level, double& out) {
    switch (level) {
        case 0:
            out = 100.0;
            return true;
        case 1:
            out = 75.0;
            return true;
        case 2:
            out = 50.0;
            return true;
        case 3:
            out = 25.0;
            return true;
        case 4:
            out = 0.0;
            return true;
        default:
            return false;
    }
}

bool computeM1(LinkedList& list, std::string& message) {
    const double infinity = std::numeric_limits<double>::infinity();
    double minJarak = infinity;
    double maxJarak = -infinity;
    double minWaktu = infinity;
    double maxWaktu = -infinity;
    int validCount = 0;

    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        const Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }
        ++validCount;
        if (candidate.jarakKm < minJarak) {
            minJarak = candidate.jarakKm;
        }
        if (candidate.jarakKm > maxJarak) {
            maxJarak = candidate.jarakKm;
        }
        if (candidate.waktuTempuhMenit < minWaktu) {
            minWaktu = candidate.waktuTempuhMenit;
        }
        if (candidate.waktuTempuhMenit > maxWaktu) {
            maxWaktu = candidate.waktuTempuhMenit;
        }
    }

    if (validCount == 0) {
        message = "Tidak ada record VALID untuk menghitung M1.";
        return false;
    }

    const bool zeroJarakRange = minJarak == maxJarak;
    const bool zeroWaktuRange = minWaktu == maxWaktu;

    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }

        double scoreJarak = 0.0;
        double scoreWaktu = 0.0;
        double scoreKemacetan = 0.0;
        if (!computeScoreJarak(candidate, minJarak, maxJarak, scoreJarak,
                               message) ||
            !computeScoreWaktu(candidate, minWaktu, maxWaktu, scoreWaktu,
                               message) ||
            !computeScoreKemacetan(candidate, scoreKemacetan, message)) {
            return false;
        }

        candidate.scoreJarak = scoreJarak;
        candidate.scoreWaktu = scoreWaktu;
        candidate.scoreKemacetan = scoreKemacetan;
        candidate.m1 = kM1JarakWeight * scoreJarak +
                       kM1WaktuWeight * scoreWaktu +
                       kM1KemacetanWeight * scoreKemacetan;
    }

    message = "M1 dihitung untuk " + std::to_string(validCount) +
              " record VALID; jarak [" + std::to_string(minJarak) + ", " +
              std::to_string(maxJarak) + "], waktu [" +
              std::to_string(minWaktu) + ", " + std::to_string(maxWaktu) +
              "].";
    if (zeroJarakRange) {
        message += " max==min pada jarak: skor jarak 50.";
    }
    if (zeroWaktuRange) {
        message += " max==min pada waktu: skor waktu 50.";
    }
    return true;
}

void printM1Table(std::ostream& out, const LinkedList& list) {
    out << "id | nama | score_jarak | score_waktu | score_kemacetan | M1\n";
    bool printed = false;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        const Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }
        printed = true;
        out << candidate.idRute << " | " << candidate.namaRute << " | "
            << std::fixed << std::setprecision(2) << candidate.scoreJarak
            << " | " << candidate.scoreWaktu << " | "
            << candidate.scoreKemacetan << " | " << candidate.m1 << '\n';
    }
    if (!printed) {
        out << "(tidak ada record VALID untuk ditampilkan)\n";
    }
}

}
