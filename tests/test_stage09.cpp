#include "../src/action_history.h"
#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int checks = 0;
int failures = 0;

const std::string kHeader =
    "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,"
    "kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed\n";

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

k07::Candidate validCandidate(const std::string& id,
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

bool sameRecord(const k07::Candidate& left, const k07::Candidate& right) {
    return left.idRute == right.idRute && left.namaRute == right.namaRute &&
           approx(left.jarakKm, right.jarakKm) &&
           approx(left.waktuTempuhMenit, right.waktuTempuhMenit) &&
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

void testManualStack() {
    k07::ActionStack stack;
    k07::ActionRecord out;

    check(stack.isEmpty() && stack.size() == 0 && stack.peek() == nullptr,
          "stack: awalnya kosong");
    check(!stack.pop(out), "stack: pop kosong mengembalikan false");
    check(stack.capacity() == k07::kActionHistoryCapacity,
          "stack: kapasitas manual 100 tersedia");

    const std::vector<k07::Candidate> empty;
    check(stack.push(k07::ActionKind::Add, "aksi-1", empty),
          "stack: push pertama berhasil");
    check(stack.push(k07::ActionKind::Update, "aksi-2", empty),
          "stack: push kedua berhasil");
    check(stack.size() == 2 && !stack.isEmpty(),
          "stack: ukuran bertambah setelah push");
    check(stack.peek() != nullptr &&
              stack.peek()->kind == k07::ActionKind::Update &&
              stack.peek()->detail == "aksi-2",
          "stack: peek melihat elemen paling atas");

    check(stack.pop(out) && out.kind == k07::ActionKind::Update &&
              out.detail == "aksi-2",
          "stack: pop pertama LIFO mengambil aksi-2");
    check(stack.peek() != nullptr &&
              stack.peek()->kind == k07::ActionKind::Add &&
              stack.peek()->detail == "aksi-1",
          "stack: elemen berikutnya menjadi aksi-1");
    check(stack.pop(out) && out.detail == "aksi-1",
          "stack: pop kedua mengambil aksi-1");
    check(stack.isEmpty() && stack.size() == 0 && !stack.pop(out),
          "stack: pop sampai kosong lalu false");

    for (int i = 0; i < k07::kActionHistoryCapacity; ++i) {
        stack.push(k07::ActionKind::Add, "isi-" + std::to_string(i), empty);
    }
    check(stack.isFull() && stack.size() == stack.capacity(),
          "stack: penuh tepat pada kapasitas");
    check(!stack.push(k07::ActionKind::Add, "overflow", empty),
          "stack: push saat penuh ditolak (overflow)");
    check(stack.size() == stack.capacity() &&
              stack.peek()->detail ==
                  "isi-" + std::to_string(k07::kActionHistoryCapacity - 1),
          "stack: overflow tidak mengubah top");
    stack.clear();
    check(stack.isEmpty() && stack.peek() == nullptr,
          "stack: clear mengosongkan seluruh node");
}

void testHistoryUndo() {
    k07::ActionStack history;
    k07::LinkedList list;
    list.append(validCandidate("R001"));
    list.append(validCandidate("R002"));

    std::vector<k07::Candidate> before = k07::snapshotCandidates(list);
    list.append(validCandidate("R003"));
    history.push(k07::ActionKind::Add, "R003", before);
    std::string message;
    check(k07::undoLastAction(history, list, message),
          "undo: tambah dapat dibatalkan");
    check(list.count() == 2 && list.findById("R003") == nullptr &&
              list.findById("R001") != nullptr,
          "undo tambah: snapshot lama dipulihkan");
    check(message.find("TAMBAH") != std::string::npos,
          "undo tambah: pesan menyebut jenis aksi");

    before = k07::snapshotCandidates(list);
    k07::Candidate changed = validCandidate("R001", "Koridor Baru", "15.5");
    list.updateById("R001", changed);
    history.push(k07::ActionKind::Update, "R001 -> R001", before);
    check(k07::undoLastAction(history, list, message),
          "undo: ubah dapat dibatalkan");
    check(list.findById("R001") != nullptr &&
              list.findById("R001")->data.namaRute == "Koridor Uji" &&
              approx(list.findById("R001")->data.jarakKm, 10.0),
          "undo ubah: record dan urutan field lama pulih");

    before = k07::snapshotCandidates(list);
    list.removeById("R002");
    history.push(k07::ActionKind::Delete, "R002", before);
    check(k07::undoLastAction(history, list, message),
          "undo: hapus dapat dibatalkan");
    check(list.count() == 2 && list.findById("R002") != nullptr &&
              idsOf(list) == std::vector<std::string>{"R001", "R002"},
          "undo hapus: record kembali pada urutan semula");

    k07::LinkedList lifoList;
    lifoList.append(validCandidate("R001"));
    before = k07::snapshotCandidates(lifoList);
    lifoList.append(validCandidate("R002"));
    history.push(k07::ActionKind::Add, "R002", before);
    before = k07::snapshotCandidates(lifoList);
    lifoList.append(validCandidate("R003"));
    history.push(k07::ActionKind::Add, "R003", before);

    check(k07::undoLastAction(history, lifoList, message) &&
              idsOf(lifoList) == std::vector<std::string>{"R001", "R002"},
          "undo LIFO: aksi terbaru R003 dibatalkan lebih dulu");
    check(k07::undoLastAction(history, lifoList, message) &&
              idsOf(lifoList) == std::vector<std::string>{"R001"},
          "undo LIFO: aksi sebelumnya R002 dibatalkan berikutnya");
    check(!k07::undoLastAction(history, lifoList, message) &&
              message.find("kosong") != std::string::npos,
          "undo: riwayat kosong memberi pesan informatif");

    history.push(k07::ActionKind::Load, "contoh.csv", before);
    std::ostringstream out;
    k07::printActionHistory(out, history);
    check(out.str().find("LIFO") != std::string::npos &&
              out.str().find("MUAT") != std::string::npos &&
              out.str().find("contoh.csv") != std::string::npos,
          "riwayat: tampilan LIFO menyebut jenis dan detail aksi");
}

void testRoundTripSpecialCharacters() {
    const std::string path = "/tmp/opencode/k07_stage09_roundtrip_special.csv";
    k07::LinkedList source;
    source.append(validCandidate("R101", "Koridor, Melati", "12.5"));
    source.append(validCandidate("R102", "Koridor \"Beringin\"", "8.4"));
    source.append(validCandidate("R103", "Koridor Anggrek", "15.0"));

    const k07::SaveReport save = k07::saveListToCsv(path, source);
    check(save.success && save.savedCount == 3,
          "round-trip: simpan tiga record dengan nama ber-koma/kutip");
    const std::string text = readFile(path);
    check(text.rfind(kHeader, 0) == 0,
          "round-trip: header CSV konsisten 10 kolom");
    check(text.find("\"Koridor, Melati\"") != std::string::npos,
          "round-trip: koma di dalam field diberi kutip");
    check(text.find("\"Koridor \"\"Beringin\"\"\"") != std::string::npos,
          "round-trip: kutip di dalam field di-escape menjadi dua kutip");

    k07::LinkedList loaded;
    const k07::LoadReport report = k07::loadCsvIntoList(path, loaded);
    check(report.success && report.loadedCount == 3 && report.issues.empty(),
          "round-trip: load kembali tiga record tanpa issue");
    check(sameList(source, loaded),
          "round-trip: seluruh field record identik setelah save/load");
}

void testRoundTripDataset(const std::string& datasetPath) {
    k07::LinkedList original;
    const k07::LoadReport first = k07::loadCsvIntoList(datasetPath, original);
    check(first.success && original.count() == 30,
          "round-trip dataset: 30 record asli termuat");

    const std::string path = "/tmp/opencode/k07_stage09_roundtrip_30.csv";
    const k07::SaveReport save = k07::saveListToCsv(path, original);
    check(save.success && save.savedCount == 30,
          "round-trip dataset: 30 record tersimpan");

    k07::LinkedList loaded;
    const k07::LoadReport second = k07::loadCsvIntoList(path, loaded);
    check(second.success && loaded.count() == 30 && second.issues.empty(),
          "round-trip dataset: 30 record termuat kembali");
    check(sameList(original, loaded),
          "round-trip dataset: urutan dan seluruh nilai record sama");
}

void testLoadAtomicFailures() {
    const std::string base = "/tmp/opencode/k07_stage09_";
    k07::LinkedList list;
    list.append(validCandidate("R900"));

    const std::string missing = base + "missing.csv";
    std::error_code errorCode;
    std::filesystem::remove(missing, errorCode);
    k07::LoadReport report = k07::loadCsvIntoList(missing, list);
    check(!report.success &&
              report.message.find("Gagal membuka") != std::string::npos,
          "load error: file tidak ditemukan ditolak");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat file tidak ditemukan");

    const std::string empty = base + "empty.csv";
    writeFile(empty, "");
    report = k07::loadCsvIntoList(empty, list);
    check(!report.success &&
              report.message.find("kosong") != std::string::npos,
          "load error: file kosong ditolak");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat file kosong");

    const std::string headerOnly = base + "header_only.csv";
    writeFile(headerOnly, kHeader);
    report = k07::loadCsvIntoList(headerOnly, list);
    check(!report.success && report.loadedCount == 0,
          "load error: file hanya header ditolak");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat tanpa record");

    const std::string corrupt = base + "corrupt_quote.csv";
    writeFile(corrupt, kHeader +
                           "R901,\"Koridor Rusak,10.0,20.0,2,40,28,10,"
                           "SYNTHETIC,42\n");
    report = k07::loadCsvIntoList(corrupt, list);
    check(!report.success && report.issues.size() == 1 &&
              report.issues[0].lineNumber == 2 &&
              report.issues[0].detail.find("kutip") != std::string::npos,
          "load error: kutip CSV rusak dilaporkan dengan nomor baris");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat CSV rusak");

    const std::string shortRow = base + "short_row.csv";
    writeFile(shortRow, kHeader + "R902,Koridor Dua,10.0\n");
    report = k07::loadCsvIntoList(shortRow, list);
    check(!report.success && report.issues.size() == 1 &&
              report.issues[0].lineNumber == 2 &&
              report.issues[0].status == k07::Status::DataIncomplete,
          "load error: field kurang menghasilkan DATA_INCOMPLETE");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat field kurang");

    const std::string duplicate = base + "duplicate.csv";
    writeFile(duplicate, kHeader +
                             "R921,Koridor Satu,10.0,20.0,2,40,28,10,"
                             "SYNTHETIC,42\n" +
                             "R921,Koridor Dua,12.0,22.0,2,40,28,10,"
                             "SYNTHETIC,42\n");
    report = k07::loadCsvIntoList(duplicate, list);
    check(!report.success && report.issues.size() == 1 &&
              report.issues[0].lineNumber == 3 &&
              report.issues[0].detail.find("duplikat") != std::string::npos,
          "load error: ID duplikat dilaporkan INVALID");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat ID duplikat");

    const std::string invalid = base + "invalid_domain.csv";
    writeFile(invalid, kHeader +
                           "R931,Koridor Satu,0,20.0,2,40,28,10,"
                           "SYNTHETIC,42\n");
    report = k07::loadCsvIntoList(invalid, list);
    check(!report.success && report.issues.size() == 1 &&
              report.issues[0].status == k07::Status::Invalid,
          "load error: nilai di luar domain menghasilkan INVALID");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat domain invalid");

    const std::string badHeader = base + "bad_header.csv";
    writeFile(badHeader, "foo,bar\nR932,Koridor Satu,10.0\n");
    report = k07::loadCsvIntoList(badHeader, list);
    check(!report.success &&
              report.message.find("Header CSV") != std::string::npos,
          "load error: header tidak dikenal ditolak");
    check(list.count() == 1 && list.findById("R900") != nullptr,
          "load error: data lama tetap saat header salah");

    const std::string valid = base + "valid_after_failures.csv";
    writeFile(valid, kHeader +
                         "R941,Koridor Satu,10.0,20.0,2,40,28,10,"
                         "SYNTHETIC,42\n" +
                         "R942,Koridor Dua,12.0,22.0,2,40,28,10,"
                         "SYNTHETIC,42\n");
    report = k07::loadCsvIntoList(valid, list);
    check(report.success && report.loadedCount == 2 && report.issues.empty(),
          "load transaksional: file valid mengganti data setelah kegagalan");
    check(list.count() == 2 && list.findById("R900") == nullptr &&
              list.findById("R941") != nullptr && list.findById("R942") != nullptr,
          "load transaksional: hanya record baru yang aktif");
}

void testSaveFailures() {
    const std::string base = "/tmp/opencode/k07_stage09_";
    const std::string emptyPath = base + "empty_list_save.csv";
    std::error_code errorCode;
    std::filesystem::remove(emptyPath, errorCode);
    k07::LinkedList emptyList;
    k07::SaveReport save = k07::saveListToCsv(emptyPath, emptyList);
    check(!save.success &&
              save.message.find("kosong") != std::string::npos,
          "save error: list kosong ditolak");
    check(!std::filesystem::exists(emptyPath),
          "save error: list kosong tidak membuat file");

    const std::string sentinelPath = base + "sentinel.csv";
    writeFile(sentinelPath, "FILE-LAMA\n");
    k07::LinkedList invalidList;
    invalidList.append(validCandidate("R950"));
    k07::Candidate invalid = validCandidate("R951");
    invalid.status = k07::Status::Invalid;
    invalid.alasanStatus = "INVALID; uji";
    invalidList.append(invalid);
    save = k07::saveListToCsv(sentinelPath, invalidList);
    check(!save.success &&
              save.message.find("R951") != std::string::npos,
          "save error: record non-VALID ditolak dengan ID");
    check(readFile(sentinelPath) == "FILE-LAMA\n",
          "save error: file lama tidak rusak saat simpan ditolak");

    const std::string noDirectory =
        "/tmp/opencode/k07_stage09_tidak_ada/file.csv";
    std::filesystem::remove_all("/tmp/opencode/k07_stage09_tidak_ada",
                                errorCode);
    k07::LinkedList validList;
    validList.append(validCandidate("R960"));
    save = k07::saveListToCsv(noDirectory, validList);
    check(!save.success, "save error: direktori tujuan tidak ada ditolak");
    check(!std::filesystem::exists(noDirectory),
          "save error: tidak ada file parsial di direktori hilang");

    const std::string directoryTarget = base + "target_directory";
    std::filesystem::remove_all(directoryTarget, errorCode);
    std::filesystem::create_directories(directoryTarget, errorCode);
    save = k07::saveListToCsv(directoryTarget, validList);
    check(!save.success, "save error: path berupa direktori ditolak");
    check(std::filesystem::is_directory(directoryTarget),
          "save error: direktori tujuan tetap utuh");
    check(!std::filesystem::exists(directoryTarget + ".tmp"),
          "save error: file sementara dibersihkan setelah gagal");
}

}

int main(int argc, char* argv[]) {
    std::error_code error;
    std::filesystem::create_directories("/tmp/opencode", error);

    const std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    testManualStack();
    testHistoryUndo();
    testRoundTripSpecialCharacters();
    testRoundTripDataset(datasetPath);
    testLoadAtomicFailures();
    testSaveFailures();

    std::cout << "\nRingkasan: " << (checks - failures) << "/" << checks
              << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
