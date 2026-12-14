#ifndef K07_CANDIDATE_H
#define K07_CANDIDATE_H

#include <string>

namespace k07 {

enum class Status {
    Valid,
    DataIncomplete,
    Invalid
};

struct Candidate {
    std::string idRute;
    std::string namaRute;
    double jarakKm = 0.0;
    double waktuTempuhMenit = 0.0;
    int tingkatKemacetan = 0;
    int kapasitasPenumpang = 0;
    int penumpangAktual = 0;
    int frekuensiPerHari = 0;
    std::string dataOrigin = "SYNTHETIC";
    int seed = 42;

    bool hasIdRute = false;
    bool hasNamaRute = false;
    bool hasJarakKm = false;
    bool hasWaktuTempuhMenit = false;
    bool hasTingkatKemacetan = false;
    bool hasKapasitasPenumpang = false;
    bool hasPenumpangAktual = false;
    bool hasFrekuensiPerHari = false;
    bool hasDataOrigin = false;
    bool hasSeed = false;

    Status status = Status::DataIncomplete;
    std::string alasanStatus;

    double scoreJarak = 0.0;
    double scoreWaktu = 0.0;
    double scoreKemacetan = 0.0;
    double okupansiPersen = 0.0;
    double scoreKapasitas = 0.0;
    double scoreOkupansi = 0.0;
    double scoreFrekuensi = 0.0;
    double m1 = 0.0;
    double m2 = 0.0;
    double s = 0.0;
};

struct RawCandidateFields {
    std::string idRute;
    std::string namaRute;
    std::string jarakKm;
    std::string waktuTempuhMenit;
    std::string tingkatKemacetan;
    std::string kapasitasPenumpang;
    std::string penumpangAktual;
    std::string frekuensiPerHari;
    std::string dataOrigin;
    std::string seed;
};

Candidate buildCandidate(const RawCandidateFields& raw);
std::string statusToString(Status status);
std::string formatCandidateHeader();
std::string formatCandidate(const Candidate& candidate);

}

#endif
