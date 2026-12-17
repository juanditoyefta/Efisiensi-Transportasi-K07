#include "../../src/candidate.h"
#include "../../src/csv_loader.h"
#include "../../src/linked_list.h"
#include "../../src/m1.h"
#include "../../src/m2.h"
#include "../../src/ranking.h"
#include "../../src/scoring.h"
#include "../../src/search.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace k07;

static void printDouble(const std::string& key, double value) {
    std::cout << key << "=" << std::setprecision(17) << value << "\n";
}

static const Candidate* findById(const std::vector<Node*>& refs, const std::string& id) {
    for (std::size_t i = 0; i < refs.size(); ++i) {
        if (refs[i]->data.idRute == id) return &refs[i]->data;
    }
    return nullptr;
}

static int rankOf(const std::vector<Node*>& ranking, const std::string& id) {
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        if (ranking[i]->data.idRute == id) return static_cast<int>(i + 1);
    }
    return -1;
}

int main(int argc, char** argv) {
    std::string csvPath = "data/dataset_synthetic.csv";
    if (argc > 1) csvPath = argv[1];

    LinkedList list;
    LoadReport report = loadCsvIntoList(csvPath, list);
    std::cout << "LOAD_SUCCESS=" << (report.success ? 1 : 0) << "\n";
    std::cout << "COUNT=" << report.loadedCount << "\n";

    std::string scoreMsg;
    bool scoreOk = computeAllScores(list, scoreMsg);
    std::cout << "SCORE_OK=" << (scoreOk ? 1 : 0) << "\n";

    std::vector<Node*> ranking = buildRanking(list);
    if (!ranking.empty()) {
        std::cout << "RANK_TOP=" << ranking[0]->data.idRute << "\n";
        printDouble("RANK_TOP_S", ranking[0]->data.s);
    }
    std::cout << "RANK_R005=" << rankOf(ranking, "R005") << "\n";
    std::cout << "RANK_R023=" << rankOf(ranking, "R023") << "\n";

    // Vector 2: R001
    std::vector<Node*> all;
    for (Node* cur = list.head(); cur != nullptr; cur = cur->next) all.push_back(cur);
    const Candidate* r001 = findById(all, "R001");
    if (r001) {
        printDouble("R001.scoreJarak", r001->scoreJarak);
        printDouble("R001.scoreWaktu", r001->scoreWaktu);
        printDouble("R001.scoreKemacetan", r001->scoreKemacetan);
        printDouble("R001.M1", r001->m1);
        printDouble("R001.okupansiPersen", r001->okupansiPersen);
        printDouble("R001.scoreKapasitas", r001->scoreKapasitas);
        printDouble("R001.scoreOkupansi", r001->scoreOkupansi);
        printDouble("R001.scoreFrekuensi", r001->scoreFrekuensi);
        printDouble("R001.M2", r001->m2);
        printDouble("R001.S", r001->s);
    }

    // Vector 6: R010
    const Candidate* r010 = findById(all, "R010");
    if (r010) {
        printDouble("R010.scoreJarak", r010->scoreJarak);
        printDouble("R010.scoreWaktu", r010->scoreWaktu);
        printDouble("R010.scoreKemacetan", r010->scoreKemacetan);
        printDouble("R010.M1", r010->m1);
        printDouble("R010.okupansiPersen", r010->okupansiPersen);
        printDouble("R010.scoreKapasitas", r010->scoreKapasitas);
        printDouble("R010.scoreOkupansi", r010->scoreOkupansi);
        printDouble("R010.scoreFrekuensi", r010->scoreFrekuensi);
        printDouble("R010.M2", r010->m2);
        printDouble("R010.S", r010->s);
    }

    // Vector 4: search
    std::vector<Node*> sCendana = linearSearchByKeyword(list, "cendana");
    std::vector<Node*> sZzz = linearSearchByKeyword(list, "zzz");
    std::cout << "SEARCH_cendana=" << sCendana.size() << "\n";
    std::cout << "SEARCH_zzz=" << sZzz.size() << "\n";

    // Vector 5: validation
    RawCandidateFields invalidRaw;
    invalidRaw.idRute = "RX1";
    invalidRaw.namaRute = "Rute Invalid";
    invalidRaw.jarakKm = "0";
    invalidRaw.waktuTempuhMenit = "10";
    invalidRaw.tingkatKemacetan = "1";
    invalidRaw.kapasitasPenumpang = "10";
    invalidRaw.penumpangAktual = "5";
    invalidRaw.frekuensiPerHari = "2";
    invalidRaw.dataOrigin = "SYNTHETIC";
    invalidRaw.seed = "42";
    Candidate invalidC = buildCandidate(invalidRaw);
    std::cout << "INVALID_STATUS=" << statusToString(invalidC.status) << "\n";
    std::cout << "INVALID_REASON=" << invalidC.alasanStatus << "\n";

    RawCandidateFields incompleteRaw = invalidRaw;
    incompleteRaw.jarakKm = "";
    Candidate incompleteC = buildCandidate(incompleteRaw);
    std::cout << "INCOMPLETE_STATUS=" << statusToString(incompleteC.status) << "\n";
    std::cout << "INCOMPLETE_REASON=" << incompleteC.alasanStatus << "\n";

    return 0;
}
