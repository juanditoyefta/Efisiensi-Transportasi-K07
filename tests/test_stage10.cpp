#include "../src/action_history.h"
#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"
#include "../src/m1.h"
#include "../src/m2.h"
#include "../src/ranking.h"
#include "../src/scoring.h"
#include "../src/search.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

int checks = 0;
int failures = 0;

const std::string kHeader =
    "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,"
    "kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed\n";

const std::string kBase = "/tmp/opencode/k07_stage10_";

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

k07::Candidate mk(const std::string& id,
                  const std::string& name = "Koridor Uji",
                  const std::string& jarak = "10.0",
                  const std::string& waktu = "20.0",
                  const std::string& macet = "2",
                  const std::string& kapasitas = "40",
                  const std::string& penumpang = "28",
                  const std::string& frekuensi = "10") {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = name;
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

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary);
    out << content;
}

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream content;
    content << in.rdbuf();
    return content.str();
}

std::vector<std::string> idsOf(const k07::LinkedList& list) {
    std::vector<std::string> ids;
    for (const k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        ids.push_back(current->data.idRute);
    }
    return ids;
}

k07::Node* findNode(const k07::LinkedList& list, const std::string& id) {
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.idRute == id) {
            return current;
        }
    }
    return nullptr;
}

bool sameRecord(const k07::Candidate& left, const k07::Candidate& right) {
    return left.idRute == right.idRute && left.namaRute == right.namaRute &&
           approx(left.jarakKm, right.jarakKm, 1e-12) &&
           approx(left.waktuTempuhMenit, right.waktuTempuhMenit, 1e-12) &&
           left.tingkatKemacetan == right.tingkatKemacetan &&
           left.kapasitasPenumpang == right.kapasitasPenumpang &&
           left.penumpangAktual == right.penumpangAktual &&
           left.frekuensiPerHari == right.frekuensiPerHari &&
           left.dataOrigin == right.dataOrigin && left.seed == right.seed &&
           left.status == right.status;
}

bool sameList(const k07::LinkedList& left, const k07::LinkedList& right) {
    if (left.count() != right.count()) {
        return false;
    }
    const k07::Node* a = left.head();
    const k07::Node* b = right.head();
    while (a != nullptr && b != nullptr) {
        if (!sameRecord(a->data, b->data)) {
            return false;
        }
        a = a->next;
        b = b->next;
    }
    return a == nullptr && b == nullptr;
}

void testDatasetIntegrity(const std::string& path) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(path, list);

    check(report.success && list.count() == 30 && report.issues.empty(),
          "DS-01 dataset termuat tepat 30 record tanpa issue");

    std::vector<std::string> ids;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        ids.push_back(current->data.idRute);
    }
    bool unique = true;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        for (std::size_t j = i + 1; j < ids.size(); ++j) {
            if (ids[i] == ids[j]) {
                unique = false;
            }
        }
    }
    check(unique && ids.size() == 30, "DS-02 tepat 30 ID unik");

    bool allValid = true;
    bool allSynthetic = true;
    bool allSeed42 = true;
    double minJarak = std::numeric_limits<double>::infinity();
    double maxJarak = -std::numeric_limits<double>::infinity();
    double minWaktu = std::numeric_limits<double>::infinity();
    double maxWaktu = -std::numeric_limits<double>::infinity();
    int minKapasitas = std::numeric_limits<int>::max();
    int maxKapasitas = std::numeric_limits<int>::min();
    int minPenumpang = std::numeric_limits<int>::max();
    int maxPenumpang = std::numeric_limits<int>::min();
    int minFrekuensi = std::numeric_limits<int>::max();
    int maxFrekuensi = std::numeric_limits<int>::min();
    int congestion[5] = {0, 0, 0, 0, 0};
    int overCapacity = 0;

    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        const k07::Candidate& c = current->data;
        allValid = allValid && c.status == k07::Status::Valid;
        allSynthetic = allSynthetic && c.dataOrigin == "SYNTHETIC";
        allSeed42 = allSeed42 && c.seed == 42;
        minJarak = std::fmin(minJarak, c.jarakKm);
        maxJarak = std::fmax(maxJarak, c.jarakKm);
        minWaktu = std::fmin(minWaktu, c.waktuTempuhMenit);
        maxWaktu = std::fmax(maxWaktu, c.waktuTempuhMenit);
        minKapasitas = std::min(minKapasitas, c.kapasitasPenumpang);
        maxKapasitas = std::max(maxKapasitas, c.kapasitasPenumpang);
        minPenumpang = std::min(minPenumpang, c.penumpangAktual);
        maxPenumpang = std::max(maxPenumpang, c.penumpangAktual);
        minFrekuensi = std::min(minFrekuensi, c.frekuensiPerHari);
        maxFrekuensi = std::max(maxFrekuensi, c.frekuensiPerHari);
        if (c.tingkatKemacetan >= 0 && c.tingkatKemacetan <= 4) {
            ++congestion[c.tingkatKemacetan];
        }
        if (c.penumpangAktual > c.kapasitasPenumpang) {
            ++overCapacity;
        }
    }

    check(allValid, "DS-03 seluruh 30 record berstatus VALID");
    check(allSynthetic, "DS-04 data_origin SYNTHETIC pada 30/30 record");
    check(allSeed42, "DS-05 seed 42 pada 30/30 record");
    check(approx(minJarak, 4.9) && approx(maxJarak, 78.6),
          "DS-06 rentang jarak aktual 4.9 sampai 78.6 km");
    check(approx(minWaktu, 20.5) && approx(maxWaktu, 113.2),
          "DS-07 rentang waktu aktual 20.5 sampai 113.2 menit");
    check(minKapasitas == 15 && maxKapasitas == 87,
          "DS-08 rentang kapasitas aktual 15 sampai 87");
    check(minPenumpang == 10 && maxPenumpang == 68,
          "DS-09 rentang penumpang aktual 10 sampai 68");
    check(minFrekuensi == 1 && maxFrekuensi == 21,
          "DS-10 rentang frekuensi aktual 1 sampai 21");
    check(congestion[0] == 2 && congestion[1] == 6 && congestion[2] == 10 &&
              congestion[3] == 8 && congestion[4] == 4,
          "DS-11 distribusi kemacetan level 0-4 = 2/6/10/8/4");
    check(overCapacity == 10,
          "DS-12 sepuluh record over-capacity tetap VALID");

    const k07::Node* r005 = findNode(list, "R005");
    const k07::Node* r023 = findNode(list, "R023");
    check(r005 != nullptr && r023 != nullptr &&
              approx(r005->data.jarakKm, r023->data.jarakKm) &&
              approx(r005->data.waktuTempuhMenit, r023->data.waktuTempuhMenit) &&
              r005->data.tingkatKemacetan == r023->data.tingkatKemacetan &&
              r005->data.kapasitasPenumpang == r023->data.kapasitasPenumpang &&
              r005->data.penumpangAktual == r023->data.penumpangAktual &&
              r005->data.frekuensiPerHari == r023->data.frekuensiPerHari,
          "DS-13 R005 dan R023 identik pada semua indikator (tie-break)");
}

