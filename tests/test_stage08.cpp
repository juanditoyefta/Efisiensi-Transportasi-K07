#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"
#include "../src/ranking.h"
#include "../src/scoring.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, const std::string& label) {
    ++checks;
    if (condition) {
        std::cout << "PASS | " << label << '\n';
    } else {
        ++failures;
        std::cout << "FAIL | " << label << '\n';
    }
}

bool approx(double actual, double expected, double epsilon = 1e-9) {
    return std::fabs(actual - expected) <= epsilon;
}

k07::Candidate scoredCandidate(const std::string& id, double m1, double m2) {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = "Koridor Uji";
    raw.jarakKm = "10.0";
    raw.waktuTempuhMenit = "20.0";
    raw.tingkatKemacetan = "2";
    raw.kapasitasPenumpang = "40";
    raw.penumpangAktual = "28";
    raw.frekuensiPerHari = "10";
    raw.dataOrigin = "SYNTHETIC";
    raw.seed = "42";
    k07::Candidate candidate = k07::buildCandidate(raw);
    candidate.m1 = m1;
    candidate.m2 = m2;
    candidate.s = 0.50 * m1 + 0.50 * m2;
    return candidate;
}

void testWeightTotal() {
    check(approx(k07::finalWeightTotal(), 1.0, 1e-9),
          "bobot akhir: 0.50 M1 + 0.50 M2 = 100%");
}

void testEmptyList() {
    k07::LinkedList list;
    std::string message;
    check(!k07::computeAllScores(list, message),
          "integrasi kosong: tidak ada record VALID gagal dihitung");
    check(message.find("VALID") != std::string::npos,
          "integrasi kosong: pesan menyebut VALID");

    std::ostringstream out;
    k07::printScoreTable(out, list);
    check(out.str().find("tidak ada record VALID") != std::string::npos,
          "integrasi kosong: tabel skor memberi pesan informatif");
}

k07::Candidate manualCandidate(const std::string& id, const std::string& jarak,
                               const std::string& waktu, const std::string& macet,
                               const std::string& kapasitas,
                               const std::string& penumpang,
                               const std::string& frekuensi) {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = "Koridor Uji";
    raw.jarakKm = jarak;
    raw.waktuTempuhMenit = waktu;
    raw.tingkatKemacetan = macet;
    raw.kapasitasPenumpang = kapasitas;
    raw.penumpangAktual = penumpang;
    raw.frekuensiPerHari = frekuensi;
    raw.dataOrigin = "SYNTHETIC";
    raw.seed = "42";
    return k07::buildCandidate(raw);
}

void testManualFinalScore() {
    k07::LinkedList list;
    list.append(manualCandidate("R001", "10.0", "20.0", "0", "40", "28", "10"));
    list.append(manualCandidate("R002", "20.0", "40.0", "4", "60", "42", "20"));
    std::string message;
    check(k07::computeAllScores(list, message),
          "integrasi manual: dua record VALID berhasil dihitung");

    const k07::Node* a = list.findById("R001");
    const k07::Node* b = list.findById("R002");
    check(a != nullptr && approx(a->data.m1, 100.0) &&
              approx(a->data.m2, 30.0),
          "integrasi manual: R001 M1=100, M2=30");
    check(a != nullptr && approx(a->data.s, 65.0),
          "integrasi manual: R001 S = 0.5*100 + 0.5*30 = 65");
    check(b != nullptr && approx(b->data.m1, 0.0) &&
              approx(b->data.m2, 100.0),
          "integrasi manual: R002 M1=0, M2=100");
    check(b != nullptr && approx(b->data.s, 50.0),
          "integrasi manual: R002 S = 0.5*0 + 0.5*100 = 50");
}

void testRealDataset(const std::string& datasetPath) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(datasetPath, list);
    check(report.success && list.count() == 30,
          "integrasi dataset nyata: 30 record termuat");

    std::string message;
    check(k07::computeAllScores(list, message),
          "integrasi dataset nyata: M1+M2+S berhasil dihitung");

    bool allScored = true;
    bool formulaConsistent = true;
    int validCount = 0;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        const k07::Candidate& candidate = current->data;
        if (candidate.status != k07::Status::Valid) {
            continue;
        }
        ++validCount;
        if (!(candidate.s >= 0.0 && candidate.s <= 100.0 &&
              candidate.m1 >= 0.0 && candidate.m1 <= 100.0 &&
              candidate.m2 >= 0.0 && candidate.m2 <= 100.0)) {
            allScored = false;
        }
        if (!approx(candidate.s, 0.50 * candidate.m1 + 0.50 * candidate.m2,
                    1e-9)) {
            formulaConsistent = false;
        }
    }
    check(validCount == 30, "integrasi dataset nyata: 30 record VALID");
    check(allScored, "integrasi dataset nyata: semua skor berada pada 0..100");
    check(formulaConsistent,
          "integrasi dataset nyata: S = 0.50*M1 + 0.50*M2 konsisten");

    const k07::Node* r001 = list.findById("R001");
    check(r001 != nullptr && approx(r001->data.m1, 61.3848234522, 1e-6) &&
              approx(r001->data.m2, 54.5704707170, 1e-6),
          "integrasi dataset nyata: R001 M1/M2 sesuai tahap 06-07");
    check(r001 != nullptr && approx(r001->data.s, 57.9776470846, 1e-6),
          "integrasi dataset nyata: R001 S = 57.9776");
}

