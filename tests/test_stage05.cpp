#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"
#include "../src/ranking.h"
#include "../src/search.h"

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

k07::RawCandidateFields validRaw(const std::string& id,
                                 const std::string& name = "Koridor Uji") {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = name;
    raw.jarakKm = "10.0";
    raw.waktuTempuhMenit = "20.0";
    raw.tingkatKemacetan = "2";
    raw.kapasitasPenumpang = "40";
    raw.penumpangAktual = "28";
    raw.frekuensiPerHari = "10";
    raw.dataOrigin = "SYNTHETIC";
    raw.seed = "42";
    return raw;
}

k07::Candidate scoredCandidate(const std::string& id, double s, double m1,
                               double m2,
                               const std::string& name = "Koridor Uji") {
    k07::Candidate candidate = k07::buildCandidate(validRaw(id, name));
    candidate.s = s;
    candidate.m1 = m1;
    candidate.m2 = m2;
    return candidate;
}

std::vector<std::string> refIds(const std::vector<k07::Node*>& refs) {
    std::vector<std::string> ids;
    for (const k07::Node* node : refs) {
        ids.push_back(node->data.idRute);
    }
    return ids;
}

std::vector<std::string> listIds(const k07::LinkedList& list) {
    std::vector<std::string> ids;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        ids.push_back(current->data.idRute);
    }
    return ids;
}

int indexOf(const std::vector<k07::Node*>& refs, const std::string& id) {
    for (std::size_t i = 0; i < refs.size(); ++i) {
        if (refs[i]->data.idRute == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void testRankingEmpty() {
    k07::LinkedList list;
    std::vector<k07::Node*> refs = k07::buildRanking(list);
    check(refs.empty(), "ranking kosong: hasil kosong");

    k07::selectionSortRanking(refs);
    check(refs.empty(), "ranking kosong: Selection Sort aman tanpa elemen");

    std::ostringstream out;
    k07::printRanking(out, list);
    check(out.str().find("tidak ada record VALID") != std::string::npos,
          "ranking kosong: pesan informatif ditampilkan");
}

void testRankingSingle() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 55.0, 50.0, 60.0));
    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    check(refs.size() == 1 && refs[0]->data.idRute == "R001",
          "ranking satu elemen: satu node benar");
}

void testRankingReverseOrder() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 10.0, 10.0, 10.0));
    list.append(scoredCandidate("R002", 30.0, 30.0, 30.0));
    list.append(scoredCandidate("R003", 20.0, 20.0, 20.0));

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    const std::vector<std::string> expected = {"R002", "R003", "R001"};
    check(refIds(refs) == expected,
          "ranking urutan terbalik: S menurun R002>R003>R001");
}

void testRankingTieBreakM1() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 80.0, 40.0, 90.0));
    list.append(scoredCandidate("R002", 80.0, 60.0, 10.0));

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    const std::vector<std::string> expected = {"R002", "R001"};
    check(refIds(refs) == expected,
          "tie-break: S sama, M1 lebih tinggi menang (R002)");
}

void testRankingTieBreakM2() {
    k07::LinkedList list;
    list.append(scoredCandidate("R003", 70.0, 50.0, 20.0));
    list.append(scoredCandidate("R004", 70.0, 50.0, 30.0));

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    const std::vector<std::string> expected = {"R004", "R003"};
    check(refIds(refs) == expected,
          "tie-break: S dan M1 sama, M2 lebih tinggi menang (R004)");
}

void testRankingTieBreakId() {
    k07::LinkedList list;
    list.append(scoredCandidate("R006", 60.0, 60.0, 60.0));
    list.append(scoredCandidate("R002", 60.0, 60.0, 60.0));
    list.append(scoredCandidate("R004", 60.0, 60.0, 60.0));

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    const std::vector<std::string> expected = {"R002", "R004", "R006"};
    check(refIds(refs) == expected,
          "tie-break: S/M1/M2 sama, id_rute menaik (R002,R004,R006)");
}

void testRankingExcludesNonValid() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 50.0, 50.0, 50.0));

    k07::Candidate incomplete = scoredCandidate("R002", 99.0, 99.0, 99.0);
    incomplete.status = k07::Status::DataIncomplete;
    list.append(incomplete);

    k07::Candidate invalid = scoredCandidate("R003", 99.0, 99.0, 99.0);
    invalid.status = k07::Status::Invalid;
    list.append(invalid);

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    check(refs.size() == 1 && refs[0]->data.idRute == "R001",
          "ranking filter: hanya record VALID yang diranking");
}

void testRankingKeepsListOrder() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 10.0, 10.0, 10.0));
    list.append(scoredCandidate("R002", 30.0, 30.0, 30.0));
    list.append(scoredCandidate("R003", 20.0, 20.0, 20.0));

    const std::vector<std::string> before = listIds(list);
    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    const std::vector<std::string> after = listIds(list);

    check(before == after,
          "pointer swap: urutan master linked list tidak berubah");
    check(refs[0] == list.findById("R002") &&
              refs[2] == list.findById("R001"),
          "pointer swap: referensi ranking menunjuk node yang sama");
}