void testValidation() {
    check(mk("R001").status == k07::Status::Valid,
          "VL-01 record lengkap dan wajar berstatus VALID");

    check(mk("R002", "Koridor", "-").status == k07::Status::DataIncomplete,
          "VL-02 jarak '-' menjadi DATA_INCOMPLETE, bukan 0");
    check(mk("", "Koridor").status == k07::Status::DataIncomplete,
          "VL-03 id_rute kosong menjadi DATA_INCOMPLETE");
    check(mk("R003", "N/A").status == k07::Status::DataIncomplete,
          "VL-04 nama 'N/A' menjadi DATA_INCOMPLETE");
    check(mk("R004", "Koridor", "unknown").status ==
              k07::Status::DataIncomplete,
          "VL-05 jarak 'unknown' menjadi DATA_INCOMPLETE");
    check(mk("R005", "Koridor", "abc").status == k07::Status::DataIncomplete,
          "VL-06 jarak tidak dapat diparse menjadi DATA_INCOMPLETE");
    check(mk("R006", "Koridor", "10.0", "20.0", "2.5").status ==
              k07::Status::DataIncomplete,
          "VL-07 kemacetan non-integer menjadi DATA_INCOMPLETE");

    check(mk("R010", "Koridor", "0").status == k07::Status::Invalid,
          "VL-08 jarak 0 menjadi INVALID");
    check(mk("R011", "Koridor", "-1").status == k07::Status::Invalid,
          "VL-09 jarak negatif menjadi INVALID");
    check(mk("R012", "Koridor", "10.0", "0").status == k07::Status::Invalid,
          "VL-10 waktu 0 menjadi INVALID");
    check(mk("R013", "Koridor", "10.0", "20.0", "5").status ==
              k07::Status::Invalid,
          "VL-11 kemacetan 5 di luar 0-4 menjadi INVALID");
    check(mk("R014", "Koridor", "10.0", "20.0", "-1").status ==
              k07::Status::Invalid,
          "VL-12 kemacetan -1 menjadi INVALID");
    check(mk("R015", "Koridor", "10.0", "20.0", "2", "0").status ==
              k07::Status::Invalid,
          "VL-13 kapasitas 0 menjadi INVALID");
    check(mk("R016", "Koridor", "10.0", "20.0", "2", "40", "-1").status ==
              k07::Status::Invalid,
          "VL-14 penumpang negatif menjadi INVALID");
    check(mk("R017", "Koridor", "10.0", "20.0", "2", "40", "28", "0").status ==
              k07::Status::Invalid,
          "VL-15 frekuensi 0 menjadi INVALID");
    check(mk("R018", "Koridor", "10.0", "20.0", "2", "40", "100").status ==
              k07::Status::Valid,
          "VL-16 penumpang melebihi kapasitas tetap VALID");

    check(mk("R020", "Koridor", "0.0001").status == k07::Status::Valid,
          "VL-17 batas jarak > 0 sangat kecil tetap VALID");
    check(mk("R021", "Koridor", "10.0", "0.0001").status == k07::Status::Valid,
          "VL-18 batas waktu > 0 sangat kecil tetap VALID");
    check(mk("R022", "Koridor", "10.0", "20.0", "0").status ==
              k07::Status::Valid,
          "VL-19 batas kemacetan level 0 VALID");
    check(mk("R023", "Koridor", "10.0", "20.0", "4").status ==
              k07::Status::Valid,
          "VL-20 batas kemacetan level 4 VALID");
    check(mk("R024", "Koridor", "10.0", "20.0", "2", "1", "0", "1").status ==
              k07::Status::Valid,
          "VL-21 batas kapasitas 1, penumpang 0, frekuensi 1 VALID");
}

