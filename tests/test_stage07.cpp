#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"
#include "../src/m2.h"

#include <cmath>
#include <iostream>
#include <limits>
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

k07::RawCandidateFields m2Raw(const std::string& id, const std::string& kapasitas,
                              const std::string& penumpang,
                              const std::string& frekuensi) {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = "Koridor Uji";
    raw.jarakKm = "10.0";
    raw.waktuTempuhMenit = "20.0";
    raw.tingkatKemacetan = "2";
    raw.kapasitasPenumpang = kapasitas;
    raw.penumpangAktual = penumpang;
    raw.frekuensiPerHari = frekuensi;
    raw.dataOrigin = "SYNTHETIC";
    raw.seed = "42";
    return raw;
}

k07::Candidate makeM2Candidate(const std::string& id,
                               const std::string& kapasitas,
                               const std::string& penumpang,
                               const std::string& frekuensi) {
    return k07::buildCandidate(m2Raw(id, kapasitas, penumpang, frekuensi));
}

void testWeights() {
    check(approx(k07::m2WeightTotal(), 1.0, 1e-9),
          "bobot M2: 50% + 30% + 20% = 100%");
}

void testBenefitScore() {
    double out = -1.0;
    check(k07::benefitScore(10.0, 10.0, 30.0, out) && approx(out, 0.0),
          "BENEFIT: nilai minimum mendapat skor 0");
    check(k07::benefitScore(30.0, 10.0, 30.0, out) && approx(out, 100.0),
          "BENEFIT: nilai maksimum mendapat skor 100");
    check(k07::benefitScore(20.0, 10.0, 30.0, out) && approx(out, 50.0),
          "BENEFIT: nilai tengah mendapat skor 50");
    check(k07::benefitScore(5.0, 5.0, 5.0, out) && approx(out, 50.0),
          "BENEFIT: max==min mendapat skor 50");
    check(!k07::benefitScore(5.0, 10.0, 5.0, out),
          "BENEFIT: rentang terbalik ditolak");
    const double nan = std::numeric_limits<double>::quiet_NaN();
    check(!k07::benefitScore(nan, 10.0, 30.0, out),
          "BENEFIT: nilai non-finite ditolak");
}

void testOccupancyPercent() {
    double out = -1.0;
    check(k07::occupancyPercent(64, 58, out) &&
              approx(out, 110.3448275862, 1e-9),
          "okupansi: 64/58*100 = 110.3448");
    check(k07::occupancyPercent(0, 40, out) && approx(out, 0.0),
          "okupansi: penumpang 0 menghasilkan 0");
    check(!k07::occupancyPercent(10, 0, out),
          "okupansi: kapasitas 0 ditolak (pembagian nol dicegah)");
    check(!k07::occupancyPercent(10, -5, out),
          "okupansi: kapasitas negatif ditolak");
    check(!k07::occupancyPercent(-1, 40, out),
          "okupansi: penumpang negatif ditolak");
}

void testOccupancyScore() {
    double out = -1.0;
    check(k07::occupancyScore(70.0, out) && approx(out, 100.0),
          "skor okupansi: target 70% mendapat 100");
    check(k07::occupancyScore(0.0, out) && approx(out, 0.0),
          "skor okupansi: 0% mendapat 0");
    check(k07::occupancyScore(35.0, out) && approx(out, 50.0),
          "skor okupansi: 35% mendapat 50");
    check(k07::occupancyScore(105.0, out) && approx(out, 50.0),
          "skor okupansi: 105% mendapat 50");
    check(k07::occupancyScore(140.0, out) && approx(out, 0.0),
          "skor okupansi: 140% mendapat 0");
    check(k07::occupancyScore(210.0, out) && approx(out, 0.0),
          "skor okupansi: clamp bawah 0 diterapkan");
    check(k07::occupancyScore(110.3448275862, out) &&
              approx(out, 42.3645320197, 1e-9),
          "skor okupansi: 110.3448% mendapat 42.3645");
    const double nan = std::numeric_limits<double>::quiet_NaN();
    check(!k07::occupancyScore(nan, out),
          "skor okupansi: nilai non-finite ditolak");
}

