#include "scoring.h"

#include "m1.h"
#include "m2.h"
#include "ranking.h"

#include <cstddef>
#include <iomanip>
#include <ostream>
#include <string>
#include <vector>

namespace k07 {
namespace {

void printScoreColumns(std::ostream& out, const Candidate& candidate) {
    out << candidate.idRute << " | " << candidate.namaRute << " | "
        << std::fixed << std::setprecision(2) << candidate.scoreJarak << " | "
        << candidate.scoreWaktu << " | " << candidate.scoreKemacetan << " | "
        << candidate.m1 << " | " << candidate.okupansiPersen << " | "
        << candidate.scoreKapasitas << " | " << candidate.scoreOkupansi << " | "
        << candidate.scoreFrekuensi << " | " << candidate.m2 << " | "
        << candidate.s;
}

}

double finalWeightTotal() {
    return kFinalM1Weight + kFinalM2Weight;
}

bool computeAllScores(LinkedList& list, std::string& message) {
    std::string m1Message;
    if (!computeM1(list, m1Message)) {
        message = m1Message;
        return false;
    }

    std::string m2Message;
    if (!computeM2(list, m2Message)) {
        message = m2Message;
        return false;
    }

    int validCount = 0;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            candidate.m1 = 0.0;
            candidate.m2 = 0.0;
            candidate.s = 0.0;
            continue;
        }
        candidate.s = kFinalM1Weight * candidate.m1 +
                      kFinalM2Weight * candidate.m2;
        ++validCount;
    }

    message = m1Message + " " + m2Message + " S = 0.50*M1 + 0.50*M2 dihitung "
              "untuk " + std::to_string(validCount) + " record VALID.";
    return true;
}

void printScoreTable(std::ostream& out, const LinkedList& list) {
    out << "id | nama | skor_jarak | skor_waktu | skor_kemacetan | M1 | "
           "okupansi_% | skor_kapasitas | skor_okupansi | skor_frekuensi | M2 | "
           "S\n";
    bool printed = false;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        const Candidate& candidate = current->data;
        if (candidate.status != Status::Valid) {
            continue;
        }
        printed = true;
        printScoreColumns(out, candidate);
        out << '\n';
    }
    if (!printed) {
        out << "(tidak ada record VALID untuk dihitung)\n";
    }
}

void printDetailedRanking(std::ostream& out, const LinkedList& list) {
    const std::vector<Node*> refs = buildRanking(list);
    if (refs.empty()) {
        out << "(tidak ada record VALID untuk diranking)\n";
        return;
    }
    out << "Peringkat | id | nama | skor_jarak | skor_waktu | skor_kemacetan | "
           "M1 | okupansi_% | skor_kapasitas | skor_okupansi | skor_frekuensi | "
           "M2 | S\n";
    for (std::size_t i = 0; i < refs.size(); ++i) {
        out << (i + 1) << " | ";
        printScoreColumns(out, refs[i]->data);
        out << '\n';
    }
}

void printExcludedReasons(std::ostream& out, const LinkedList& list) {
    bool printed = false;
    for (Node* current = list.head(); current != nullptr;
         current = current->next) {
        const Candidate& candidate = current->data;
        if (candidate.status == Status::Valid) {
            continue;
        }
        printed = true;
        out << candidate.idRute << " | " << statusToString(candidate.status)
            << " | " << candidate.alasanStatus
            << " | tidak dihitung dan tidak diranking\n";
    }
    if (!printed) {
        out << "(tidak ada record DATA_INCOMPLETE/INVALID)\n";
    }
}

}