void testLinkedListAndPointers() {
    k07::LinkedList list;
    check(list.empty() && list.count() == 0 && list.head() == nullptr &&
              list.tail() == nullptr,
          "LL-01 list kosong: head/tail null dan count 0");
    check(list.findById("R001") == nullptr, "LL-02 findById pada list kosong null");
    check(!list.removeHead() && !list.removeTail(),
          "LL-03 removeHead/removeTail pada list kosong mengembalikan false");
    check(!list.removeById("R001"),
          "LL-04 removeById ID tidak ada mengembalikan false");

    check(list.append(mk("R001")) != nullptr &&
              list.append(mk("R002")) != nullptr &&
              list.append(mk("R003")) != nullptr,
          "LL-05 append tiga node berhasil");
    check(list.count() == 3 && list.head()->data.idRute == "R001" &&
              list.tail()->data.idRute == "R003" &&
              list.tail()->next == nullptr,
          "LL-06 head/tail/count konsisten setelah append");

    int traversed = 0;
    bool chainValid = true;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        ++traversed;
    }
    chainValid = traversed == list.count();
    check(chainValid, "LL-07 traversal pointer mencapai seluruh node sesuai count");

    check(list.findById("R002") != nullptr &&
              list.findById("R002")->data.idRute == "R002",
          "LL-08 findById menemukan node yang ada");
    check(list.findById("R999") == nullptr,
          "LL-09 findById ID tidak ada mengembalikan null");

    check(list.append(mk("R002")) == nullptr && list.count() == 3,
          "LL-10 append ID duplikat ditolak tanpa menambah count");
    check(list.prepend(mk("R000")) != nullptr &&
              list.head()->data.idRute == "R000" && list.count() == 4 &&
              list.tail()->data.idRute == "R003",
          "LL-11 prepend menaruh node di head, tail tetap");
    check(list.prepend(mk("R001")) == nullptr && list.count() == 4,
          "LL-12 prepend ID duplikat ditolak");

    k07::Candidate changed = mk("R002", "Koridor Baru", "15.5");
    check(list.updateById("R002", changed) == k07::UpdateResult::Updated &&
              list.findById("R002")->data.namaRute == "Koridor Baru" &&
              approx(list.findById("R002")->data.jarakKm, 15.5),
          "LL-13 updateById memperbarui field record");
    check(list.updateById("R999", changed) == k07::UpdateResult::NotFound,
          "LL-14 updateById ID tidak ada mengembalikan NotFound");
    const k07::Candidate clashing = mk("R003");
    check(list.updateById("R002", clashing) == k07::UpdateResult::DuplicateId &&
              list.findById("R002")->data.idRute == "R002",
          "LL-15 updateById ke ID lain yang sudah ada ditolak DuplicateId");

    check(list.removeById("R000") && list.count() == 3 &&
              list.head()->data.idRute == "R001",
          "LL-16 removeById head memperbarui head");
    check(list.removeById("R003") && list.count() == 2 &&
              list.tail()->data.idRute == "R002" && list.tail()->next == nullptr,
          "LL-17 removeById tail memperbarui tail");
    check(!list.removeById("R003"), "LL-18 removeById node yang sudah dihapus false");

    check(list.removeHead() && list.head()->data.idRute == "R002",
          "LL-19 removeHead memindahkan head");
    check(list.removeTail() && list.empty(),
          "LL-20 removeTail pada node terakhir mengosongkan list");

    k07::LinkedList moved;
    moved.append(mk("R100"));
    moved.append(mk("R101"));
    k07::LinkedList target = std::move(moved);
    check(moved.empty() && moved.head() == nullptr && target.count() == 2 &&
              target.head()->data.idRute == "R100",
          "LL-21 move memindahkan kepemilikan pointer tanpa duplikasi");
    target.clear();
    check(target.empty() && target.count() == 0,
          "LL-22 clear mengosongkan seluruh node");
}

void testCaseInsensitiveIds() {
    k07::LinkedList list;
    list.append(mk("R001"));

    check(list.findById("r001") != nullptr &&
              list.findById("r001")->data.idRute == "R001",
          "LL-23 findById case-insensitive menemukan R001 via r001");
    check(list.append(mk("r001")) == nullptr && list.count() == 1,
          "LL-24 append ID beda kapitalisasi ditolak");
    check(list.prepend(mk("R001")) == nullptr && list.count() == 1,
          "LL-25 prepend ID beda kapitalisasi ditolak");

    const k07::Candidate renamed = mk("r001", "Koridor Baru", "15.5");
    check(list.updateById("R001", renamed) == k07::UpdateResult::Updated &&
              list.findById("r001") != nullptr &&
              list.findById("r001")->data.namaRute == "Koridor Baru",
          "LL-26 updateById target case-insensitive, ubah kapitalisasi ID diizinkan");

    list.append(mk("R002"));
    const k07::Candidate clash = mk("r002");
    check(list.updateById("r001", clash) == k07::UpdateResult::DuplicateId,
          "LL-27 updateById ke ID lain yang sama case-insensitive ditolak");

    check(list.removeById("r002") && list.count() == 1 &&
              list.findById("R002") == nullptr,
          "LL-28 removeById case-insensitive menghapus R002 via r002");

    const std::string path = kBase + "case_duplicate.csv";
    k07::LinkedList guard;
    guard.append(mk("R900"));
    writeFile(path, kHeader +
                        "R723,Koridor Satu,10.0,20.0,2,40,28,10,"
                        "SYNTHETIC,42\n" +
                        "r723,Koridor Dua,12.0,22.0,2,40,28,10,"
                        "SYNTHETIC,42\n");
    const k07::LoadReport report = k07::loadCsvIntoList(path, guard);
    check(!report.success && report.issues.size() == 1 &&
              report.issues[0].lineNumber == 3 &&
              report.issues[0].status == k07::Status::Invalid &&
              guard.count() == 1 && guard.findById("R900") != nullptr,
          "FL-15 muat ID beda kapitalisasi dianggap duplikat, data lama tetap");
}

