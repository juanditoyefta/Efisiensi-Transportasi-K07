#include "action_history.h"
#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"
#include "search.h"

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    std::cout.flush();
    return static_cast<bool>(std::getline(std::cin, out));
}

bool parseInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || errno == ERANGE ||
        parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

k07::Candidate promptCandidate() {
    k07::RawCandidateFields raw;
    readLine("id_rute: ", raw.idRute);
    readLine("nama_rute: ", raw.namaRute);
    readLine("jarak_km: ", raw.jarakKm);
    readLine("waktu_tempuh_menit: ", raw.waktuTempuhMenit);
    readLine("tingkat_kemacetan (0-4): ", raw.tingkatKemacetan);
    readLine("kapasitas_penumpang: ", raw.kapasitasPenumpang);
    readLine("penumpang_aktual: ", raw.penumpangAktual);
    readLine("frekuensi_per_hari: ", raw.frekuensiPerHari);
    raw.dataOrigin = "SYNTHETIC";
    raw.seed = "42";
    return k07::buildCandidate(raw);
}

void printLoadReport(const k07::LoadReport& report) {
    std::cout << report.message << '\n';
    for (const k07::LoadIssue& issue : report.issues) {
        std::cout << "  baris " << issue.lineNumber << ": "
                  << k07::statusToString(issue.status) << " - "
                  << issue.detail << '\n';
    }
}

void printExcluded(const k07::LinkedList& list) {
    std::cout << "\nRecord tidak masuk ranking:\n";
    k07::printExcludedReasons(std::cout, list);
}

void printMenu() {
    std::cout << "\nMenu K07 - Efisiensi Transportasi Publik\n"
              << "1. Tampilkan data\n"
              << "2. Tambah rute (akhir list)\n"
              << "3. Ubah rute berdasarkan ID\n"
              << "4. Hapus rute berdasarkan ID\n"
              << "5. Hitung skor (M1, M2, S)\n"
              << "6. Ranking (hitung ulang skor + Selection Sort manual)\n"
              << "7. Cari rute ID/nama (Linear Search manual)\n"
              << "8. Muat ulang dataset CSV\n"
              << "9. Riwayat aksi (stack LIFO manual)\n"
              << "10. Simpan ke file CSV\n"
              << "11. Jumlah node & peta pointer\n"
              << "12. Undo aksi terakhir\n"
              << "0. Keluar\n";
}

void recordAction(k07::ActionStack& history, k07::ActionKind kind,
                  const std::string& detail,
                  const std::vector<k07::Candidate>& before) {
    if (!history.push(kind, detail, before)) {
        std::cout << "Peringatan: riwayat penuh; aksi berhasil tetapi tidak "
                     "dapat di-undo.\n";
    }
}

}