void testEmptyList() {
    k07::LinkedList list;
    std::string message;
    check(!k07::computeM2(list, message),
          "M2 kosong: tidak ada record VALID gagal dihitung");
    check(message.find("VALID") != std::string::npos,
          "M2 kosong: pesan menyebut VALID");
}

void testSingleRecordZeroRange() {
    k07::LinkedList list;
    list.append(makeM2Candidate("R001", "40", "28", "10"));
    std::string message;
    check(k07::computeM2(list, message),
          "M2 satu record: perhitungan berhasil");

    const k07::Node* node = list.findById("R001");
    check(node != nullptr && approx(node->data.scoreKapasitas, 50.0),
          "M2 satu record: kapasitas max==min skor 50");
    check(node != nullptr && approx(node->data.okupansiPersen, 70.0),
          "M2 satu record: okupansi 70%");
    check(node != nullptr && approx(node->data.scoreOkupansi, 100.0),
          "M2 satu record: skor okupansi 100");
    check(node != nullptr && approx(node->data.scoreFrekuensi, 50.0),
          "M2 satu record: frekuensi max==min skor 50");
    check(node != nullptr && approx(node->data.m2, 65.0),
          "M2 satu record: M2 = 0.50*50 + 0.30*100 + 0.20*50 = 65");
    check(message.find("max==min pada kapasitas") != std::string::npos &&
              message.find("max==min pada frekuensi") != std::string::npos,
          "M2 satu record: alasan max==min dicatat");
}

void testManualThreeRecords() {
    k07::LinkedList list;
    list.append(makeM2Candidate("R001", "20", "14", "10"));
    list.append(makeM2Candidate("R002", "40", "28", "20"));
    list.append(makeM2Candidate("R003", "60", "42", "30"));
    std::string message;
    check(k07::computeM2(list, message),
          "M2 tiga record: perhitungan berhasil");

    const k07::Node* a = list.findById("R001");
    const k07::Node* b = list.findById("R002");
    const k07::Node* c = list.findById("R003");
    check(a != nullptr && approx(a->data.okupansiPersen, 70.0) &&
              approx(a->data.scoreKapasitas, 0.0) &&
              approx(a->data.scoreOkupansi, 100.0) &&
              approx(a->data.scoreFrekuensi, 0.0),
          "M2 tiga record: R001 indikator kap 0, okupansi 100, freq 0");
    check(a != nullptr && approx(a->data.m2, 30.0),
          "M2 tiga record: R001 M2 = 30");
    check(b != nullptr && approx(b->data.scoreKapasitas, 50.0) &&
              approx(b->data.scoreOkupansi, 100.0) &&
              approx(b->data.scoreFrekuensi, 50.0),
          "M2 tiga record: R002 indikator kap 50, okupansi 100, freq 50");
    check(b != nullptr && approx(b->data.m2, 65.0),
          "M2 tiga record: R002 M2 = 65");
    check(c != nullptr && approx(c->data.scoreKapasitas, 100.0) &&
              approx(c->data.scoreOkupansi, 100.0) &&
              approx(c->data.scoreFrekuensi, 100.0),
          "M2 tiga record: R003 indikator semua 100");
    check(c != nullptr && approx(c->data.m2, 100.0),
          "M2 tiga record: R003 M2 = 100");
}

void testNonValidExcluded() {
    k07::LinkedList list;
    list.append(makeM2Candidate("R001", "20", "14", "10"));
    list.append(makeM2Candidate("R002", "60", "42", "30"));

    k07::Candidate invalid = makeM2Candidate("R003", "1000", "700", "1000");
    invalid.status = k07::Status::Invalid;
    list.append(invalid);

    k07::Candidate incomplete = makeM2Candidate("R004", "5", "5", "5");
    incomplete.status = k07::Status::DataIncomplete;
    list.append(incomplete);

    std::string message;
    check(k07::computeM2(list, message),
          "M2 record non-VALID: perhitungan tetap berhasil");

    const k07::Node* a = list.findById("R001");
    const k07::Node* b = list.findById("R002");
    const k07::Node* c = list.findById("R003");
    const k07::Node* d = list.findById("R004");
    check(a != nullptr && approx(a->data.scoreKapasitas, 0.0),
          "M2 record non-VALID: R001 kapasitas minimum pada data VALID");
    check(b != nullptr && approx(b->data.scoreKapasitas, 100.0),
          "M2 record non-VALID: R002 kapasitas maksimum pada data VALID");
    check(c != nullptr && approx(c->data.m2, 0.0) &&
              approx(c->data.scoreKapasitas, 0.0),
          "M2 record non-VALID: INVALID tidak dihitung");
    check(d != nullptr && approx(d->data.m2, 0.0) &&
              approx(d->data.scoreKapasitas, 0.0),
          "M2 record non-VALID: DATA_INCOMPLETE tidak dihitung");
}