void testM1(const std::string& path) {
    check(approx(k07::m1WeightTotal(), 1.0),
          "M1-01 total bobot M1 = 0.35+0.40+0.25 = 1");

    double score = -1.0;
    check(k07::costScore(0.0, 0.0, 100.0, score) && approx(score, 100.0),
          "M1-02 COST nilai minimum mendapat skor 100");
    check(k07::costScore(100.0, 0.0, 100.0, score) && approx(score, 0.0),
          "M1-03 COST nilai maksimum mendapat skor 0");
    check(k07::costScore(50.0, 0.0, 100.0, score) && approx(score, 50.0),
          "M1-04 COST nilai tengah mendapat skor 50");
    check(k07::costScore(5.0, 5.0, 5.0, score) && approx(score, 50.0),
          "M1-05 COST max==min menghasilkan skor 50");
    check(!k07::costScore(5.0, 10.0, 0.0, score),
          "M1-06 COST rentang terbalik ditolak");

    check(k07::ordinalCostScore(0, score) && approx(score, 100.0) &&
              k07::ordinalCostScore(1, score) && approx(score, 75.0) &&
              k07::ordinalCostScore(2, score) && approx(score, 50.0) &&
              k07::ordinalCostScore(3, score) && approx(score, 25.0) &&
              k07::ordinalCostScore(4, score) && approx(score, 0.0),
          "M1-07 ordinal COST level 0-4 = 100/75/50/25/0");
    check(!k07::ordinalCostScore(5, score) && !k07::ordinalCostScore(-1, score),
          "M1-08 ordinal COST level di luar 0-4 ditolak");

    k07::LinkedList list;
    const k07::LoadReport load = k07::loadCsvIntoList(path, list);
    std::string message;
    check(load.success && k07::computeM1(list, message),
          "M1-09 computeM1 berhasil pada dataset 30 record VALID");
    const k07::Node* r001 = findNode(list, "R001");
    check(r001 != nullptr && approx(r001->data.scoreJarak, 92.5373134328, 1e-6) &&
              approx(r001->data.scoreWaktu, 72.4919093851, 1e-6) &&
              approx(r001->data.scoreKemacetan, 0.0) &&
              approx(r001->data.m1, 61.3848234555, 1e-6),
          "M1-10 contoh manual R001 (dataset seed 42) sesuai");

    k07::LinkedList flat;
    flat.append(mk("F1", "Flat", "10.0", "20.0", "2", "40", "28", "10"));
    flat.append(mk("F2", "Flat", "10.0", "20.0", "4", "40", "28", "10"));
    check(k07::computeM1(flat, message),
          "M1-11 computeM1 berhasil saat jarak dan waktu identik");
    check(findNode(flat, "F1") != nullptr &&
              approx(findNode(flat, "F1")->data.scoreJarak, 50.0) &&
              approx(findNode(flat, "F1")->data.scoreWaktu, 50.0) &&
              findNode(flat, "F2") != nullptr &&
              approx(findNode(flat, "F2")->data.scoreJarak, 50.0) &&
              approx(findNode(flat, "F2")->data.scoreWaktu, 50.0),
          "M1-12 max==min jarak/waktu menghasilkan skor 50");

    k07::LinkedList empty;
    check(!k07::computeM1(empty, message) &&
              message.find("Tidak ada record VALID") != std::string::npos,
          "M1-13 computeM1 pada list kosong ditolak dengan pesan");

    k07::LinkedList withInvalid;
    withInvalid.append(mk("V1", "Valid", "10.0", "20.0", "2", "40", "28",
                          "10"));
    withInvalid.append(mk("V2", "Valid", "20.0", "40.0", "4", "40", "28",
                          "10"));
    k07::Candidate bad = mk("I2", "Invalid", "1000.0", "2000.0", "0", "40", "28",
                            "10");
    bad.status = k07::Status::Invalid;
    withInvalid.append(bad);
    check(k07::computeM1(withInvalid, message),
          "M1-14 computeM1 mengabaikan record non-VALID");
    check(findNode(withInvalid, "V1") != nullptr &&
              approx(findNode(withInvalid, "V1")->data.scoreJarak, 100.0) &&
              approx(findNode(withInvalid, "V1")->data.scoreWaktu, 100.0) &&
              findNode(withInvalid, "V2") != nullptr &&
              approx(findNode(withInvalid, "V2")->data.scoreJarak, 0.0) &&
              approx(findNode(withInvalid, "V2")->data.scoreWaktu, 0.0),
          "M1-15 min/max normalisasi hanya memakai record VALID");
}

