#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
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

k07::Candidate validCandidate(const std::string& id,
                              const std::string& name = "Koridor Uji") {
    return k07::buildCandidate(validRaw(id, name));
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path);
    out << content;
}

std::vector<std::string> idsOf(const k07::LinkedList& list) {
    std::vector<std::string> ids;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        ids.push_back(current->data.idRute);
    }
    return ids;
}

void testValidation() {
    check(k07::buildCandidate(validRaw("R001")).status == k07::Status::Valid,
          "validasi: record lengkap VALID");

    k07::RawCandidateFields raw = validRaw("R001");
    raw.jarakKm = "";
    check(k07::buildCandidate(raw).status == k07::Status::DataIncomplete,
          "validasi: field kosong DATA_INCOMPLETE");

    raw = validRaw("R001");
    raw.waktuTempuhMenit = "abc";
    check(k07::buildCandidate(raw).status == k07::Status::DataIncomplete,
          "validasi: field tidak dapat diparse DATA_INCOMPLETE");

    raw = validRaw("R001");
    raw.tingkatKemacetan = "-";
    check(k07::buildCandidate(raw).status == k07::Status::DataIncomplete,
          "validasi: token '-' DATA_INCOMPLETE");

    raw = validRaw("R001");
    raw.jarakKm = "0";
    check(k07::buildCandidate(raw).status == k07::Status::Invalid,
          "validasi: jarak 0 INVALID");

    raw = validRaw("R001");
    raw.tingkatKemacetan = "5";
    check(k07::buildCandidate(raw).status == k07::Status::Invalid,
          "validasi: kemacetan 5 INVALID");

    raw = validRaw("R001");
    raw.kapasitasPenumpang = "0";
    check(k07::buildCandidate(raw).status == k07::Status::Invalid,
          "validasi: kapasitas 0 INVALID");

    raw = validRaw("R001");
    raw.penumpangAktual = "-1";
    check(k07::buildCandidate(raw).status == k07::Status::Invalid,
          "validasi: penumpang negatif INVALID");

    raw = validRaw("R001");
    raw.frekuensiPerHari = "0";
    check(k07::buildCandidate(raw).status == k07::Status::Invalid,
          "validasi: frekuensi 0 INVALID");

    raw = validRaw("R001");
    raw.penumpangAktual = "200";
    check(k07::buildCandidate(raw).status == k07::Status::Valid,
          "validasi: penumpang > kapasitas tetap VALID");

    raw = validRaw("R001");
    raw.namaRute = "   ";
    check(k07::buildCandidate(raw).status == k07::Status::DataIncomplete,
          "validasi: nama kosong DATA_INCOMPLETE");

    raw = validRaw("R001");
    raw.jarakKm = "  12.5 ";
    const k07::Candidate trimmed = k07::buildCandidate(raw);
    check(trimmed.status == k07::Status::Valid && trimmed.jarakKm == 12.5,
          "validasi: token numerik di-trim dan diparse");
}

void testEmptyList() {
    k07::LinkedList list;
    check(list.empty() && list.count() == 0 && list.head() == nullptr &&
              list.tail() == nullptr,
          "list kosong: count 0 dan head/tail null");
    check(list.findById("R001") == nullptr, "list kosong: find null");
    check(!list.removeById("R001"), "list kosong: removeById false");
    check(!list.removeHead() && !list.removeTail(),
          "list kosong: removeHead/removeTail false");

    list.clear();
    list.clear();
    check(list.empty(), "list kosong: clear berulang aman");

    std::ostringstream out;
    list.print(out);
    check(!out.str().empty(), "list kosong: print tidak crash");

    std::ostringstream pointers;
    list.printPointers(pointers);
    check(pointers.str().find("head=") != std::string::npos,
          "list kosong: peta pointer menampilkan head");
}