void testDivisionByZeroRejected() {
    k07::LinkedList list;
    k07::Candidate zeroCapacity = makeM2Candidate("R001", "0", "10", "10");
    zeroCapacity.status = k07::Status::Valid;
    list.append(zeroCapacity);

    std::string message;
    check(!k07::computeM2(list, message),
          "pembagian nol: kapasitas 0 menolak perhitungan M2");
    check(message.find("kapasitas harus > 0") != std::string::npos,
          "pembagian nol: pesan error eksplisit");
}

void testRealDataset(const std::string& datasetPath) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(datasetPath, list);
    check(report.success && list.count() == 30,
          "M2 dataset nyata: 30 record termuat");

    std::string message;
    check(k07::computeM2(list, message),
          "M2 dataset nyata: perhitungan berhasil");

    bool allValidScored = true;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.status != k07::Status::Valid) {
            continue;
        }
        if (!(current->data.m2 >= 0.0 && current->data.m2 <= 100.0)) {
            allValidScored = false;
        }
    }
    check(allValidScored, "M2 dataset nyata: semua M2 berada pada 0..100");

    const k07::Node* r001 = list.findById("R001");
    check(r001 != nullptr &&
              approx(r001->data.okupansiPersen, 110.3448275862, 1e-6) &&
              approx(r001->data.scoreKapasitas, 59.7222222222, 1e-6) &&
              approx(r001->data.scoreOkupansi, 42.3645320197, 1e-6) &&
              approx(r001->data.scoreFrekuensi, 60.0, 1e-6) &&
              approx(r001->data.m2, 54.5704707170, 1e-6),
          "M2 dataset nyata: contoh manual R001 = 54.57");

    const k07::Node* minKapasitas = list.findById("R009");
    const k07::Node* maxKapasitas = list.findById("R010");
    const k07::Node* minFrekuensi = list.findById("R004");
    const k07::Node* maxFrekuensi = list.findById("R030");
    check(minKapasitas != nullptr &&
              approx(minKapasitas->data.scoreKapasitas, 0.0),
          "M2 dataset nyata: kapasitas minimum R009 skor 0");
    check(maxKapasitas != nullptr &&
              approx(maxKapasitas->data.scoreKapasitas, 100.0),
          "M2 dataset nyata: kapasitas maksimum R010 skor 100");
    check(minFrekuensi != nullptr &&
              approx(minFrekuensi->data.scoreFrekuensi, 0.0),
          "M2 dataset nyata: frekuensi minimum R004 skor 0");
    check(maxFrekuensi != nullptr &&
              approx(maxFrekuensi->data.scoreFrekuensi, 100.0),
          "M2 dataset nyata: frekuensi maksimum R030 skor 100");
}

void testPrintTable(const std::string& datasetPath) {
    k07::LinkedList list;
    k07::loadCsvIntoList(datasetPath, list);
    std::string message;
    k07::computeM2(list, message);

    std::ostringstream out;
    k07::printM2Table(out, list);
    const std::string text = out.str();
    check(text.find("score_kapasitas") != std::string::npos,
          "tabel M2: header skor indikator tampil");
    check(text.find("R001") != std::string::npos,
          "tabel M2: record R001 tampil");
    check(text.find("54.57") != std::string::npos,
          "tabel M2: M2 R001 ditampilkan 2 desimal");
}

}

int main(int argc, char* argv[]) {
    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testWeights();
    testBenefitScore();
    testOccupancyPercent();
    testOccupancyScore();
    testEmptyList();
    testSingleRecordZeroRange();
    testManualThreeRecords();
    testNonValidExcluded();
    testDivisionByZeroRejected();
    testRealDataset(datasetPath);
    testPrintTable(datasetPath);

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
