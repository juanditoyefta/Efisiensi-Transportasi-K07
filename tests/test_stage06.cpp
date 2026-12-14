#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"
#include "../src/m1.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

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

k07::RawCandidateFields validRaw(const std::string& id, const std::string& jarak,
                                 const std::string& waktu,
                                 const std::string& macet) {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = "Koridor Uji";
    raw.jarakKm = jarak;
    raw.waktuTempuhMenit = waktu;
    raw.tingkatKemacetan = macet;
    raw.kapasitasPenumpang = "40";
    raw.penumpangAktual = "28";
    raw.frekuensiPerHari = "10";
    raw.dataOrigin = "SYNTHETIC";
    raw.seed = "42";
    return raw;
}

k07::Candidate makeCandidate(const std::string& id, const std::string& jarak,
                             const std::string& waktu,
                             const std::string& macet) {
    return k07::buildCandidate(validRaw(id, jarak, waktu, macet));
}

void testWeights() {
    check(approx(k07::m1WeightTotal(), 1.0, 1e-9),
          "bobot M1: 35% + 40% + 25% = 100%");
}

void testCostScore() {
    double out = -1.0;
    check(k07::costScore(10.0, 10.0, 30.0, out) && approx(out, 100.0),
          "COST: nilai minimum mendapat skor 100");
    check(k07::costScore(30.0, 10.0, 30.0, out) && approx(out, 0.0),
          "COST: nilai maksimum mendapat skor 0");
    check(k07::costScore(20.0, 10.0, 30.0, out) && approx(out, 50.0),
          "COST: nilai tengah mendapat skor 50");
    check(k07::costScore(5.0, 5.0, 5.0, out) && approx(out, 50.0),
          "COST: max==min mendapat skor 50");
    check(!k07::costScore(5.0, 10.0, 5.0, out),
          "COST: rentang terbalik ditolak");
}

void testOrdinalCostScore() {
    const int levels[] = {0, 1, 2, 3, 4};
    const double expected[] = {100.0, 75.0, 50.0, 25.0, 0.0};
    for (int i = 0; i < 5; ++i) {
        double out = -1.0;
        const bool ok = k07::ordinalCostScore(levels[i], out);
        check(ok && approx(out, expected[i]),
              "ordinal COST: level " + std::to_string(levels[i]) + " benar");
    }
    double out = -1.0;
    check(!k07::ordinalCostScore(-1, out),
          "ordinal COST: level -1 tidak dikenal ditolak");
    check(!k07::ordinalCostScore(5, out),
          "ordinal COST: level 5 tidak dikenal ditolak");
}

void testEmptyList() {
    k07::LinkedList list;
    std::string message;
    check(!k07::computeM1(list, message),
          "M1 kosong: tidak ada record VALID gagal dihitung");
    check(message.find("VALID") != std::string::npos,
          "M1 kosong: pesan menyebut VALID");
}

void testSingleRecordZeroRange() {
    k07::LinkedList list;
    list.append(makeCandidate("R001", "10.0", "20.0", "2"));
    std::string message;
    check(k07::computeM1(list, message),
          "M1 satu record: perhitungan berhasil");

    const k07::Node* node = list.findById("R001");
    check(node != nullptr && approx(node->data.scoreJarak, 50.0),
          "M1 satu record: jarak max==min skor 50");
    check(node != nullptr && approx(node->data.scoreWaktu, 50.0),
          "M1 satu record: waktu max==min skor 50");
    check(node != nullptr && approx(node->data.scoreKemacetan, 50.0),
          "M1 satu record: kemacetan level 2 skor 50");
    check(node != nullptr && approx(node->data.m1, 50.0),
          "M1 satu record: M1 = 0.35*50 + 0.40*50 + 0.25*50 = 50");
    check(message.find("max==min") != std::string::npos,
          "M1 satu record: alasan max==min dicatat");
}