void testSingleNode() {
    k07::LinkedList list;
    k07::Node* node = list.append(validCandidate("R001"));
    check(node != nullptr && list.count() == 1 && list.head() == node &&
              list.tail() == node,
          "satu node: append mengisi head dan tail");
    check(list.findById("R001") == node, "satu node: findById menemukan node");

    k07::RawCandidateFields raw = validRaw("R001");
    raw.jarakKm = "12.5";
    check(list.updateById("R001", k07::buildCandidate(raw)) ==
              k07::UpdateResult::Updated,
          "satu node: update berhasil");
    check(list.findById("R001")->data.jarakKm == 12.5,
          "satu node: nilai update tersimpan");
    check(list.count() == 1, "satu node: update tidak mengubah count");

    check(list.removeById("R001") && list.empty() &&
              list.head() == nullptr && list.tail() == nullptr,
          "satu node: removeById mengosongkan head/tail");

    k07::LinkedList headList;
    headList.append(validCandidate("R002"));
    check(headList.removeHead() && headList.empty() &&
              headList.head() == nullptr && headList.tail() == nullptr,
          "satu node: removeHead mengosongkan head/tail");

    k07::LinkedList tailList;
    tailList.append(validCandidate("R003"));
    check(tailList.removeTail() && tailList.empty() &&
              tailList.head() == nullptr && tailList.tail() == nullptr,
          "satu node: removeTail mengosongkan head/tail");

    k07::LinkedList prependList;
    k07::Node* prepended = prependList.prepend(validCandidate("R004"));
    check(prepended != nullptr && prependList.head() == prepended &&
              prependList.tail() == prepended && prependList.count() == 1,
          "satu node: prepend pada list kosong mengisi tail");
}

void testManyNodes() {
    k07::LinkedList list;
    for (int i = 1; i <= 5; ++i) {
        list.append(validCandidate("R00" + std::to_string(i)));
    }
    check(list.count() == 5, "banyak node: count 5");
    check(list.head()->data.idRute == "R001" &&
              list.tail()->data.idRute == "R005",
          "banyak node: head R001 dan tail R005");

    std::vector<std::string> expected = {"R001", "R002", "R003", "R004",
                                         "R005"};
    check(idsOf(list) == expected, "banyak node: traversal urutan benar");

    k07::Node* newHead = list.prepend(validCandidate("R000"));
    check(newHead == list.head() && list.head()->data.idRute == "R000" &&
              list.count() == 6 && list.tail()->data.idRute == "R005",
          "banyak node: prepend memperbarui head tanpa mengubah tail");

    std::vector<std::string> expectedPrepended = {"R000", "R001", "R002",
                                                  "R003", "R004", "R005"};
    check(idsOf(list) == expectedPrepended,
          "banyak node: traversal setelah prepend");
}

void testDuplicateIds() {
    k07::LinkedList list;
    check(list.append(validCandidate("R001")) != nullptr,
          "duplikat: append pertama berhasil");
    check(list.append(validCandidate("R001")) == nullptr,
          "duplikat: append ID sama ditolak");
    check(list.prepend(validCandidate("R001")) == nullptr,
          "duplikat: prepend ID sama ditolak");
    check(list.count() == 1, "duplikat: count tetap 1");
    check(list.append(validCandidate("R002")) != nullptr,
          "duplikat: append ID lain berhasil");
    check(list.updateById("R001", validCandidate("R002")) ==
              k07::UpdateResult::DuplicateId,
          "duplikat: update ke ID lain yang ada ditolak");
    check(list.updateById("R001", validCandidate("R001")) ==
              k07::UpdateResult::Updated,
          "duplikat: update dengan ID sendiri diizinkan");
    check(list.count() == 2, "duplikat: count tetap 2 setelah update");
}

void testIdNotFound() {
    k07::LinkedList list;
    list.append(validCandidate("R001"));
    check(list.findById("R999") == nullptr,
          "tidak ditemukan: findById null");
    check(list.updateById("R999", validCandidate("R999")) ==
              k07::UpdateResult::NotFound,
          "tidak ditemukan: update NotFound");
    check(!list.removeById("R999"), "tidak ditemukan: remove false");
    check(list.count() == 1, "tidak ditemukan: count tidak berubah");
}

