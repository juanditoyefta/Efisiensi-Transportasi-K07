#include "csv_loader.h"

#include <cctype>
#include <fstream>
#include <string>
#include <vector>

namespace k07 {
namespace {

std::string trimCopy(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() &&
           std::isspace(static_cast<unsigned char>(text[begin])) != 0) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(begin, end - begin);
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (char ch : line) {
        if (ch == ',') {
            fields.push_back(current);
            current.clear();
        } else if (ch != '\r') {
            current.push_back(ch);
        }
    }
    fields.push_back(current);
    return fields;
}

}

LoadReport loadCsvIntoList(const std::string& path, LinkedList& target) {
    LoadReport report;
    std::ifstream input(path);
    if (!input) {
        report.message = "Gagal membuka file: " + path;
        return report;
    }

    std::string line;
    if (!std::getline(input, line)) {
        report.message = "File kosong: " + path;
        return report;
    }

    std::vector<Candidate> pending;
    int lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (trimCopy(line).empty()) {
            continue;
        }
        ++report.dataLineCount;

        const std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() < 8 || fields.size() > 10) {
            LoadIssue issue;
            issue.lineNumber = lineNumber;
            issue.status = Status::DataIncomplete;
            issue.detail = "jumlah kolom " + std::to_string(fields.size()) +
                           " (diharapkan 8 sampai 10)";
            report.issues.push_back(issue);
            continue;
        }

        RawCandidateFields raw;
        raw.idRute = fields[0];
        raw.namaRute = fields[1];
        raw.jarakKm = fields[2];
        raw.waktuTempuhMenit = fields[3];
        raw.tingkatKemacetan = fields[4];
        raw.kapasitasPenumpang = fields[5];
        raw.penumpangAktual = fields[6];
        raw.frekuensiPerHari = fields[7];
        if (fields.size() > 8) {
            raw.dataOrigin = fields[8];
        }
        if (fields.size() > 9) {
            raw.seed = fields[9];
        }

        const Candidate candidate = buildCandidate(raw);
        if (candidate.status != Status::Valid) {
            LoadIssue issue;
            issue.lineNumber = lineNumber;
            issue.status = candidate.status;
            issue.detail = candidate.alasanStatus;
            report.issues.push_back(issue);
            continue;
        }

        bool duplicate = false;
        for (const Candidate& existing : pending) {
            if (existing.idRute == candidate.idRute) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            LoadIssue issue;
            issue.lineNumber = lineNumber;
            issue.status = Status::Invalid;
            issue.detail = "id_rute duplikat: " + candidate.idRute;
            report.issues.push_back(issue);
            continue;
        }

        pending.push_back(candidate);
    }

    if (!report.issues.empty()) {
        report.success = false;
        report.loadedCount = 0;
        report.message = "Muat dibatalkan: " +
                         std::to_string(report.issues.size()) +
                         " baris bermasalah; data lama tidak diubah.";
        return report;
    }

    if (pending.empty()) {
        report.success = false;
        report.loadedCount = 0;
        report.message =
            "File tidak berisi record valid; data lama tidak diubah.";
        return report;
    }

    target.clear();
    for (const Candidate& candidate : pending) {
        target.append(candidate);
    }
    report.success = true;
    report.loadedCount = target.count();
    report.message =
        "Berhasil memuat " + std::to_string(report.loadedCount) + " record.";
    return report;
}

}