void testM2(const std::string& path) {
    check(approx(k07::m2WeightTotal(), 1.0),
          "M2-01 total bobot M2 = 0.50+0.30+0.20 = 1");

    double score = -1.0;
    check(k07::benefitScore(0.0, 0.0, 100.0, score) && approx(score, 0.0),
          "M2-02 BENEFIT nilai minimum mendapat skor 0");
    check(k07::benefitScore(100.0, 0.0, 100.0, score) && approx(score, 100.0),
          "M2-03 BENEFIT nilai maksimum mendapat skor 100");
    check(k07::benefitScore(50.0, 0.0, 100.0, score) && approx(score, 50.0),
          "M2-04 BENEFIT nilai tengah mendapat skor 50");
    check(k07::benefitScore(5.0, 5.0, 5.0, score) && approx(score, 50.0),
          "M2-05 BENEFIT max==min menghasilkan skor 50");
    check(!k07::benefitScore(5.0, 10.0, 0.0, score),
          "M2-06 BENEFIT rentang terbalik ditolak");

    double okupansi = -1.0;
    check(k07::occupancyPercent(28, 40, okupansi) && approx(okupansi, 70.0),
          "M2-07 okupansi 28/40 = 70%");
    check(k07::occupancyPercent(0, 40, okupansi) && approx(okupansi, 0.0),
          "M2-08 okupansi penumpang 0 = 0%");
    check(!k07::occupancyPercent(28, 0, okupansi),
          "M2-09 okupansi kapasitas 0 ditolak (cegah bagi nol)");
    check(!k07::occupancyPercent(-1, 40, okupansi),
          "M2-10 okupansi penumpang negatif ditolak");

    check(k07::occupancyScore(70.0, score) && approx(score, 100.0),
          "M2-11 skor okupansi tepat target 70% = 100");
    check(k07::occupancyScore(0.0, score) && approx(score, 0.0),
          "M2-12 skor okupansi 0% = 0");
    check(k07::occupancyScore(140.0, score) && approx(score, 0.0),
          "M2-13 skor okupansi 140% dibatasi 0");
    check(k07::occupancyScore(35.0, score) && approx(score, 50.0),
          "M2-14 skor okupansi 35% = 50");
    check(k07::occupancyScore(105.0, score) && approx(score, 50.0),
          "M2-15 skor okupansi 105% = 50");

    k07::LinkedList list;
    const k07::LoadReport load = k07::loadCsvIntoList(path, list);
    std::string message;
    check(load.success && k07::computeM2(list, message),
          "M2-16 computeM2 berhasil pada dataset 30 record VALID");
    const k07::Node* r001 = findNode(list, "R001");
    check(r001 != nullptr &&
              approx(r001->data.okupansiPersen, 110.3448275862, 1e-6) &&
              approx(r001->data.scoreKapasitas, 59.7222222222, 1e-6) &&
              approx(r001->data.scoreOkupansi, 42.3645320197, 1e-6) &&
              approx(r001->data.scoreFrekuensi, 60.0, 1e-6) &&
              approx(r001->data.m2, 54.5704707170, 1e-6),
          "M2-17 contoh manual R001 (dataset seed 42) sesuai");

    k07::LinkedList flat;
    flat.append(mk("F1", "Flat", "10.0", "20.0", "2", "40", "28", "10"));
    flat.append(mk("F2", "Flat", "10.0", "20.0", "2", "40", "28", "10"));
    check(k07::computeM2(flat, message),
          "M2-18 computeM2 berhasil saat kapasitas dan frekuensi identik");
    check(findNode(flat, "F1") != nullptr &&
              approx(findNode(flat, "F1")->data.scoreKapasitas, 50.0) &&
              approx(findNode(flat, "F1")->data.scoreFrekuensi, 50.0),
          "M2-19 max==min kapasitas/frekuensi menghasilkan skor 50");

    k07::LinkedList empty;
    check(!k07::computeM2(empty, message) &&
              message.find("Tidak ada record VALID") != std::string::npos,
          "M2-20 computeM2 pada list kosong ditolak dengan pesan");
}

void testFinalScoring(const std::string& path) {
    check(approx(k07::finalWeightTotal(), 1.0),
          "SC-01 total bobot akhir = 0.50+0.50 = 1");

    k07::LinkedList list;
    const k07::LoadReport load = k07::loadCsvIntoList(path, list);
    check(load.success, "SC-02 dataset termuat untuk uji skor akhir");

    std::string message;
    check(k07::computeAllScores(list, message),
          "SC-03 computeAllScores berhasil pada 30 record");
    const k07::Node* r001 = findNode(list, "R001");
    check(r001 != nullptr && approx(r001->data.m1, 61.3848234555, 1e-6) &&
              approx(r001->data.m2, 54.5704707170, 1e-6) &&
              approx(r001->data.s, 57.9776470862, 1e-6),
          "SC-04 skor akhir R001 = 0.50*M1 + 0.50*M2 = 57.9776");

    bool formulaHolds = true;
    bool rangeHolds = true;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        const k07::Candidate& c = current->data;
        if (c.status != k07::Status::Valid) {
            continue;
        }
        if (!approx(c.s, 0.5 * c.m1 + 0.5 * c.m2)) {
            formulaHolds = false;
        }
        if (c.m1 < 0.0 || c.m1 > 100.0 || c.m2 < 0.0 || c.m2 > 100.0 ||
            c.s < 0.0 || c.s > 100.0) {
            rangeHolds = false;
        }
    }
    check(formulaHolds, "SC-05 S = 0.50*M1 + 0.50*M2 untuk semua record VALID");
    check(rangeHolds, "SC-06 skor M1/M2/S seluruh record VALID di rentang 0..100");

    std::ostringstream table;
    k07::printScoreTable(table, list);
    check(table.str().find("R001") != std::string::npos &&
              table.str().find("57.98") != std::string::npos,
          "SC-07 tabel skor menampilkan R001 dengan 2 desimal");

    k07::LinkedList mixed;
    mixed.append(mk("V1", "Valid", "10.0", "20.0", "2", "40", "28", "10"));
    k07::Candidate bad = mk("X1", "Invalid", "10.0", "20.0", "2", "40", "28",
                            "10");
    bad.status = k07::Status::Invalid;
    bad.alasanStatus = "INVALID; uji";
    mixed.append(bad);
    check(k07::computeAllScores(mixed, message),
          "SC-08 computeAllScores berhasil pada campuran VALID/INVALID");
    check(findNode(mixed, "V1") != nullptr &&
              findNode(mixed, "V1")->data.s > 0.0 &&
              findNode(mixed, "X1") != nullptr &&
              findNode(mixed, "X1")->data.m1 == 0.0 &&
              findNode(mixed, "X1")->data.m2 == 0.0 &&
              findNode(mixed, "X1")->data.s == 0.0,
          "SC-09 record non-VALID dipaksa m1=m2=s=0 dan tidak dihitung");

    k07::LinkedList empty;
    check(!k07::computeAllScores(empty, message),
          "SC-10 computeAllScores pada list kosong ditolak");
}