void testRankingRealDataset(const std::string& datasetPath) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(datasetPath, list);
    check(report.success && list.count() == 30,
          "ranking dataset nyata: 30 record termuat");

    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    check(refs.size() == 30, "ranking dataset nyata: 30 record VALID");

    bool scoresZero = true;
    for (const k07::Node* node : refs) {
        if (node->data.s != 0.0 || node->data.m1 != 0.0 ||
            node->data.m2 != 0.0) {
            scoresZero = false;
        }
    }
    check(scoresZero, "ranking dataset nyata: skor masih 0 (M1/M2 tahap 06-07)");

    check(refs.front()->data.idRute == "R001" &&
              refs.back()->data.idRute == "R030",
          "ranking dataset nyata: tie-break ID menaik R001..R030");
    check(indexOf(refs, "R005") < indexOf(refs, "R023"),
          "ranking dataset nyata: R005 sebelum R023 saat seri");
}

void testSearchEmpty() {
    k07::LinkedList list;
    check(k07::linearSearchById(list, "R001").empty(),
          "search kosong: ID tidak ditemukan");
    check(k07::linearSearchByName(list, "Koridor").empty(),
          "search kosong: nama tidak ditemukan");
    check(k07::linearSearchByKeyword(list, "R001").empty(),
          "search kosong: kata kunci tidak ditemukan");

    std::ostringstream out;
    k07::printSearchResults(out, {}, "R001");
    check(out.str().find("Tidak ada rute") != std::string::npos,
          "search kosong: pesan tidak ditemukan ditampilkan");
}

void testSearchSingle() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 0.0, 0.0, 0.0, "Koridor Cendana"));

    check(k07::linearSearchById(list, "R001").size() == 1,
          "search satu: ID persis ditemukan");
    check(k07::linearSearchById(list, "r001").size() == 1,
          "search satu: ID case-insensitive ditemukan");
    check(k07::linearSearchByName(list, "cendana").size() == 1,
          "search satu: substring nama ditemukan");
    check(k07::linearSearchByName(list, "CENDANA").size() == 1,
          "search satu: substring nama case-insensitive ditemukan");
    check(k07::linearSearchByKeyword(list, "cendana").size() == 1,
          "search satu: kata kunci nama ditemukan");
    check(k07::linearSearchByKeyword(list, "R001").size() == 1,
          "search satu: kata kunci ID ditemukan");
    check(k07::linearSearchById(list, "R999").empty(),
          "search satu: ID lain tidak ditemukan");
    check(k07::linearSearchByName(list, "zzz").empty(),
          "search satu: nama lain tidak ditemukan");
}

void testSearchEmptyKeyword() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 0.0, 0.0, 0.0, "Koridor Cendana"));
    list.append(scoredCandidate("R002", 0.0, 0.0, 0.0, "Koridor Beringin"));
    check(k07::linearSearchByName(list, "").size() == 2,
          "search kata kunci kosong: semua nama cocok");
}

void testSearchIdAndName() {
    k07::LinkedList list;
    list.append(scoredCandidate("R001", 0.0, 0.0, 0.0, "Koridor Cendana"));
    list.append(scoredCandidate("R002", 0.0, 0.0, 0.0, "Koridor Beringin"));

    const std::vector<k07::Node*> byName =
        k07::linearSearchByKeyword(list, "beringin");
    check(byName.size() == 1 && byName[0]->data.idRute == "R002",
          "search gabungan: nama menemukan R002");
    const std::vector<k07::Node*> byId =
        k07::linearSearchByKeyword(list, "R001");
    check(byId.size() == 1 && byId[0]->data.idRute == "R001",
          "search gabungan: ID menemukan R001");
}

void testSearchRealDataset(const std::string& datasetPath) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(datasetPath, list);
    check(report.success, "search dataset nyata: dataset termuat");

    const std::vector<k07::Node*> byId =
        k07::linearSearchById(list, "R005");
    check(byId.size() == 1 && byId[0]->data.idRute == "R005",
          "search dataset nyata: R005 ditemukan tepat satu");

    const std::vector<k07::Node*> byName =
        k07::linearSearchByName(list, "Koridor");
    check(byName.size() == 30,
          "search dataset nyata: semua 30 nama mengandung 'Koridor'");

    check(k07::linearSearchByKeyword(list, "tidakada").empty(),
          "search dataset nyata: kata kunci asing tidak ditemukan");
}

void testSearchIncludesNonValid() {
    k07::LinkedList list;
    k07::Candidate invalid = scoredCandidate("R900", 0.0, 0.0, 0.0);
    invalid.status = k07::Status::Invalid;
    list.append(invalid);
    check(k07::linearSearchById(list, "R900").size() == 1,
          "search mencakup semua record tersimpan termasuk INVALID");
}

}

int main(int argc, char* argv[]) {
    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testRankingEmpty();
    testRankingSingle();
    testRankingReverseOrder();
    testRankingTieBreakM1();
    testRankingTieBreakM2();
    testRankingTieBreakId();
    testRankingExcludesNonValid();
    testRankingKeepsListOrder();
    testRankingRealDataset(datasetPath);
    testSearchEmpty();
    testSearchSingle();
    testSearchEmptyKeyword();
    testSearchIdAndName();
    testSearchRealDataset(datasetPath);
    testSearchIncludesNonValid();

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
