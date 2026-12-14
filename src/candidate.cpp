#include "candidate.h"

#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <vector>

namespace k07 {
namespace {

enum class ParseState {
    Ok,
    Missing,
    Malformed
};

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

bool isMissingToken(const std::string& token) {
    const std::string value = lowerCopy(trimCopy(token));
    return value.empty() || value == "-" || value == "n/a" || value == "na" ||
           value == "null" || value == "unknown" || value == "?";
}

ParseState parseDoubleToken(const std::string& token, double& out) {
    const std::string value = trimCopy(token);
    if (isMissingToken(value)) {
        return ParseState::Missing;
    }
    errno = 0;
    char* end = nullptr;
    const double parsed = std::strtod(value.c_str(), &end);
    if (end == value.c_str() || *end != '\0' || !std::isfinite(parsed)) {
        return ParseState::Malformed;
    }
    out = parsed;
    return ParseState::Ok;
}

ParseState parseIntToken(const std::string& token, int& out) {
    const std::string value = trimCopy(token);
    if (isMissingToken(value)) {
        return ParseState::Missing;
    }
    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' || errno == ERANGE ||
        parsed < INT_MIN || parsed > INT_MAX) {
        return ParseState::Malformed;
    }
    out = static_cast<int>(parsed);
    return ParseState::Ok;
}

bool parseTextToken(const std::string& token, std::string& out) {
    if (isMissingToken(token)) {
        return false;
    }
    out = trimCopy(token);
    return true;
}

std::string joinNames(const std::vector<std::string>& names) {
    std::string result;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += names[i];
    }
    return result;
}

void parseDoubleField(const std::string& token, const char* name, double& field,
                      bool& hasField, std::vector<std::string>& missing,
                      std::vector<std::string>& malformed) {
    const ParseState state = parseDoubleToken(token, field);
    hasField = state == ParseState::Ok;
    if (state == ParseState::Missing) {
        missing.emplace_back(name);
    } else if (state == ParseState::Malformed) {
        malformed.emplace_back(name);
    }
}

void parseIntField(const std::string& token, const char* name, int& field,
                   bool& hasField, std::vector<std::string>& missing,
                   std::vector<std::string>& malformed) {
    const ParseState state = parseIntToken(token, field);
    hasField = state == ParseState::Ok;
    if (state == ParseState::Missing) {
        missing.emplace_back(name);
    } else if (state == ParseState::Malformed) {
        malformed.emplace_back(name);
    }
}

}

std::string statusToString(Status status) {
    switch (status) {
        case Status::Valid:
            return "VALID";
        case Status::DataIncomplete:
            return "DATA_INCOMPLETE";
        case Status::Invalid:
            return "INVALID";
    }
    return "UNKNOWN";
}

Candidate buildCandidate(const RawCandidateFields& raw) {
    Candidate candidate;
    std::vector<std::string> missing;
    std::vector<std::string> malformed;

    candidate.hasIdRute = parseTextToken(raw.idRute, candidate.idRute);
    if (!candidate.hasIdRute) {
        missing.emplace_back("id_rute");
    }
    candidate.hasNamaRute = parseTextToken(raw.namaRute, candidate.namaRute);
    if (!candidate.hasNamaRute) {
        missing.emplace_back("nama_rute");
    }

    parseDoubleField(raw.jarakKm, "jarak_km", candidate.jarakKm,
                     candidate.hasJarakKm, missing, malformed);
    parseDoubleField(raw.waktuTempuhMenit, "waktu_tempuh_menit",
                     candidate.waktuTempuhMenit,
                     candidate.hasWaktuTempuhMenit, missing, malformed);
    parseIntField(raw.tingkatKemacetan, "tingkat_kemacetan",
                  candidate.tingkatKemacetan, candidate.hasTingkatKemacetan,
                  missing, malformed);
    parseIntField(raw.kapasitasPenumpang, "kapasitas_penumpang",
                  candidate.kapasitasPenumpang,
                  candidate.hasKapasitasPenumpang, missing, malformed);
    parseIntField(raw.penumpangAktual, "penumpang_aktual",
                  candidate.penumpangAktual, candidate.hasPenumpangAktual,
                  missing, malformed);
    parseIntField(raw.frekuensiPerHari, "frekuensi_per_hari",
                  candidate.frekuensiPerHari, candidate.hasFrekuensiPerHari,
                  missing, malformed);

    int parsedSeed = 0;
    candidate.hasDataOrigin =
        parseTextToken(raw.dataOrigin, candidate.dataOrigin);
    if (!candidate.hasDataOrigin) {
        candidate.dataOrigin = "SYNTHETIC";
    }
    candidate.hasSeed = parseIntToken(raw.seed, parsedSeed) == ParseState::Ok;
    candidate.seed = candidate.hasSeed ? parsedSeed : 42;

    if (!missing.empty() || !malformed.empty()) {
        std::string reason = "DATA_INCOMPLETE";
        if (!missing.empty()) {
            reason += "; field kosong/tidak diketahui: " + joinNames(missing);
        }
        if (!malformed.empty()) {
            reason +=
                "; field tidak dapat diparse: " + joinNames(malformed);
        }
        candidate.status = Status::DataIncomplete;
        candidate.alasanStatus = reason;
        return candidate;
    }

    std::vector<std::string> invalid;
    if (candidate.jarakKm <= 0.0) {
        invalid.emplace_back("jarak_km harus > 0");
    }
    if (candidate.waktuTempuhMenit <= 0.0) {
        invalid.emplace_back("waktu_tempuh_menit harus > 0");
    }
    if (candidate.tingkatKemacetan < 0 || candidate.tingkatKemacetan > 4) {
        invalid.emplace_back("tingkat_kemacetan harus 0..4");
    }
    if (candidate.kapasitasPenumpang <= 0) {
        invalid.emplace_back("kapasitas_penumpang harus > 0");
    }
    if (candidate.penumpangAktual < 0) {
        invalid.emplace_back("penumpang_aktual harus >= 0");
    }
    if (candidate.frekuensiPerHari <= 0) {
        invalid.emplace_back("frekuensi_per_hari harus > 0");
    }

    if (!invalid.empty()) {
        candidate.status = Status::Invalid;
        candidate.alasanStatus = "INVALID; " + joinNames(invalid);
        return candidate;
    }

    candidate.status = Status::Valid;
    candidate.alasanStatus = "OK";
    return candidate;
}

std::string formatCandidateHeader() {
    return "id | nama | jarak_km | waktu_menit | macet | kapasitas | "
           "penumpang | frekuensi | status | alasan";
}

std::string formatCandidate(const Candidate& candidate) {
    std::ostringstream out;
    out << candidate.idRute << " | " << candidate.namaRute << " | ";
    out << std::fixed << std::setprecision(1) << candidate.jarakKm << " | "
        << candidate.waktuTempuhMenit << " | ";
    out << candidate.tingkatKemacetan << " | " << candidate.kapasitasPenumpang
        << " | " << candidate.penumpangAktual << " | "
        << candidate.frekuensiPerHari << " | "
        << statusToString(candidate.status) << " | "
        << candidate.alasanStatus;
    return out.str();
}

}