int main(int argc, char* argv[]) {
    std::string datasetPath =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    k07::LinkedList list;
    k07::ActionStack history;
    k07::LoadReport startup = k07::loadCsvIntoList(datasetPath, list);
    printLoadReport(startup);
    if (!startup.success) {
        std::cout << "Mulai dengan list kosong.\n";
    }

    bool running = true;
    while (running) {
        printMenu();
        std::string choiceText;
        if (!readLine("Pilih: ", choiceText)) {
            std::cout << "\nEOF terdeteksi, keluar.\n";
            break;
        }
        int choice = -1;
        if (!parseInt(choiceText, choice)) {
            std::cout << "Pilihan tidak valid (masukkan angka menu).\n";
            continue;
        }

        switch (choice) {
            case 1:
                std::cout << k07::formatCandidateHeader() << '\n';
                list.print(std::cout);
                break;
            case 2: {
                const k07::Candidate candidate = promptCandidate();
                if (candidate.status != k07::Status::Valid) {
                    std::cout << "Ditolak: "
                              << k07::statusToString(candidate.status) << " - "
                              << candidate.alasanStatus << '\n';
                    break;
                }
                const std::vector<k07::Candidate> before =
                    k07::snapshotCandidates(list);
                if (list.append(candidate) == nullptr) {
                    std::cout << "Ditolak: id_rute duplikat "
                              << candidate.idRute << '\n';
                    break;
                }
                recordAction(history, k07::ActionKind::Add, candidate.idRute,
                             before);
                std::cout << "Rute ditambahkan. Jumlah node: " << list.count()
                          << '\n';
                break;
            }
            case 3: {
                std::string id;
                if (!readLine("ID yang diubah: ", id)) {
                    std::cout << "\nEOF terdeteksi, keluar.\n";
                    running = false;
                    break;
                }
                k07::Node* node = list.findById(id);
                if (node == nullptr) {
                    std::cout << "ID tidak ditemukan: " << id << '\n';
                    break;
                }
                std::cout << "Data lama: " << k07::formatCandidate(node->data)
                          << '\n';
                const k07::Candidate candidate = promptCandidate();
                if (candidate.status != k07::Status::Valid) {
                    std::cout << "Ditolak: "
                              << k07::statusToString(candidate.status) << " - "
                              << candidate.alasanStatus << '\n';
                    break;
                }
                const std::vector<k07::Candidate> before =
                    k07::snapshotCandidates(list);
                const k07::UpdateResult result =
                    list.updateById(id, candidate);
                if (result == k07::UpdateResult::Updated) {
                    recordAction(history, k07::ActionKind::Update,
                                 id + " -> " + candidate.idRute, before);
                    std::cout << "Rute diperbarui.\n";
                } else if (result == k07::UpdateResult::DuplicateId) {
                    std::cout << "Ditolak: id_rute baru duplikat.\n";
                } else {
                    std::cout << "ID tidak ditemukan: " << id << '\n';
                }
                break;
            }
            case 4: {
                std::string id;
                if (!readLine("ID yang dihapus: ", id)) {
                    std::cout << "\nEOF terdeteksi, keluar.\n";
                    running = false;
                    break;
                }
                const std::vector<k07::Candidate> before =
                    k07::snapshotCandidates(list);
                if (list.removeById(id)) {
                    recordAction(history, k07::ActionKind::Delete, id, before);
                    std::cout << "Rute dihapus. Jumlah node: " << list.count()
                              << '\n';
                } else {
                    std::cout << "ID tidak ditemukan: " << id << '\n';
                }
                break;
            }
            case 5: {
                std::string message;
                if (!k07::computeAllScores(list, message)) {
                    std::cout << "Gagal menghitung skor: " << message << '\n';
                    break;
                }
                std::cout << message << '\n';
                k07::printScoreTable(std::cout, list);
                printExcluded(list);
                break;
            }
            case 6: {
                std::string message;
                if (!k07::computeAllScores(list, message)) {
                    std::cout << "Gagal meranking: " << message << '\n';
                    break;
                }
                std::cout << message << '\n';
                k07::printDetailedRanking(std::cout, list);
                printExcluded(list);
                break;
            }
            case 7: {
                std::string keyword;
                if (!readLine("Kata kunci ID/nama: ", keyword)) {
                    std::cout << "\nEOF terdeteksi, keluar.\n";
                    running = false;
                    break;
                }
                if (keyword.empty()) {
                    std::cout << "Kata kunci kosong; masukkan ID/nama.\n";
                    break;
                }
                const std::vector<k07::Node*> results =
                    k07::linearSearchByKeyword(list, keyword);
                k07::printSearchResults(std::cout, results, keyword);
                break;
            }
            case 8: {
                std::string path;
                if (!readLine("Path CSV (kosong = " + datasetPath + "): ",
                              path)) {
                    std::cout << "\nEOF terdeteksi, keluar.\n";
                    running = false;
                    break;
                }
                if (path.empty()) {
                    path = datasetPath;
                }
                const std::vector<k07::Candidate> before =
                    k07::snapshotCandidates(list);
                const k07::LoadReport report =
                    k07::loadCsvIntoList(path, list);
                printLoadReport(report);
                if (report.success) {
                    recordAction(history, k07::ActionKind::Load,
                                 path + " (" + std::to_string(report.loadedCount) +
                                     " record)",
                                 before);
                }
                break;
            }
            case 9:
                k07::printActionHistory(std::cout, history);
                break;
            case 10: {
                std::string path;
                if (!readLine("Path CSV tujuan (kosong = " + datasetPath + "): ",
                              path)) {
                    std::cout << "\nEOF terdeteksi, keluar.\n";
                    running = false;
                    break;
                }
                if (path.empty()) {
                    path = datasetPath;
                }
                const k07::SaveReport report =
                    k07::saveListToCsv(path, list);
                std::cout << report.message << '\n';
                break;
            }
            case 11:
                std::cout << "Jumlah node: " << list.count() << '\n';
                list.printPointers(std::cout);
                break;
            case 12: {
                std::string message;
                k07::undoLastAction(history, list, message);
                std::cout << message << '\n';
                break;
            }
            case 0:
                running = false;
                break;
            default:
                std::cout << "Pilihan di luar menu.\n";
                break;
        }
    }

    return 0;
}