void testRankingAndSorting(const std::string& path) {
    k07::LinkedList list;
    k07::loadCsvIntoList(path, list);
    std::vector<std::string> before = idsOf(list);

    std::string message;
    k07::computeAllScores(list, message);
    const std::vector<k07::Node*> refs = k07::buildRanking(list);
    check(refs.size() == 30, "RK-01 ranking berisi tepat 30 record VALID");

    bool ordered = true;
    for (std::size_t i = 0; i + 1 < refs.size(); ++i) {
        if (!k07::rankingPrecedes(refs[i]->data, refs[i + 1]->data)) {
            ordered = false;
        }
    }
    check(ordered, "RK-02 ranking terurut menurun konsisten dengan comparator");

    check(!refs.empty() && refs.front()->data.idRute == "R011" &&
              approx(refs.front()->data.s, 82.3566, 1e-3),
          "RK-03 peringkat pertama R011 dengan S sekitar 82.36");

    int index005 = -1;
    int index023 = -1;
    for (std::size_t i = 0; i < refs.size(); ++i) {
        if (refs[i]->data.idRute == "R005") {
            index005 = static_cast<int>(i);
        }
        if (refs[i]->data.idRute == "R023") {
            index023 = static_cast<int>(i);
        }
    }
    check(index005 >= 0 && index023 >= 0 && index005 < index023,
          "RK-04 tie R005/R023 diurutkan id_rute menaik");

    check(idsOf(list) == before,
          "RK-05 sorting pointer tidak mengubah urutan master linked list");

    k07::Candidate a;
    a.idRute = "A";
    a.s = 80.0;
    a.m1 = 90.0;
    a.m2 = 70.0;
    k07::Candidate b;
    b.idRute = "B";
    b.s = 80.0;
    b.m1 = 85.0;
    b.m2 = 75.0;
    check(k07::rankingPrecedes(a, b),
          "RK-06 tie-break S sama: M1 lebih tinggi didahulukan");
    a.m1 = 80.0;
    a.m2 = 80.0;
    b.m1 = 80.0;
    b.m2 = 70.0;
    check(k07::rankingPrecedes(a, b),
          "RK-07 tie-break S dan M1 sama: M2 lebih tinggi didahulukan");
    a.m2 = 80.0;
    b.m2 = 80.0;
    b.idRute = "A";
    a.idRute = "B";
    check(!k07::rankingPrecedes(a, b),
          "RK-08 tie-break penuh: id_rute menaik menentukan urutan");

    k07::LinkedList filtered;
    filtered.append(mk("V1", "Valid", "10.0", "20.0", "2", "40", "28", "10"));
    k07::Candidate invalidHigh = mk("X1", "Invalid", "10.0", "20.0", "2", "40",
                                    "28", "10");
    invalidHigh.status = k07::Status::Invalid;
    invalidHigh.s = 999.0;
    filtered.append(invalidHigh);
    const std::vector<k07::Node*> refsFiltered = k07::buildRanking(filtered);
    check(refsFiltered.size() == 1 &&
              refsFiltered.front()->data.idRute == "V1",
          "RK-09 record INVALID dengan skor tinggi tetap tidak diranking");
}

void testSearch(const std::string& path) {
    k07::LinkedList list;
    k07::loadCsvIntoList(path, list);

    check(k07::equalsIgnoreCase("R001", "r001"),
          "SR-01 equalsIgnoreCase tidak membedakan huruf besar/kecil");
    check(!k07::equalsIgnoreCase("R001", "R002"),
          "SR-02 equalsIgnoreCase menolak ID berbeda");
    check(k07::containsIgnoreCase("Koridor Cendana", "dana"),
          "SR-03 containsIgnoreCase menemukan substring");
    check(!k07::containsIgnoreCase("Koridor Cendana", "zzz"),
          "SR-04 containsIgnoreCase menolak substring tidak ada");

    check(k07::linearSearchById(list, "r001").size() == 1,
          "SR-05 linearSearchById case-insensitive menemukan R001");
    check(k07::linearSearchById(list, "R999").empty(),
          "SR-06 linearSearchById ID tidak ada menghasilkan kosong");
    check(k07::linearSearchByName(list, "cendana").size() == 1,
          "SR-07 linearSearchByName substring case-insensitive menemukan 1");
    check(k07::linearSearchByName(list, "KORIDOR").size() == 30,
          "SR-08 linearSearchByName kata umum menemukan 30 record");
    check(k07::linearSearchByName(list, "zzz").empty(),
          "SR-09 linearSearchByName kata tidak ada menghasilkan kosong");

    const std::vector<k07::Node*> byId = k07::linearSearchByKeyword(list, "R011");
    bool foundR011 = false;
    for (const k07::Node* node : byId) {
        if (node->data.idRute == "R011") {
            foundR011 = true;
        }
    }
    check(foundR011, "SR-10 linearSearchByKeyword menemukan R011 lewat ID");
    check(k07::linearSearchByKeyword(list, "sawo").size() == 1,
          "SR-11 linearSearchByKeyword menemukan R011 lewat nama Sawo");
    check(k07::linearSearchByKeyword(list, "zzz").empty(),
          "SR-12 linearSearchByKeyword kata tidak ada menghasilkan kosong");

    k07::LinkedList empty;
    check(k07::linearSearchByKeyword(empty, "R001").empty(),
          "SR-13 searching pada list kosong menghasilkan kosong");

    std::ostringstream none;
    k07::printSearchResults(none, {}, "zzz");
    check(none.str().find("Tidak ada") != std::string::npos,
          "SR-14 hasil kosong menampilkan pesan informatif");
}