void testDeletePositions() {
    k07::LinkedList list;
    for (int i = 1; i <= 5; ++i) {
        list.append(validCandidate("R00" + std::to_string(i)));
    }

    check(list.removeById("R001") && list.count() == 4 &&
              list.head()->data.idRute == "R002" &&
              list.tail()->data.idRute == "R005",
          "hapus awal: head berpindah, tail tetap");
    check(list.removeById("R003") && list.count() == 3 &&
              list.head()->data.idRute == "R002" &&
              list.tail()->data.idRute == "R005",
          "hapus tengah: head dan tail tetap");
    check(list.removeById("R005") && list.count() == 2 &&
              list.head()->data.idRute == "R002" &&
              list.tail()->data.idRute == "R004",
          "hapus akhir: tail berpindah ke node sebelumnya");

    std::vector<std::string> remaining = {"R002", "R004"};
    check(idsOf(list) == remaining, "hapus posisi: sisa node benar");

    check(list.removeTail() && list.count() == 1 &&
              list.head() == list.tail() &&
              list.head()->data.idRute == "R002",
          "hapus akhir: satu node tersisa menjadi head=tail");
    check(list.removeHead() && list.empty(),
          "hapus awal: list menjadi kosong");
    check(!list.removeHead() && !list.removeTail(),
          "hapus posisi: list kosong tidak bisa dihapus lagi");
}

void testMoveAndClear() {
    k07::LinkedList source;
    source.append(validCandidate("R001"));
    source.append(validCandidate("R002"));
    source.append(validCandidate("R003"));

    k07::LinkedList moved(std::move(source));
    check(moved.count() == 3 && source.count() == 0 &&
              source.head() == nullptr && source.tail() == nullptr,
          "move: kepemilikan node berpindah tanpa double free");

    moved.clear();
    check(moved.empty() && moved.head() == nullptr && moved.tail() == nullptr,
          "clear: semua node dihapus dan penunjuk null");
    check(moved.append(validCandidate("R004")) != nullptr,
          "clear: list dapat dipakai kembali setelah clear");

    k07::LinkedList target;
    target.append(validCandidate("R900"));
    target = std::move(moved);
    check(target.count() == 1 && target.head()->data.idRute == "R004" &&
              moved.count() == 0,
          "move assignment: list lama dibersihkan dan node dipindahkan");
}

void testLoadRealDataset(const std::string& datasetPath) {
    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(datasetPath, list);
    check(report.success, "muat dataset: sukses");
    check(report.loadedCount == 30 && list.count() == 30,
          "muat dataset: tepat 30 record");
    check(report.dataLineCount == 30 && report.issues.empty(),
          "muat dataset: 30 baris data tanpa masalah");
    check(list.head() != nullptr && list.tail() != nullptr &&
              list.head()->data.idRute == "R001" &&
              list.tail()->data.idRute == "R030",
          "muat dataset: urutan R001 sampai R030");

    int validCount = 0;
    for (k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.status == k07::Status::Valid) {
            ++validCount;
        }
    }
    check(validCount == 30, "muat dataset: semua record VALID");

    std::ostringstream pointers;
    list.printPointers(pointers);
    check(pointers.str().find("node id=R001") != std::string::npos,
          "muat dataset: peta pointer menampilkan node pertama");
}