void testManualThreeRecords() {
    k07::LinkedList list;
    list.append(makeCandidate("R001", "10.0", "20.0", "0"));
    list.append(makeCandidate("R002", "20.0", "40.0", "2"));
    list.append(makeCandidate("R003", "30.0", "60.0", "4"));
    std::string message;
    check(k07::computeM1(list, message), "M1 tiga record: perhitungan berhasil");

    const k07::Node* a = list.findById("R001");
    const k07::Node* b = list.findById("R002");
    const k07::Node* c = list.findById("R003");
    check(a != nullptr && approx(a->data.scoreJarak, 100.0) &&
              approx(a->data.scoreWaktu, 100.0) &&
              approx(a->data.scoreKemacetan, 100.0),
          "M1 tiga record: R001 semua indikator skor 100");
    check(a != nullptr && approx(a->data.m1, 100.0),
          "M1 tiga record: R001 M1 = 100");
    check(b != nullptr && approx(b->data.scoreJarak, 50.0) &&
              approx(b->data.scoreWaktu, 50.0) &&
              approx(b->data.scoreKemacetan, 50.0),
          "M1 tiga record: R002 semua indikator skor 50");
    check(b != nullptr && approx(b->data.m1, 50.0),
          "M1 tiga record: R002 M1 = 50");
    check(c != nullptr && approx(c->data.scoreJarak, 0.0) &&
              approx(c->data.scoreWaktu, 0.0) &&
              approx(c->data.scoreKemacetan, 0.0),
          "M1 tiga record: R003 semua indikator skor 0");
    check(c != nullptr && approx(c->data.m1, 0.0),
          "M1 tiga record: R003 M1 = 0");
}

void testZeroRangeOneIndicator() {
    k07::LinkedList list;
    list.append(makeCandidate("R001", "10.0", "20.0", "0"));
    list.append(makeCandidate("R002", "10.0", "40.0", "2"));
    std::string message;
    check(k07::computeM1(list, message),
          "M1 rentang nol jarak: perhitungan berhasil");

    const k07::Node* a = list.findById("R001");
    const k07::Node* b = list.findById("R002");
    check(a != nullptr && approx(a->data.scoreJarak, 50.0) &&
              approx(b->data.scoreJarak, 50.0),
          "M1 rentang nol jarak: kedua record skor jarak 50");
    check(a != nullptr && approx(a->data.scoreWaktu, 100.0),
          "M1 rentang nol jarak: R001 skor waktu 100");
    check(b != nullptr && approx(b->data.scoreWaktu, 0.0),
          "M1 rentang nol jarak: R002 skor waktu 0");
    check(a != nullptr && approx(a->data.m1, 82.5),
          "M1 rentang nol jarak: R001 M1 = 82.5");
    check(b != nullptr && approx(b->data.m1, 30.0),
          "M1 rentang nol jarak: R002 M1 = 30");
    check(message.find("max==min pada jarak") != std::string::npos,
          "M1 rentang nol jarak: alasan dicatat");
}

void testNonValidExcluded() {
    k07::LinkedList list;
    list.append(makeCandidate("R001", "10.0", "20.0", "0"));
    list.append(makeCandidate("R002", "20.0", "40.0", "4"));

    k07::Candidate invalid = makeCandidate("R003", "100.0", "200.0", "2");
    invalid.status = k07::Status::Invalid;
    list.append(invalid);

    k07::Candidate incomplete = makeCandidate("R004", "0.5", "1.0", "2");
    incomplete.status = k07::Status::DataIncomplete;
    list.append(incomplete);

    std::string message;
    check(k07::computeM1(list, message),
          "M1 record non-VALID: perhitungan tetap berhasil");

    const k07::Node* a = list.findById("R001");
    const k07::Node* b = list.findById("R002");
    const k07::Node* c = list.findById("R003");
    const k07::Node* d = list.findById("R004");
    check(a != nullptr && approx(a->data.scoreJarak, 100.0),
          "M1 record non-VALID: R001 jarak minimum pada data VALID");
    check(b != nullptr && approx(b->data.scoreJarak, 0.0),
          "M1 record non-VALID: R002 jarak maksimum pada data VALID");
    check(c != nullptr && approx(c->data.m1, 0.0) &&
              approx(c->data.scoreJarak, 0.0),
          "M1 record non-VALID: INVALID tidak dihitung");
    check(d != nullptr && approx(d->data.m1, 0.0) &&
              approx(d->data.scoreJarak, 0.0),
          "M1 record non-VALID: DATA_INCOMPLETE tidak dihitung");
}