void testStackAndUndo() {
    k07::ActionStack stack;
    k07::ActionRecord out;
    const std::vector<k07::Candidate> empty;

    check(stack.isEmpty() && stack.size() == 0 && stack.peek() == nullptr,
          "ST-01 stack awalnya kosong");
    check(!stack.pop(out), "ST-02 pop pada stack kosong false");
    check(stack.push(k07::ActionKind::Add, "aksi-1", empty) &&
              stack.push(k07::ActionKind::Update, "aksi-2", empty),
          "ST-03 push dua aksi berhasil");
    check(stack.size() == 2 && stack.peek() != nullptr &&
              stack.peek()->detail == "aksi-2",
          "ST-04 peek melihat elemen teratas");
    check(stack.pop(out) && out.detail == "aksi-2" && stack.pop(out) &&
              out.detail == "aksi-1" && stack.isEmpty(),
          "ST-05 pop mengikuti urutan LIFO");

    for (int i = 0; i < k07::kActionHistoryCapacity; ++i) {
        stack.push(k07::ActionKind::Add, "isi-" + std::to_string(i), empty);
    }
    check(stack.isFull() && stack.size() == stack.capacity(),
          "ST-06 stack penuh tepat pada kapasitas 100");
    check(!stack.push(k07::ActionKind::Add, "overflow", empty) &&
              stack.peek()->detail ==
                  "isi-" + std::to_string(k07::kActionHistoryCapacity - 1),
          "ST-07 push saat penuh ditolak dan top tidak berubah");
    stack.clear();
    check(stack.isEmpty() && stack.peek() == nullptr,
          "ST-08 clear mengosongkan stack");

    k07::ActionStack history;
    k07::LinkedList list;
    list.append(mk("R001"));
    list.append(mk("R002"));
    std::string message;

    std::vector<k07::Candidate> before = k07::snapshotCandidates(list);
    list.append(mk("R003"));
    history.push(k07::ActionKind::Add, "R003", before);
    check(k07::undoLastAction(history, list, message) && list.count() == 2 &&
              list.findById("R003") == nullptr,
          "ST-09 undo TAMBAH memulihkan snapshot");

    before = k07::snapshotCandidates(list);
    list.updateById("R001", mk("R001", "Koridor Baru", "15.5"));
    history.push(k07::ActionKind::Update, "R001", before);
    check(k07::undoLastAction(history, list, message) &&
              list.findById("R001")->data.namaRute == "Koridor Uji" &&
              approx(list.findById("R001")->data.jarakKm, 10.0),
          "ST-10 undo UBAH memulihkan field lama");

    before = k07::snapshotCandidates(list);
    list.removeById("R002");
    history.push(k07::ActionKind::Delete, "R002", before);
    check(k07::undoLastAction(history, list, message) &&
              idsOf(list) == std::vector<std::string>{"R001", "R002"},
          "ST-11 undo HAPUS memulihkan record dan urutan");

    before = k07::snapshotCandidates(list);
    list.clear();
    list.append(mk("R500"));
    history.push(k07::ActionKind::Load, "muat", before);
    check(k07::undoLastAction(history, list, message) &&
              list.count() == 2 && list.findById("R500") == nullptr,
          "ST-12 undo MUAT memulihkan dataset lama");

    check(!k07::undoLastAction(history, list, message) &&
              message.find("kosong") != std::string::npos,
          "ST-13 undo dengan riwayat kosong memberi pesan informatif");
}

