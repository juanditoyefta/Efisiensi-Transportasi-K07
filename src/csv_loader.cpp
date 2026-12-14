#include "csv_loader.h"

#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace k07 {
namespace {

const char* const kCsvHeader =
    "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,"
    "kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed\n";

const char* const kCsvColumns[] = {
    "id_rute",          "nama_rute",          "jarak_km",
    "waktu_tempuh_menit", "tingkat_kemacetan", "kapasitas_penumpang",
    "penumpang_aktual", "frekuensi_per_hari", "data_origin",
    "seed"};

constexpr std::size_t kRequiredColumnCount = 8;
constexpr std::size_t kMaximumColumnCount = 10;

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

std::string lowerCopy(const std::string& text) {
    std::string result = text;
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

bool parseCsvLine(const std::string& line, std::vector<std::string>& fields,
                  std::string& error) {
    fields.clear();
    std::string current;
    bool inQuotes = false;
    bool afterQuote = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                    afterQuote = true;
                }
            } else if (ch != '\r') {
                current.push_back(ch);
            }
            continue;
        }

        if (afterQuote) {
            if (ch == ',') {
                fields.push_back(current);
                current.clear();
                afterQuote = false;
                continue;
            }
            if (ch == '\r' || ch == ' ' || ch == '\t') {
                continue;
            }
            error = "ada karakter setelah kutip penutup";
            return false;
        }

        if (ch == ',') {
            fields.push_back(current);
            current.clear();
        } else if (ch == '"') {
            if (!trimCopy(current).empty()) {
                error = "kutip berada di tengah field";
                return false;
            }
            current.clear();
            inQuotes = true;
        } else if (ch != '\r') {
            current.push_back(ch);
        }
    }

    if (inQuotes) {
        error = "kutip pembuka tidak ditutup";
        return false;
    }

    fields.push_back(current);
    return true;
}

bool validateHeader(std::vector<std::string>& fields, std::string& error) {
    if (!fields.empty() && fields[0].rfind("\xEF\xBB\xBF", 0) == 0) {
        fields[0].erase(0, 3);
    }
    if (fields.size() < kRequiredColumnCount ||
        fields.size() > kMaximumColumnCount) {
        error = "jumlah kolom header " + std::to_string(fields.size()) +
                " (diharapkan 8 sampai 10)";
        return false;
    }
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (lowerCopy(trimCopy(fields[i])) != kCsvColumns[i]) {
            error = "kolom header ke-" + std::to_string(i + 1) +
                    " tidak dikenali: " + trimCopy(fields[i]);
            return false;
        }
    }
    return true;
}

std::string formatDecimal(double value) {
    char buffer[64];
    const std::to_chars_result result =
        std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec == std::errc()) {
        return std::string(buffer, result.ptr);
    }
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10)
        << value;
    return out.str();
}

std::string escapeCsvField(const std::string& value) {
    if (value.find_first_of(",\"\r\n") == std::string::npos) {
        return value;
    }
    std::string escaped;
    escaped.reserve(value.size() + 2);
    escaped.push_back('"');
    for (char ch : value) {
        if (ch == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('"');
    return escaped;
}

std::string formatCsvRecord(const Candidate& candidate) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << escapeCsvField(candidate.idRute) << ','
        << escapeCsvField(candidate.namaRute) << ','
        << formatDecimal(candidate.jarakKm) << ','
        << formatDecimal(candidate.waktuTempuhMenit) << ','
        << candidate.tingkatKemacetan << ',' << candidate.kapasitasPenumpang
        << ',' << candidate.penumpangAktual << ','
        << candidate.frekuensiPerHari << ','
        << escapeCsvField(candidate.dataOrigin) << ',' << candidate.seed;
    return out.str();
}

}

LoadReport loadCsvIntoList(const std::string& path, LinkedList& target) {
    LoadReport report;
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        report.message = "Gagal membuka file: " + path;
        return report;
    }

    std::string line;
    if (!std::getline(input, line)) {
        report.message = input.bad() ? "Gagal membaca file: " + path
                                     : "File kosong: " + path;
        return report;
    }

    std::vector<std::string> headerFields;
    std::string parseError;
    if (!parseCsvLine(line, headerFields, parseError)) {
        report.message = "Header CSV rusak: " + parseError;
        return report;
    }
    if (!validateHeader(headerFields, parseError)) {
        report.message = "Header CSV tidak valid: " + parseError;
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

        std::vector<std::string> fields;
        if (!parseCsvLine(line, fields, parseError)) {
            LoadIssue issue;
            issue.lineNumber = lineNumber;
            issue.status = Status::DataIncomplete;
            issue.detail = "CSV rusak: " + parseError;
            report.issues.push_back(issue);
            continue;
        }

        if (fields.size() < kRequiredColumnCount ||
            fields.size() > kMaximumColumnCount) {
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
            if (lowerCopy(existing.idRute) == lowerCopy(candidate.idRute)) {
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

    if (input.bad()) {
        report.message = "Gagal membaca file: " + path;
        return report;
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

SaveReport saveListToCsv(const std::string& path, const LinkedList& list) {
    SaveReport report;
    if (path.empty()) {
        report.message = "Path file kosong; simpan dibatalkan.";
        return report;
    }
    if (list.empty()) {
        report.message = "List kosong; simpan dibatalkan.";
        return report;
    }

    for (const Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.status != Status::Valid) {
            report.message = "Simpan dibatalkan: record " +
                             current->data.idRute + " berstatus " +
                             statusToString(current->data.status) + ".";
            return report;
        }
    }

    const std::filesystem::path destination(path);
    std::filesystem::path temporary = destination;
    temporary += ".tmp";
    std::error_code errorCode;
    std::filesystem::remove(temporary, errorCode);
    errorCode.clear();

    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            report.message = "Gagal membuka file tulis: " + temporary.string();
            return report;
        }
        output << kCsvHeader;
        for (const Node* current = list.head(); current != nullptr;
             current = current->next) {
            output << formatCsvRecord(current->data) << '\n';
        }
        output.flush();
        if (!output) {
            output.close();
            std::filesystem::remove(temporary, errorCode);
            report.message = "Gagal menulis file: " + temporary.string();
            return report;
        }
        output.close();
        if (!output) {
            std::filesystem::remove(temporary, errorCode);
            report.message = "Gagal menutup file: " + temporary.string();
            return report;
        }
    }

    std::filesystem::rename(temporary, destination, errorCode);
    if (errorCode) {
        std::filesystem::remove(temporary, errorCode);
        report.message =
            "Gagal mengganti file tujuan: " + destination.string();
        return report;
    }

    report.success = true;
    report.savedCount = list.count();
    report.message =
        "Berhasil menyimpan " + std::to_string(report.savedCount) + " record.";
    return report;
}

}