void testLoaderAtomicParseFailure() {
    const std::string path = "/tmp/opencode/k07_stage04_bad_parse.csv";
    writeFile(path,
              "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,"
              "tingkat_kemacetan,kapasitas_penumpang,penumpang_aktual,"
              "frekuensi_per_hari,data_origin,seed\n"
              "R901,Koridor Satu,10.0,20.0,2,40,28,10,SYNTHETIC,42\n"
              "R902,Koridor Dua,abc,20.0,2,40,28,10,SYNTHETIC,42\n"
              "R903,Koridor Tiga,12.0,22.0,2,40,28,10,SYNTHETIC,42\n");

    k07::LinkedList list;
    list.append(validCandidate("R900"));
    const k07::LoadReport report = k07::loadCsvIntoList(path, list);

    check(!report.success, "muat gagal parse: load ditolak");
    check(report.issues.size() == 1 && report.issues[0].lineNumber == 3 &&
              report.issues[0].status == k07::Status::DataIncomplete,
          "muat gagal parse: nomor baris 3 DATA_INCOMPLETE");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "muat gagal parse: data lama tetap utuh");
    check(list.findById("R901") == nullptr && list.findById("R903") == nullptr,
          "muat gagal parse: tidak ada record parsial masuk");
}

void testLoaderAtomicInvalidDomain() {
    const std::string path = "/tmp/opencode/k07_stage04_invalid_domain.csv";
    writeFile(path,
              "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,"
              "tingkat_kemacetan,kapasitas_penumpang,penumpang_aktual,"
              "frekuensi_per_hari,data_origin,seed\n"
              "R911,Koridor Satu,10.0,20.0,2,40,28,10,SYNTHETIC,42\n"
              "R912,Koridor Dua,0,22.0,2,40,28,10,SYNTHETIC,42\n");

    k07::LinkedList list;
    list.append(validCandidate("R910"));
    const k07::LoadReport report = k07::loadCsvIntoList(path, list);

    check(!report.success, "muat domain invalid: load ditolak");
    check(report.issues.size() == 1 && report.issues[0].lineNumber == 3 &&
              report.issues[0].status == k07::Status::Invalid,
          "muat domain invalid: baris 3 INVALID");
    check(list.count() == 1 && list.findById("R910") != nullptr,
          "muat domain invalid: data lama tetap utuh");
}

void testLoaderAtomicDuplicateId() {
    const std::string path = "/tmp/opencode/k07_stage04_duplicate.csv";
    writeFile(path,
              "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,"
              "tingkat_kemacetan,kapasitas_penumpang,penumpang_aktual,"
              "frekuensi_per_hari,data_origin,seed\n"
              "R921,Koridor Satu,10.0,20.0,2,40,28,10,SYNTHETIC,42\n"
              "R921,Koridor Dua,12.0,22.0,2,40,28,10,SYNTHETIC,42\n");

    k07::LinkedList list;
    list.append(validCandidate("R920"));
    const k07::LoadReport report = k07::loadCsvIntoList(path, list);

    check(!report.success, "muat ID duplikat: load ditolak");
    check(report.issues.size() == 1 && report.issues[0].lineNumber == 3 &&
              report.issues[0].status == k07::Status::Invalid,
          "muat ID duplikat: baris 3 INVALID");
    check(report.issues[0].detail.find("duplikat") != std::string::npos,
          "muat ID duplikat: detail menyebut duplikat");
    check(list.count() == 1 && list.findById("R920") != nullptr,
          "muat ID duplikat: data lama tetap utuh");
}

void testLoaderMissingFile() {
    k07::LinkedList list;
    list.append(validCandidate("R930"));
    const k07::LoadReport report =
        k07::loadCsvIntoList("/tmp/opencode/k07_stage04_missing.csv", list);
    check(!report.success, "muat file hilang: load ditolak");
    check(list.count() == 1 && list.findById("R930") != nullptr,
          "muat file hilang: data lama tetap utuh");
}

}

int main(int argc, char* argv[]) {
    std::error_code error;
    std::filesystem::create_directories("/tmp/opencode", error);

    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testValidation();
    testEmptyList();
    testSingleNode();
    testManyNodes();
    testDuplicateIds();
    testIdNotFound();
    testDeletePositions();
    testMoveAndClear();
    testLoadRealDataset(datasetPath);
    testLoaderAtomicParseFailure();
    testLoaderAtomicInvalidDomain();
    testLoaderAtomicDuplicateId();
    testLoaderMissingFile();

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