void testFileHandling(const std::string& path) {
    k07::LinkedList original;
    const k07::LoadReport first = k07::loadCsvIntoList(path, original);
    check(first.success && original.count() == 30,
          "FL-01 dataset 30 record termuat sebagai baseline save/load");

    const std::string roundTrip = kBase + "roundtrip_30.csv";
    const k07::SaveReport save = k07::saveListToCsv(roundTrip, original);
    check(save.success && save.savedCount == 30,
          "FL-02 simpan 30 record berhasil");
    k07::LinkedList loaded;
    const k07::LoadReport second = k07::loadCsvIntoList(roundTrip, loaded);
    check(second.success && loaded.count() == 30 && second.issues.empty(),
          "FL-03 muat kembali 30 record tanpa issue");
    check(sameList(original, loaded),
          "FL-04 round-trip 30 record identik field dan urutan");

    const std::string precisePath = kBase + "precision.csv";
    k07::LinkedList precise;
    precise.append(mk("R700", "Presisi", "12.345", "6.789", "2", "40", "28",
                      "10"));
    const k07::SaveReport preciseSave = k07::saveListToCsv(precisePath, precise);
    k07::LinkedList preciseLoaded;
    const k07::LoadReport preciseLoad =
        k07::loadCsvIntoList(precisePath, preciseLoaded);
    check(preciseSave.success && preciseLoad.success &&
              preciseLoaded.head() != nullptr &&
              approx(preciseLoaded.head()->data.jarakKm, 12.345, 1e-12) &&
              approx(preciseLoaded.head()->data.waktuTempuhMenit, 6.789, 1e-12),
          "FL-05 simpan/muat mempertahankan presisi double (12.345/6.789)");

    const std::string emptyPath = kBase + "empty_list.csv";
    std::error_code errorCode;
    std::filesystem::remove(emptyPath, errorCode);
    k07::LinkedList emptyList;
    check(!k07::saveListToCsv(emptyPath, emptyList).success &&
              !std::filesystem::exists(emptyPath),
          "FL-06 simpan list kosong ditolak tanpa membuat file");

    const std::string sentinel = kBase + "sentinel.csv";
    writeFile(sentinel, "FILE-LAMA\n");
    k07::LinkedList invalidList;
    invalidList.append(mk("R710"));
    k07::Candidate bad = mk("R711");
    bad.status = k07::Status::Invalid;
    bad.alasanStatus = "INVALID; uji";
    invalidList.append(bad);
    const k07::SaveReport invalidSave =
        k07::saveListToCsv(sentinel, invalidList);
    check(!invalidSave.success && readFile(sentinel) == "FILE-LAMA\n",
          "FL-07 simpan record non-VALID ditolak, file lama utuh");

    k07::LinkedList guard;
    guard.append(mk("R720"));
    const std::string missing = kBase + "missing.csv";
    std::filesystem::remove(missing, errorCode);
    check(!k07::loadCsvIntoList(missing, guard).success &&
              guard.count() == 1 && guard.findById("R720") != nullptr,
          "FL-08 muat file hilang ditolak, data lama tetap");

    const std::string invalidRow = kBase + "invalid_row.csv";
    writeFile(invalidRow, kHeader +
                              "R721,Koridor Satu,10.0,20.0,9,40,28,10,"
                              "SYNTHETIC,42\n");
    const k07::LoadReport invalidReport =
        k07::loadCsvIntoList(invalidRow, guard);
    check(!invalidReport.success && invalidReport.issues.size() == 1 &&
              invalidReport.issues[0].lineNumber == 2 &&
              invalidReport.issues[0].status == k07::Status::Invalid &&
              guard.count() == 1 && guard.findById("R720") != nullptr,
          "FL-09 muat baris INVALID dilaporkan nomor baris, data lama tetap");

    const std::string incompleteRow = kBase + "incomplete_row.csv";
    writeFile(incompleteRow, kHeader +
                                 "R722,Koridor Dua,-,20.0,2,40,28,10,"
                                 "SYNTHETIC,42\n");
    const k07::LoadReport incompleteReport =
        k07::loadCsvIntoList(incompleteRow, guard);
    check(!incompleteReport.success && incompleteReport.issues.size() == 1 &&
              incompleteReport.issues[0].status == k07::Status::DataIncomplete &&
              guard.count() == 1,
          "FL-10 muat baris DATA_INCOMPLETE ditolak, data lama tetap");

    const std::string duplicate = kBase + "duplicate.csv";
    writeFile(duplicate, kHeader +
                             "R723,Koridor Satu,10.0,20.0,2,40,28,10,"
                             "SYNTHETIC,42\n" +
                             "R723,Koridor Dua,12.0,22.0,2,40,28,10,"
                             "SYNTHETIC,42\n");
    const k07::LoadReport duplicateReport =
        k07::loadCsvIntoList(duplicate, guard);
    check(!duplicateReport.success && duplicateReport.issues.size() == 1 &&
              duplicateReport.issues[0].lineNumber == 3 &&
              guard.count() == 1 && guard.findById("R720") != nullptr,
          "FL-11 muat ID duplikat ditolak, data lama tetap");

    const k07::SaveReport specialSave = [&]() {
        k07::LinkedList special;
        special.append(mk("R730", "Koridor, Melati", "12.5", "30.0", "2", "40",
                          "28", "10"));
        return k07::saveListToCsv(kBase + "special.csv", special);
    }();
    k07::LinkedList specialLoaded;
    const k07::LoadReport specialLoad =
        k07::loadCsvIntoList(kBase + "special.csv", specialLoaded);
    check(specialSave.success && specialLoad.success &&
              specialLoaded.head() != nullptr &&
              specialLoaded.head()->data.namaRute == "Koridor, Melati",
          "FL-12 nama berkoma dikutip dan pulih saat round-trip");

    k07::LinkedList replacement;
    replacement.append(mk("R740"));
    check(!k07::loadCsvIntoList(missing, replacement).success &&
              replacement.count() == 1 && replacement.findById("R740") != nullptr,
          "FL-13 kegagalan muat tidak mengganti dataset aktif");

    k07::LinkedList validReplacement;
    writeFile(kBase + "valid_replacement.csv",
              kHeader +
                  "R801,Koridor Satu,10.0,20.0,2,40,28,10,SYNTHETIC,42\n" +
                  "R802,Koridor Dua,12.0,22.0,2,40,28,10,SYNTHETIC,42\n");
    const k07::LoadReport replaceReport =
        k07::loadCsvIntoList(kBase + "valid_replacement.csv", validReplacement);
    check(replaceReport.success && validReplacement.count() == 2 &&
              validReplacement.findById("R801") != nullptr &&
              validReplacement.findById("R802") != nullptr,
          "FL-14 muat file valid mengganti dataset dengan sukses");
}

}

int main(int argc, char* argv[]) {
    std::error_code error;
    std::filesystem::create_directories("/tmp/opencode", error);

    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testDatasetIntegrity(datasetPath);
    testValidation();
    testLinkedListAndPointers();
    testCaseInsensitiveIds();
    testM1(datasetPath);
    testM2(datasetPath);
    testFinalScoring(datasetPath);
    testRankingAndSorting(datasetPath);
    testSearch(datasetPath);
    testStackAndUndo();
    testFileHandling(datasetPath);

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
