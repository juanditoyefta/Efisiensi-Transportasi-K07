#include "../src/candidate.h"
#include "../src/csv_loader.h"
#include "../src/linked_list.h"
#include "../src/m1.h"
#include "../src/m2.h"
#include "../src/scoring.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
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

bool approx(double actual, double expected, double epsilon = 1e-9) {
    return std::fabs(actual - expected) <= epsilon;
}

std::string lowerCopy(const std::string& text) {
    std::string result = text;
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

void insertionSortAsc(std::vector<double>& values) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        const double key = values[i];
        std::size_t j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = key;
    }
}

double percentileSorted(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) {
        return 0.0;
    }
    if (sorted.size() == 1) {
        return sorted.front();
    }
    const double position = p * static_cast<double>(sorted.size() - 1);
    const std::size_t lo = static_cast<std::size_t>(std::floor(position));
    const std::size_t hi = static_cast<std::size_t>(std::ceil(position));
    if (lo == hi) {
        return sorted[lo];
    }
    const double fraction = position - static_cast<double>(lo);
    return sorted[lo] * (1.0 - fraction) + sorted[hi] * fraction;
}

struct Stats {
    double min = 0.0;
    double max = 0.0;
    double mean = 0.0;
    double median = 0.0;
    double q1 = 0.0;
    double q3 = 0.0;
};

Stats computeStats(const std::vector<double>& values) {
    Stats stats;
    if (values.empty()) {
        return stats;
    }
    double sum = 0.0;
    stats.min = values.front();
    stats.max = values.front();
    for (double value : values) {
        sum += value;
        if (value < stats.min) {
            stats.min = value;
        }
        if (value > stats.max) {
            stats.max = value;
        }
    }
    stats.mean = sum / static_cast<double>(values.size());
    std::vector<double> sorted = values;
    insertionSortAsc(sorted);
    stats.median = percentileSorted(sorted, 0.5);
    stats.q1 = percentileSorted(sorted, 0.25);
    stats.q3 = percentileSorted(sorted, 0.75);
    return stats;
}

double pearson(const std::vector<double>& xs, const std::vector<double>& ys) {
    if (xs.size() != ys.size() || xs.size() < 2) {
        return 0.0;
    }
    const double n = static_cast<double>(xs.size());
    double sumX = 0.0;
    double sumY = 0.0;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        sumX += xs[i];
        sumY += ys[i];
    }
    const double meanX = sumX / n;
    const double meanY = sumY / n;
    double cov = 0.0;
    double varX = 0.0;
    double varY = 0.0;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        const double dx = xs[i] - meanX;
        const double dy = ys[i] - meanY;
        cov += dx * dy;
        varX += dx * dx;
        varY += dy * dy;
    }
    if (varX <= 0.0 || varY <= 0.0) {
        return 0.0;
    }
    return cov / std::sqrt(varX * varY);
}