void testUnknownCategoryRejected() {
    k07::LinkedList list;
    list.append(makeCandidate("R001", "10.0", "20.0", "0"));
    k07::Candidate unknown = makeCandidate("R002", "20.0", "40.0", "0");
    unknown.tingkatKemacetan = 5;
    unknown.status = k07::Status::Valid;
    list.append(unknown);

    std::string message;
    check(!k07::computeM1(list, message),
          "kategori tak dikenal: perhitungan M1 ditolak");
    check(message.find("kemacetan tidak dikenal") != std::string::npos,
          "kategori tak dikenal: pesan error eksplisit");
}

void testRealDataset(const std::string& datasetPath) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(datasetPath, list);
    check(report.success && list.count() == 30,
          "M1 dataset nyata: 30 record termuat");

    std::string message;
    check(k07::computeM1(list, message),
          "M1 dataset nyata: perhitungan berhasil");

    bool allValidScored = true;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.status != k07::Status::Valid) {
            continue;
        }
        if (!(current->data.m1 >= 0.0 && current->data.m1 <= 100.0)) {
            allValidScored = false;
        }
    }
    check(allValidScored, "M1 dataset nyata: semua M1 berada pada 0..100");

    const k07::Node* r001 = list.findById("R001");
    check(r001 != nullptr &&
              approx(r001->data.scoreJarak, 92.5373134328, 1e-6) &&
              approx(r001->data.scoreWaktu, 72.4919093851, 1e-6) &&
              approx(r001->data.scoreKemacetan, 0.0) &&
              approx(r001->data.m1, 61.3848234522, 1e-6),
          "M1 dataset nyata: contoh manual R001 = 61.38");

    const k07::Node* minJarak = list.findById("R012");
    const k07::Node* maxJarak = list.findById("R010");
    const k07::Node* minWaktu = list.findById("R014");
    const k07::Node* maxWaktu = list.findById("R010");
    check(minJarak != nullptr && approx(minJarak->data.scoreJarak, 100.0),
          "M1 dataset nyata: jarak minimum R012 skor 100");
    check(maxJarak != nullptr && approx(maxJarak->data.scoreJarak, 0.0),
          "M1 dataset nyata: jarak maksimum R010 skor 0");
    check(minWaktu != nullptr && approx(minWaktu->data.scoreWaktu, 100.0),
          "M1 dataset nyata: waktu minimum R014 skor 100");
    check(maxWaktu != nullptr && approx(maxWaktu->data.scoreWaktu, 0.0),
          "M1 dataset nyata: waktu maksimum R010 skor 0");
}

void testPrintTable(const std::string& datasetPath) {
    k07::LinkedList list;
    k07::loadCsvIntoList(datasetPath, list);
    std::string message;
    k07::computeM1(list, message);

    std::ostringstream out;
    k07::printM1Table(out, list);
    const std::string text = out.str();
    check(text.find("score_jarak") != std::string::npos,
          "tabel M1: header skor indikator tampil");
    check(text.find("R001") != std::string::npos,
          "tabel M1: record R001 tampil");
    check(text.find("61.38") != std::string::npos,
          "tabel M1: M1 R001 ditampilkan 2 desimal");
}

}

int main(int argc, char* argv[]) {
    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testWeights();
    testCostScore();
    testOrdinalCostScore();
    testEmptyList();
    testSingleRecordZeroRange();
    testManualThreeRecords();
    testZeroRangeOneIndicator();
    testNonValidExcluded();
    testUnknownCategoryRejected();
    testRealDataset(datasetPath);
    testPrintTable(datasetPath);

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