void testRecomputeBeforeRanking(const std::string& datasetPath) {
    k07::LinkedList list;
    k07::loadCsvIntoList(datasetPath, list);
    std::string message;
    k07::computeAllScores(list, message);

    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        current->data.m1 = 0.0;
        current->data.m2 = 0.0;
        current->data.s = 0.0;
    }
    const std::vector<k07::Node*> staleRefs = k07::buildRanking(list);
    check(staleRefs.front()->data.idRute == "R001",
          "recompute: skor lama 0 membuat ranking seri menurut ID");

    check(k07::computeAllScores(list, message),
          "recompute: skor dihitung ulang sebelum ranking");
    const std::vector<k07::Node*> freshRefs = k07::buildRanking(list);

    bool descending = true;
    for (std::size_t i = 1; i < freshRefs.size(); ++i) {
        if (freshRefs[i - 1]->data.s < freshRefs[i]->data.s) {
            descending = false;
        }
    }
    check(descending, "recompute: ranking baru terurut S menurun");
    check(freshRefs.front()->data.s > 0.0,
          "recompute: skor puncak kembali positif setelah dihitung ulang");

    const k07::Node* r001 = list.findById("R001");
    check(r001 != nullptr && approx(r001->data.s, 57.9776470846, 1e-6),
          "recompute: nilai S R001 pulih setelah dihitung ulang");
}

void testNonValidExcluded(const std::string& datasetPath) {
    k07::LinkedList list;
    k07::loadCsvIntoList(datasetPath, list);

    k07::Candidate invalid = scoredCandidate("R900", 99.0, 99.0);
    invalid.status = k07::Status::Invalid;
    invalid.alasanStatus = "INVALID; uji";
    list.append(invalid);

    k07::Candidate incomplete = scoredCandidate("R901", 88.0, 88.0);
    incomplete.status = k07::Status::DataIncomplete;
    incomplete.alasanStatus = "DATA_INCOMPLETE; uji";
    list.append(incomplete);

    std::string message;
    check(k07::computeAllScores(list, message),
          "integrasi non-VALID: perhitungan tetap berhasil");

    const k07::Node* invalidNode = list.findById("R900");
    const k07::Node* incompleteNode = list.findById("R901");
    check(invalidNode != nullptr && approx(invalidNode->data.s, 0.0) &&
              approx(invalidNode->data.m1, 0.0) &&
              approx(invalidNode->data.m2, 0.0),
          "integrasi non-VALID: INVALID tidak mendapat skor akhir");
    check(incompleteNode != nullptr && approx(incompleteNode->data.s, 0.0),
          "integrasi non-VALID: DATA_INCOMPLETE tidak mendapat skor akhir");

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    bool excludedFromRanking = true;
    for (const k07::Node* node : refs) {
        if (node->data.idRute == "R900" || node->data.idRute == "R901") {
            excludedFromRanking = false;
        }
    }
    check(excludedFromRanking,
          "integrasi non-VALID: INVALID/DATA_INCOMPLETE tidak diranking");

    std::ostringstream out;
    k07::printExcludedReasons(out, list);
    const std::string text = out.str();
    check(text.find("R900") != std::string::npos &&
              text.find("INVALID") != std::string::npos &&
              text.find("tidak dihitung dan tidak diranking") !=
                  std::string::npos,
          "integrasi non-VALID: alasan tidak diranking ditampilkan");
}

void testPrintScoreTable(const std::string& datasetPath) {
    k07::LinkedList list;
    k07::loadCsvIntoList(datasetPath, list);
    std::string message;
    k07::computeAllScores(list, message);

    std::ostringstream out;
    k07::printScoreTable(out, list);
    const std::string text = out.str();
    check(text.find("skor_jarak") != std::string::npos &&
              text.find("M1") != std::string::npos &&
              text.find("M2") != std::string::npos &&
              text.find("S") != std::string::npos,
          "tabel skor: header komponen dan skor akhir tampil");
    check(text.find("R001") != std::string::npos &&
              text.find("57.98") != std::string::npos,
          "tabel skor: R001 dengan S 57.98 tampil");

    std::ostringstream rankingOut;
    k07::printDetailedRanking(rankingOut, list);
    const std::string rankingText = rankingOut.str();
    check(rankingText.find("Peringkat") != std::string::npos &&
              rankingText.find("1 | ") != std::string::npos,
          "ranking detail: kolom urutan tampil");
    check(rankingText.find("R001") != std::string::npos &&
              rankingText.find("57.98") != std::string::npos,
          "ranking detail: komponen R001 dan S tampil");
}

void testTieBreakStable(const std::string& datasetPath) {
    k07::LinkedList list;
    k07::loadCsvIntoList(datasetPath, list);
    std::string message;
    k07::computeAllScores(list, message);

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    int indexR005 = -1;
    int indexR023 = -1;
    for (std::size_t i = 0; i < refs.size(); ++i) {
        if (refs[i]->data.idRute == "R005") {
            indexR005 = static_cast<int>(i);
        }
        if (refs[i]->data.idRute == "R023") {
            indexR023 = static_cast<int>(i);
        }
    }
    check(indexR005 >= 0 && indexR023 >= 0 && indexR005 < indexR023,
          "tie-break: R005 tetap sebelum R023 saat metrik identik");
}

}

int main(int argc, char* argv[]) {
    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testWeightTotal();
    testEmptyList();
    testManualFinalScore();
    testRealDataset(datasetPath);
    testRecomputeBeforeRanking(datasetPath);
    testNonValidExcluded(datasetPath);
    testPrintScoreTable(datasetPath);
    testTieBreakStable(datasetPath);

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