std::string fixed2(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

std::string fixed6(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(6) << value;
    return out.str();
}

k07::Candidate makeCandidate(const std::string& id, const std::string& jarak,
                             const std::string& waktu, const std::string& macet,
                             const std::string& kapasitas,
                             const std::string& penumpang,
                             const std::string& frekuensi) {
    k07::RawCandidateFields raw;
    raw.idRute = id;
    raw.namaRute = "Koridor Uji " + id;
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

std::vector<k07::Candidate> collectAll(const k07::LinkedList& list) {
    std::vector<k07::Candidate> records;
    for (const k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        records.push_back(current->data);
    }
    return records;
}

std::vector<k07::Candidate> collectValid(const k07::LinkedList& list) {
    std::vector<k07::Candidate> records;
    for (const k07::Node* current = list.head(); current != nullptr;
         current = current->next) {
        if (current->data.status == k07::Status::Valid) {
            records.push_back(current->data);
        }
    }
    return records;
}

std::string readFirstLine(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::string line;
    std::getline(in, line);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

bool recordWithinDomain(const k07::Candidate& c) {
    return c.jarakKm > 0.0 && c.waktuTempuhMenit > 0.0 &&
           c.tingkatKemacetan >= 0 && c.tingkatKemacetan <= 4 &&
           c.kapasitasPenumpang > 0 && c.penumpangAktual >= 0 &&
           c.frekuensiPerHari > 0;
}

struct Scored {
    const k07::Candidate* candidate;
    double s;
    double m1;
    double m2;
};

bool scoredPrecedes(const Scored& left, const Scored& right) {
    if (!approx(left.s, right.s, 1e-9)) {
        return left.s > right.s;
    }
    if (!approx(left.m1, right.m1, 1e-9)) {
        return left.m1 > right.m1;
    }
    if (!approx(left.m2, right.m2, 1e-9)) {
        return left.m2 > right.m2;
    }
    return left.candidate->idRute < right.candidate->idRute;
}

void insertionSortScored(std::vector<Scored>& items) {
    for (std::size_t i = 1; i < items.size(); ++i) {
        const Scored key = items[i];
        std::size_t j = i;
        while (j > 0 && scoredPrecedes(key, items[j - 1])) {
            items[j] = items[j - 1];
            --j;
        }
        items[j] = key;
    }
}

std::vector<Scored> rankOrder(const std::vector<Scored>& scored) {
    std::vector<Scored> ordered = scored;
    insertionSortScored(ordered);
    return ordered;
}

std::vector<double> averageRanks(const std::vector<Scored>& ordered) {
    std::vector<double> ranks(ordered.size(), 0.0);
    std::size_t i = 0;
    while (i < ordered.size()) {
        std::size_t j = i;
        while (j + 1 < ordered.size() &&
               approx(ordered[j + 1].s, ordered[i].s, 1e-9)) {
            ++j;
        }
        const double averageRank =
            (static_cast<double>(i + 1) + static_cast<double>(j + 1)) / 2.0;
        for (std::size_t k = i; k <= j; ++k) {
            ranks[k] = averageRank;
        }
        i = j + 1;
    }
    return ranks;
}

double spearman(const std::vector<Scored>& base,
                const std::vector<Scored>& other) {
    const std::vector<Scored> baseOrdered = rankOrder(base);
    const std::vector<Scored> otherOrdered = rankOrder(other);
    const std::vector<double> baseRanks = averageRanks(baseOrdered);
    const std::vector<double> otherRanks = averageRanks(otherOrdered);

    auto rankOf = [](const std::vector<Scored>& ordered,
                     const std::vector<double>& ranks,
                     const std::string& id) -> double {
        for (std::size_t i = 0; i < ordered.size(); ++i) {
            if (ordered[i].candidate->idRute == id) {
                return ranks[i];
            }
        }
        return 0.0;
    };

    const double n = static_cast<double>(baseOrdered.size());
    double sumSquared = 0.0;
    for (const Scored& item : baseOrdered) {
        const double db = rankOf(baseOrdered, baseRanks, item.candidate->idRute);
        const double dr = rankOf(otherOrdered, otherRanks, item.candidate->idRute);
        const double diff = db - dr;
        sumSquared += diff * diff;
    }
    if (n < 2.0) {
        return 0.0;
    }
    return 1.0 - (6.0 * sumSquared) / (n * (n * n - 1.0));
}

void printStatsRow(const std::string& label, const Stats& stats) {
    std::cout << label << " | " << fixed6(stats.min) << " | "
              << fixed6(stats.max) << " | " << fixed6(stats.mean) << " | "
              << fixed6(stats.median) << " | " << fixed6(stats.q1) << " | "
              << fixed6(stats.q3) << '\n';
}

struct Scenario {
    std::string name;
    double m1Jarak;
    double m1Waktu;
    double m1Macet;
    double m2Kapasitas;
    double m2Okupansi;
    double m2Frekuensi;
    double finalM1;
    double finalM2;
};

std::vector<Scored> scoreWith(const std::vector<k07::Candidate>& valid,
                              const Scenario& scenario) {
    std::vector<Scored> scored;
    for (const k07::Candidate& c : valid) {
        const double m1 = scenario.m1Jarak * c.scoreJarak +
                          scenario.m1Waktu * c.scoreWaktu +
                          scenario.m1Macet * c.scoreKemacetan;
        const double m2 = scenario.m2Kapasitas * c.scoreKapasitas +
                          scenario.m2Okupansi * c.scoreOkupansi +
                          scenario.m2Frekuensi * c.scoreFrekuensi;
        const double s = scenario.finalM1 * m1 + scenario.finalM2 * m2;
        scored.push_back(Scored{&c, s, m1, m2});
    }
    return scored;
}

void validateStructure(const std::string& path, const k07::LoadReport& report,
                       const k07::LinkedList& list,
                       const std::vector<k07::Candidate>& all,
                       const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [1] VALIDASI STRUKTUR & DATA ==\n";

    const std::string expectedHeader =
        "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,"
        "kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,"
        "seed";
    check(readFirstLine(path) == expectedHeader,
          "Header CSV 10 kolom sesuai spesifikasi");
    check(report.success, "CSV berhasil dimuat tanpa baris bermasalah");
    check(list.count() == 30, "Jumlah record tepat 30");
    check(report.issues.empty(), "Tidak ada issue parsing saat muat");

    bool unique = true;
    for (std::size_t i = 0; i < all.size(); ++i) {
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            if (lowerCopy(all[i].idRute) == lowerCopy(all[j].idRute)) {
                unique = false;
            }
        }
    }
    check(unique, "ID rute unik (tanpa membedakan kapitalisasi)");

    bool allFieldsPresent = true;
    bool allSynthetic = true;
    bool allSeed42 = true;
    bool allDomainOk = true;
    bool allStatusOk = true;
    for (const k07::Candidate& c : all) {
        allFieldsPresent = allFieldsPresent && c.hasIdRute && c.hasNamaRute &&
                           c.hasJarakKm && c.hasWaktuTempuhMenit &&
                           c.hasTingkatKemacetan && c.hasKapasitasPenumpang &&
                           c.hasPenumpangAktual && c.hasFrekuensiPerHari;
        allSynthetic = allSynthetic && c.dataOrigin == "SYNTHETIC";
        allSeed42 = allSeed42 && c.seed == 42;
        allDomainOk = allDomainOk && recordWithinDomain(c);
        allStatusOk = allStatusOk && c.status == k07::Status::Valid;
    }
    check(allFieldsPresent, "Semua field wajib terisi dan bertipe benar");
    check(allSynthetic, "data_origin = SYNTHETIC untuk semua record");
    check(allSeed42, "seed = 42 untuk semua record");
    check(allDomainOk, "Semua nilai berada dalam domain validasi");
    check(allStatusOk, "Semua record berstatus VALID");
    check(static_cast<int>(valid.size()) == 30,
          "Himpunan VALID berisi 30 record");

    int overCapacity = 0;
    for (const k07::Candidate& c : all) {
        if (c.penumpangAktual > c.kapasitasPenumpang) {
            ++overCapacity;
        }
    }
    std::cout << "INFO | penumpang_aktual > kapasitas (tetap VALID): "
              << overCapacity << " record\n";
}

void printDescriptive(const std::vector<k07::Candidate>& all,
                      const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [2] STATISTIK DESKRIPTIF ==\n";
    std::cout << "field | min | max | mean | median | q1 | q3\n";

    std::vector<double> jarak;
    std::vector<double> waktu;
    std::vector<double> macet;
    std::vector<double> kapasitas;
    std::vector<double> penumpang;
    std::vector<double> frekuensi;
    std::vector<double> okupansi;
    for (const k07::Candidate& c : valid) {
        jarak.push_back(c.jarakKm);
        waktu.push_back(c.waktuTempuhMenit);
        macet.push_back(static_cast<double>(c.tingkatKemacetan));
        kapasitas.push_back(static_cast<double>(c.kapasitasPenumpang));
        penumpang.push_back(static_cast<double>(c.penumpangAktual));
        frekuensi.push_back(static_cast<double>(c.frekuensiPerHari));
        okupansi.push_back(c.okupansiPersen);
    }

    printStatsRow("jarak_km", computeStats(jarak));
    printStatsRow("waktu_tempuh_menit", computeStats(waktu));
    printStatsRow("tingkat_kemacetan", computeStats(macet));
    printStatsRow("kapasitas_penumpang", computeStats(kapasitas));
    printStatsRow("penumpang_aktual", computeStats(penumpang));
    printStatsRow("frekuensi_per_hari", computeStats(frekuensi));
    printStatsRow("okupansi_persen", computeStats(okupansi));

    int congestion[5] = {0, 0, 0, 0, 0};
    for (const k07::Candidate& c : all) {
        if (c.tingkatKemacetan >= 0 && c.tingkatKemacetan <= 4) {
            ++congestion[c.tingkatKemacetan];
        }
    }
    std::cout << "kategori kemacetan | level 0=" << congestion[0]
              << " 1=" << congestion[1] << " 2=" << congestion[2]
              << " 3=" << congestion[3] << " 4=" << congestion[4] << '\n';

    int below = 0;
    int around = 0;
    int above = 0;
    for (const k07::Candidate& c : valid) {
        if (c.okupansiPersen < 65.0) {
            ++below;
        } else if (c.okupansiPersen <= 75.0) {
            ++around;
        } else {
            ++above;
        }
    }
    std::cout << "kategori okupansi (deskriptif, bukan ambang skor) | "
                 "<65%="
              << below << " 65-75%=" << around << " >75%=" << above << '\n';
}

void printScoreSummary(const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [3] RINGKASAN SKOR M1 / M2 / S ==\n";
    std::cout << "skor | min | max | mean | median | q1 | q3\n";
    std::vector<double> m1;
    std::vector<double> m2;
    std::vector<double> s;
    for (const k07::Candidate& c : valid) {
        m1.push_back(c.m1);
        m2.push_back(c.m2);
        s.push_back(c.s);
    }
    printStatsRow("M1", computeStats(m1));
    printStatsRow("M2", computeStats(m2));
    printStatsRow("S", computeStats(s));

    std::vector<Scored> scored;
    for (const k07::Candidate& c : valid) {
        scored.push_back(Scored{&c, c.s, c.m1, c.m2});
    }
    const std::vector<Scored> ordered = rankOrder(scored);
    std::cout << "ranking baseline (top 5): ";
    for (std::size_t i = 0; i < ordered.size() && i < 5; ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        std::cout << ordered[i].candidate->idRute << "("
                  << fixed2(ordered[i].s) << ")";
    }
    std::cout << '\n';
}

void printRelationships(const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [4] HUBUNGAN VARIABEL (karakteristik data sintetis) ==\n";
    std::vector<double> jarak;
    std::vector<double> waktu;
    std::vector<double> frekuensi;
    std::vector<double> macet;
    std::vector<double> kapasitas;
    std::vector<double> okupansi;
    std::vector<double> kecepatan;
    for (const k07::Candidate& c : valid) {
        jarak.push_back(c.jarakKm);
        waktu.push_back(c.waktuTempuhMenit);
        frekuensi.push_back(static_cast<double>(c.frekuensiPerHari));
        macet.push_back(static_cast<double>(c.tingkatKemacetan));
        kapasitas.push_back(static_cast<double>(c.kapasitasPenumpang));
        okupansi.push_back(c.okupansiPersen);
        kecepatan.push_back(c.jarakKm / (c.waktuTempuhMenit / 60.0));
    }
    std::cout << "jarak~waktu pearson_r=" << fixed6(pearson(jarak, waktu))
              << '\n';
    std::cout << "jarak~frekuensi pearson_r="
              << fixed6(pearson(jarak, frekuensi)) << '\n';
    std::cout << "kemacetan~waktu pearson_r=" << fixed6(pearson(macet, waktu))
              << '\n';
    std::cout << "kemacetan~jarak pearson_r="
              << fixed6(pearson(macet, jarak)) << '\n';
    std::cout << "kemacetan~kecepatan_implisit pearson_r="
              << fixed6(pearson(macet, kecepatan)) << '\n';
    std::cout << "jarak~kecepatan_implisit pearson_r="
              << fixed6(pearson(jarak, kecepatan)) << '\n';
    std::cout << "kecepatan_implisit~waktu pearson_r="
              << fixed6(pearson(kecepatan, waktu)) << '\n';
    std::cout << "kapasitas~frekuensi pearson_r="
              << fixed6(pearson(kapasitas, frekuensi)) << '\n';
    std::cout << "kapasitas~okupansi pearson_r="
              << fixed6(pearson(kapasitas, okupansi)) << '\n';

    int levelCount[5] = {0, 0, 0, 0, 0};
    double levelJarak[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
    double levelWaktu[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
    double levelKecepatan[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
    for (const k07::Candidate& c : valid) {
        const int level = c.tingkatKemacetan;
        if (level < 0 || level > 4) {
            continue;
        }
        ++levelCount[level];
        levelJarak[level] += c.jarakKm;
        levelWaktu[level] += c.waktuTempuhMenit;
        levelKecepatan[level] += c.jarakKm / (c.waktuTempuhMenit / 60.0);
    }
    std::cout << "level | n | mean_jarak | mean_waktu | mean_kecepatan\n";
    for (int level = 0; level <= 4; ++level) {
        const double n = static_cast<double>(levelCount[level]);
        std::cout << "macet_" << level << " | " << levelCount[level] << " | "
                  << fixed2(n > 0.0 ? levelJarak[level] / n : 0.0) << " | "
                  << fixed2(n > 0.0 ? levelWaktu[level] / n : 0.0) << " | "
                  << fixed2(n > 0.0 ? levelKecepatan[level] / n : 0.0)
                  << '\n';
    }
    std::cout << "INFO | korelasi di atas adalah karakteristik rancangan data "
                 "sintetis, bukan bukti empiris atau kausal.\n";
}

void printOutliers(const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [5] OUTLIER (fence IQR 1.5) ==\n";

    auto scan = [](const std::string& label,
                   const std::vector<k07::Candidate>& records,
                   double (*getter)(const k07::Candidate&)) {
        std::vector<double> values;
        for (const k07::Candidate& c : records) {
            values.push_back(getter(c));
        }
        const Stats stats = computeStats(values);
        const double iqr = stats.q3 - stats.q1;
        const double low = stats.q1 - 1.5 * iqr;
        const double high = stats.q3 + 1.5 * iqr;
        std::string ids;
        int count = 0;
        for (const k07::Candidate& c : records) {
            const double value = getter(c);
            if (value < low || value > high) {
                if (!ids.empty()) {
                    ids += ",";
                }
                ids += c.idRute;
                ++count;
            }
        }
        std::cout << label << " | fence=[" << fixed2(low) << ","
                  << fixed2(high) << "] | outliers=" << count;
        if (!ids.empty()) {
            std::cout << " | " << ids;
        }
        std::cout << '\n';
    };

    scan("jarak_km", valid,
         [](const k07::Candidate& c) { return c.jarakKm; });
    scan("waktu_tempuh_menit", valid,
         [](const k07::Candidate& c) { return c.waktuTempuhMenit; });
    scan("kapasitas_penumpang", valid,
         [](const k07::Candidate& c) {
             return static_cast<double>(c.kapasitasPenumpang);
         });
    scan("penumpang_aktual", valid,
         [](const k07::Candidate& c) {
             return static_cast<double>(c.penumpangAktual);
         });
    scan("frekuensi_per_hari", valid,
         [](const k07::Candidate& c) {
             return static_cast<double>(c.frekuensiPerHari);
         });
    scan("okupansi_persen", valid,
         [](const k07::Candidate& c) { return c.okupansiPersen; });

    double minSpeed = std::numeric_limits<double>::infinity();
    double maxSpeed = 0.0;
    int implausible = 0;
    for (const k07::Candidate& c : valid) {
        const double hours = c.waktuTempuhMenit / 60.0;
        const double speed = c.jarakKm / hours;
        if (speed < minSpeed) {
            minSpeed = speed;
        }
        if (speed > maxSpeed) {
            maxSpeed = speed;
        }
        if (!(speed > 0.0 && speed <= 120.0)) {
            ++implausible;
        }
    }
    std::cout << "unit_sanity implisit_km_per_jam | min=" << fixed2(minSpeed)
              << " max=" << fixed2(maxSpeed)
              << " di luar(0,120]=" << implausible << '\n';
}

bool normalizationIgnoresInvalid() {
    k07::LinkedList validOnly;
    validOnly.append(makeCandidate("V1", "10.0", "20.0", "1", "40", "28",
                                   "10"));
    validOnly.append(makeCandidate("V2", "20.0", "40.0", "3", "60", "42",
                                   "20"));
    k07::LinkedList withInvalid;
    withInvalid.append(makeCandidate("V1", "10.0", "20.0", "1", "40", "28",
                                     "10"));
    withInvalid.append(makeCandidate("X1", "1000.0", "0.0", "9", "0", "-5",
                                     "0"));
    withInvalid.append(makeCandidate("V2", "20.0", "40.0", "3", "60", "42",
                                     "20"));

    std::string message;
    if (!k07::computeM1(validOnly, message)) {
        return false;
    }
    if (!k07::computeM1(withInvalid, message)) {
        return false;
    }
    const k07::Node* a = validOnly.head();
    const k07::Node* b = withInvalid.head();
    if (a == nullptr || b == nullptr) {
        return false;
    }
    const k07::Node* a2 = a->next;
    const k07::Node* b2 =
        (b->next != nullptr) ? b->next->next : nullptr;
    if (a2 == nullptr || b2 == nullptr) {
        return false;
    }
    return approx(a->data.scoreJarak, b->data.scoreJarak, 1e-12) &&
           approx(a2->data.scoreJarak, b2->data.scoreJarak, 1e-12);
}

void validateDerived(const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [6] KONSISTENSI TURUNAN & NORMALISASI ==\n";

    double minJarak = valid.front().jarakKm;
    double maxJarak = valid.front().jarakKm;
    double minWaktu = valid.front().waktuTempuhMenit;
    double maxWaktu = valid.front().waktuTempuhMenit;
    double minKapasitas = valid.front().kapasitasPenumpang;
    double maxKapasitas = valid.front().kapasitasPenumpang;
    double minFrekuensi = valid.front().frekuensiPerHari;
    double maxFrekuensi = valid.front().frekuensiPerHari;
    for (const k07::Candidate& c : valid) {
        if (c.jarakKm < minJarak) minJarak = c.jarakKm;
        if (c.jarakKm > maxJarak) maxJarak = c.jarakKm;
        if (c.waktuTempuhMenit < minWaktu) minWaktu = c.waktuTempuhMenit;
        if (c.waktuTempuhMenit > maxWaktu) maxWaktu = c.waktuTempuhMenit;
        if (c.kapasitasPenumpang < minKapasitas)
            minKapasitas = c.kapasitasPenumpang;
        if (c.kapasitasPenumpang > maxKapasitas)
            maxKapasitas = c.kapasitasPenumpang;
        if (c.frekuensiPerHari < minFrekuensi)
            minFrekuensi = c.frekuensiPerHari;
        if (c.frekuensiPerHari > maxFrekuensi)
            maxFrekuensi = c.frekuensiPerHari;
    }

    bool okupansiOk = true;
    bool componentsInRange = true;
    bool componentsMatch = true;
    bool aggregateOk = true;
    for (const k07::Candidate& c : valid) {
        const double expectedOkupansi =
            static_cast<double>(c.penumpangAktual) /
            static_cast<double>(c.kapasitasPenumpang) * 100.0;
        okupansiOk = okupansiOk && approx(c.okupansiPersen, expectedOkupansi,
                                          1e-9);

        const double expectedJarak =
            100.0 * (maxJarak - c.jarakKm) / (maxJarak - minJarak);
        const double expectedWaktu =
            100.0 * (maxWaktu - c.waktuTempuhMenit) / (maxWaktu - minWaktu);
        const double expectedKapasitas =
            100.0 * (static_cast<double>(c.kapasitasPenumpang) - minKapasitas) /
            (maxKapasitas - minKapasitas);
        const double expectedFrekuensi =
            100.0 * (static_cast<double>(c.frekuensiPerHari) - minFrekuensi) /
            (maxFrekuensi - minFrekuensi);
        const double expectedMacet =
            100.0 - static_cast<double>(c.tingkatKemacetan) * 25.0;

        componentsMatch = componentsMatch &&
                          approx(c.scoreJarak, expectedJarak, 1e-9) &&
                          approx(c.scoreWaktu, expectedWaktu, 1e-9) &&
                          approx(c.scoreKemacetan, expectedMacet, 1e-9) &&
                          approx(c.scoreKapasitas, expectedKapasitas, 1e-9) &&
                          approx(c.scoreFrekuensi, expectedFrekuensi, 1e-9);

        componentsInRange = componentsInRange && c.scoreJarak >= 0.0 &&
                            c.scoreJarak <= 100.0 && c.scoreWaktu >= 0.0 &&
                            c.scoreWaktu <= 100.0 &&
                            c.scoreKemacetan >= 0.0 &&
                            c.scoreKemacetan <= 100.0 &&
                            c.scoreKapasitas >= 0.0 &&
                            c.scoreKapasitas <= 100.0 &&
                            c.scoreOkupansi >= 0.0 &&
                            c.scoreOkupansi <= 100.0 &&
                            c.scoreFrekuensi >= 0.0 &&
                            c.scoreFrekuensi <= 100.0;

        const double expectedM1 = k07::kM1JarakWeight * c.scoreJarak +
                                  k07::kM1WaktuWeight * c.scoreWaktu +
                                  k07::kM1KemacetanWeight * c.scoreKemacetan;
        const double expectedM2 = k07::kM2KapasitasWeight * c.scoreKapasitas +
                                  k07::kM2OkupansiWeight * c.scoreOkupansi +
                                  k07::kM2FrekuensiWeight * c.scoreFrekuensi;
        const double expectedS =
            k07::kFinalM1Weight * expectedM1 + k07::kFinalM2Weight * expectedM2;
        aggregateOk = aggregateOk && approx(c.m1, expectedM1, 1e-9) &&
                      approx(c.m2, expectedM2, 1e-9) &&
                      approx(c.s, expectedS, 1e-9);
    }

    check(approx(k07::m1WeightTotal(), 1.0, 1e-12) &&
              approx(k07::m2WeightTotal(), 1.0, 1e-12) &&
              approx(k07::finalWeightTotal(), 1.0, 1e-12),
          "Total bobot baseline tepat 100% (M1, M2, final)");
    check(okupansiOk, "okupansi = penumpang/kapasitas*100 konsisten");
    check(componentsMatch,
          "Skor indikator cocok dengan normalisasi min-maks baseline");
    check(componentsInRange, "Semua skor indikator berada pada 0..100");
    check(aggregateOk, "M1, M2, dan S konsisten dengan bobot baseline");

    double out = 0.0;
    check(k07::costScore(5.0, 5.0, 5.0, out) && approx(out, 50.0),
          "max==min COST -> skor 50");
    check(k07::benefitScore(5.0, 5.0, 5.0, out) && approx(out, 50.0),
          "max==min BENEFIT -> skor 50");
    check(!k07::costScore(5.0, 10.0, 0.0, out),
          "Rentang terbalik COST ditolak (bukan skor diam-diam)");
    check(!k07::benefitScore(5.0, 10.0, 0.0, out),
          "Rentang terbalik BENEFIT ditolak");
    check(!k07::occupancyPercent(10, 0, out),
          "Pembagian nol okupansi (kapasitas 0) ditolak");
    check(!k07::occupancyPercent(-1, 10, out),
          "Penumpang negatif ditolak untuk okupansi");
    check(k07::occupancyScore(140.0, out) && approx(out, 0.0),
          "Skor okupansi jauh di atas target dibatasi 0");
    check(k07::occupancyScore(0.0, out) && approx(out, 0.0),
          "Skor okupansi 0% dibatasi 0");
    check(normalizationIgnoresInvalid(),
          "Normalisasi hanya memakai record VALID (invalid diabaikan)");
}

void sensitivity(const std::vector<k07::Candidate>& valid) {
    std::cout << "\n== [7] ANALISIS SENSITIVITAS WHAT-IF (baseline tidak "
                 "diubah) ==\n";
    std::cout << "Baseline tetap: M1=0.35/0.40/0.25, M2=0.50/0.30/0.20, "
                 "S=0.50*M1+0.50*M2.\n";

    const Scenario baseline{"baseline", 0.35, 0.40, 0.25, 0.50, 0.30,
                            0.20,   0.50, 0.50};
    const std::vector<Scenario> scenarios = {
        baseline,
        {"M1_waktu_dominan", 0.25, 0.50, 0.25, 0.50, 0.30, 0.20, 0.50, 0.50},
        {"M1_jarak_dominan", 0.45, 0.35, 0.20, 0.50, 0.30, 0.20, 0.50, 0.50},
        {"M1_macet_dominan", 0.30, 0.30, 0.40, 0.50, 0.30, 0.20, 0.50, 0.50},
        {"M2_kapasitas_dominan", 0.35, 0.40, 0.25, 0.60, 0.25, 0.15, 0.50,
         0.50},
        {"M2_okupansi_dominan", 0.35, 0.40, 0.25, 0.40, 0.40, 0.20, 0.50,
         0.50},
        {"final_M1_dominan", 0.35, 0.40, 0.25, 0.50, 0.30, 0.20, 0.60, 0.40},
        {"final_M2_dominan", 0.35, 0.40, 0.25, 0.50, 0.30, 0.20, 0.40, 0.60},
    };

    std::vector<Scored> baselineScored = scoreWith(valid, baseline);
    const std::vector<Scored> baselineOrdered = rankOrder(baselineScored);

    bool baselineMatchesProduction = true;
    for (const k07::Candidate& c : valid) {
        for (const Scored& item : baselineScored) {
            if (item.candidate->idRute == c.idRute) {
                baselineMatchesProduction =
                    baselineMatchesProduction && approx(item.s, c.s, 1e-9);
            }
        }
    }
    check(baselineMatchesProduction,
          "Skenario baseline reproduksi S produksi (bobot tidak berubah)");

    std::string baselineTop1 = baselineOrdered.empty()
                                   ? ""
                                   : baselineOrdered.front().candidate->idRute;
    std::string baselineTop3;
    for (std::size_t i = 0; i < baselineOrdered.size() && i < 3; ++i) {
        if (i > 0) {
            baselineTop3 += ",";
        }
        baselineTop3 += baselineOrdered[i].candidate->idRute;
    }
    std::cout << "baseline top1=" << baselineTop1 << " top3=" << baselineTop3
              << '\n';
    std::cout << "skenario | top1 | top3 | spearman_vs_baseline | max_move | "
                 "top1_sama\n";

    bool top1StableAll = true;
    bool spearmanAbove090 = true;
    for (const Scenario& scenario : scenarios) {
        const std::vector<Scored> scored = scoreWith(valid, scenario);
        const std::vector<Scored> ordered = rankOrder(scored);
        std::string top3;
        for (std::size_t i = 0; i < ordered.size() && i < 3; ++i) {
            if (i > 0) {
                top3 += ",";
            }
            top3 += ordered[i].candidate->idRute;
        }
        const double rho = spearman(baselineScored, scored);

        const std::vector<double> baseRanks = averageRanks(baselineOrdered);
        const std::vector<double> scenRanks = averageRanks(ordered);
        auto rankOf = [](const std::vector<Scored>& ord,
                         const std::vector<double>& ranks,
                         const std::string& id) -> double {
            for (std::size_t i = 0; i < ord.size(); ++i) {
                if (ord[i].candidate->idRute == id) {
                    return ranks[i];
                }
            }
            return 0.0;
        };
        double maxMove = 0.0;
        for (const Scored& item : baselineOrdered) {
            const double db = rankOf(baselineOrdered, baseRanks,
                                     item.candidate->idRute);
            const double dr =
                rankOf(ordered, scenRanks, item.candidate->idRute);
            const double move = std::fabs(db - dr);
            if (move > maxMove) {
                maxMove = move;
            }
        }
        const bool sameTop1 =
            !ordered.empty() &&
            ordered.front().candidate->idRute == baselineTop1;
        if (!sameTop1) {
            top1StableAll = false;
        }
        if (rho < 0.90) {
            spearmanAbove090 = false;
        }
        std::cout << scenario.name << " | "
                  << (ordered.empty() ? "-" : ordered.front().candidate->idRute)
                  << " | " << top3 << " | " << fixed6(rho) << " | "
                  << fixed2(maxMove) << " | " << (sameTop1 ? "ya" : "tidak")
                  << '\n';
    }

    check(top1StableAll,
          "Peringkat 1 tetap sama pada semua skenario what-if");
    check(spearmanAbove090,
          "Korelasi peringkat (Spearman) >= 0.90 pada semua skenario");
    std::cout << "CATATAN | skenario what-if hanya eksplorasi sensitivitas; "
                 "bobot baseline di source tidak diubah.\n";
}

}

int main(int argc, char* argv[]) {
    const std::string path =
        (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    std::cout << "== TAHAP 11 — VALIDATOR, STATISTIK, SENSITIVITAS ==\n";
    std::cout << "dataset=" << path << '\n';

    k07::LinkedList list;
    const k07::LoadReport report = k07::loadCsvIntoList(path, list);
    std::string message;
    const bool scored = k07::computeAllScores(list, message);

    const std::vector<k07::Candidate> all = collectAll(list);
    const std::vector<k07::Candidate> valid = collectValid(list);

    validateStructure(path, report, list, all, valid);

    check(scored, "Perhitungan skor M1/M2/S berhasil");

    if (!valid.empty() && scored) {
        printDescriptive(all, valid);
        printScoreSummary(valid);
        printRelationships(valid);
        printOutliers(valid);
        validateDerived(valid);
        sensitivity(valid);
    } else {
        std::cout << "Tidak dapat melanjutkan statistik: tidak ada record "
                     "VALID atau skor gagal.\n";
        ++failures;
    }

    std::cout << "\nRingkasan validasi: " << (checks - failures) << "/"
              << checks << " PASS, " << failures << " FAIL\n";
    return failures == 0 ? 0 : 1;
}
