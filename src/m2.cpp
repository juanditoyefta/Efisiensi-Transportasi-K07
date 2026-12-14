#include "m2.h"

#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>
#include <string>

namespace k07 {
namespace {

bool computeScoreKapasitas(const Candidate& candidate, double minKapasitas,
                          double maxKapasitas, double& out,
                          std::string& message) {
    if (!benefitScore(static_cast<double>(candidate.kapasitasPenumpang),
                      minKapasitas, maxKapasitas, out)) {
        message = "Gagal menghitung skor kapasitas untuk " + candidate.idRute;
        return false;
    }
    return true;
}

bool computeScoreOkupansi(const Candidate& candidate, double& out,
                          std::string& message) {
    double okupansi = 0.0;
    if (!occupancyPercent(candidate.penumpangAktual,
                          candidate.kapasitasPenumpang, okupansi)) {
        message = "Gagal menghitung okupansi untuk " + candidate.idRute +
                  ": kapasitas harus > 0";
        return false;
    }
    if (!occupancyScore(okupansi, out)) {
        message = "Gagal menghitung skor okupansi untuk " + candidate.idRute;
        return false;
    }
    return true;
}

bool computeScoreFrekuensi(const Candidate& candidate, double minFrekuensi,
                          double maxFrekuensi, double& out,
                          std::string& message) {
    if (!benefitScore(static_cast<double>(candidate.frekuensiPerHari),
                      minFrekuensi, maxFrekuensi, out)) {
        message = "Gagal menghitung skor frekuensi untuk " + candidate.idRute;
        return false;
    }
    return true;
}

}

double m2WeightTotal() {
    return kM2KapasitasWeight + kM2OkupansiWeight + kM2FrekuensiWeight;
}

bool benefitScore(double value, double min, double max, double& out) {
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
    out = 100.0 * (value - min) / (max - min);
    return true;
}

bool occupancyPercent(int penumpangAktual, int kapasitas, double& out) {
    if (kapasitas <= 0 || penumpangAktual < 0) {
        return false;
    }
    out = (static_cast<double>(penumpangAktual) /
           static_cast<double>(kapasitas)) *
          100.0;
    return std::isfinite(out);
}

bool occupancyScore(double okupansiPersen, double& out) {
    if (!std::isfinite(okupansiPersen)) {
        return false;
    }
    const double selisih = std::fabs(okupansiPersen - kM2TargetOkupansi);
    double score = 100.0 - selisih * 100.0 / kM2TargetOkupansi;
    if (score < 0.0) {
        score = 0.0;
    }
    if (score > 100.0) {
        score = 100.0;
    }
    out = score;
    return true;
}

bool computeM2(LinkedList& list, std::string& message) {
    const double infinity = std::numeric_limits<double>::infinity();
    double minKapasitas = infinity;
    double maxKapasitas = -infinity;
    double minFrekuensi = infinity;
    double maxFrekuensi = -infinity;
    int validCount = 0;

    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        const Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }
        ++validCount;
        const double kapasitas = static_cast<double>(candidate.kapasitasPenumpang);
        const double frekuensi = static_cast<double>(candidate.frekuensiPerHari);
        if (kapasitas < minKapasitas) {
            minKapasitas = kapasitas;
        }
        if (kapasitas > maxKapasitas) {
            maxKapasitas = kapasitas;
        }
        if (frekuensi < minFrekuensi) {
            minFrekuensi = frekuensi;
        }
        if (frekuensi > maxFrekuensi) {
            maxFrekuensi = frekuensi;
        }
    }

    if (validCount == 0) {
        message = "Tidak ada record VALID untuk menghitung M2.";
        return false;
    }

    const bool zeroKapasitasRange = minKapasitas == maxKapasitas;
    const bool zeroFrekuensiRange = minFrekuensi == maxFrekuensi;

    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }

        double scoreKapasitas = 0.0;
        double scoreOkupansi = 0.0;
        double scoreFrekuensi = 0.0;
        if (!computeScoreKapasitas(candidate, minKapasitas, maxKapasitas,
                                   scoreKapasitas, message) ||
            !computeScoreOkupansi(candidate, scoreOkupansi, message) ||
            !computeScoreFrekuensi(candidate, minFrekuensi, maxFrekuensi,
                                   scoreFrekuensi, message)) {
            return false;
        }

        double okupansi = 0.0;
        occupancyPercent(candidate.penumpangAktual,
                         candidate.kapasitasPenumpang, okupansi);

        candidate.okupansiPersen = okupansi;
        candidate.scoreKapasitas = scoreKapasitas;
        candidate.scoreOkupansi = scoreOkupansi;
        candidate.scoreFrekuensi = scoreFrekuensi;
        candidate.m2 = kM2KapasitasWeight * scoreKapasitas +
                       kM2OkupansiWeight * scoreOkupansi +
                       kM2FrekuensiWeight * scoreFrekuensi;
    }

    message = "M2 dihitung untuk " + std::to_string(validCount) +
              " record VALID; kapasitas [" + std::to_string(minKapasitas) +
              ", " + std::to_string(maxKapasitas) + "], frekuensi [" +
              std::to_string(minFrekuensi) + ", " + std::to_string(maxFrekuensi) +
              "]; target okupansi 70%.";
    if (zeroKapasitasRange) {
        message += " max==min pada kapasitas: skor kapasitas 50.";
    }
    if (zeroFrekuensiRange) {
        message += " max==min pada frekuensi: skor frekuensi 50.";
    }
    return true;
}

void printM2Table(std::ostream& out, const LinkedList& list) {
    out << "id | nama | okupansi_% | score_kapasitas | score_okupansi | "
           "score_frekuensi | M2\n";
    bool printed = false;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        const Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }
        printed = true;
        out << candidate.idRute << " | " << candidate.namaRute << " | "
            << std::fixed << std::setprecision(2) << candidate.okupansiPersen
            << " | " << candidate.scoreKapasitas << " | "
            << candidate.scoreOkupansi << " | " << candidate.scoreFrekuensi
            << " | " << candidate.m2 << '\n';
    }
    if (!printed) {
        out << "(tidak ada record VALID untuk ditampilkan)\n";
    }
}

}
