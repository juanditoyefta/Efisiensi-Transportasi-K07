#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr int kRecordCount = 30;
constexpr unsigned int kDefaultSeed = 42;

struct Archetype {
    double distMin;
    double distMax;
    double speedMin;
    double speedMax;
    int congMin;
    int congMax;
    int capMin;
    int capMax;
    double occMin;
    double occMax;
    int freqMin;
    int freqMax;
};

struct Route {
    std::string id;
    std::string name;
    double distanceKm;
    double travelMinutes;
    int congestion;
    int capacity;
    int passengers;
    int frequency;
};

const Archetype kArchetypes[6] = {
    {4.0, 12.0, 16.0, 24.0, 3, 4, 40, 70, 0.95, 1.30, 12, 20},
    {5.0, 14.0, 18.0, 26.0, 2, 4, 30, 50, 0.35, 0.65, 6, 12},
    {8.0, 20.0, 20.0, 30.0, 1, 3, 12, 28, 0.55, 0.85, 10, 18},
    {35.0, 80.0, 45.0, 65.0, 0, 2, 60, 90, 0.55, 0.80, 2, 6},
    {10.0, 25.0, 22.0, 32.0, 1, 3, 55, 85, 0.62, 0.78, 8, 14},
    {3.0, 10.0, 15.0, 22.0, 2, 4, 24, 45, 1.05, 1.45, 14, 22}};

const char* kRouteNames[kRecordCount] = {
    "Koridor Cendana",  "Koridor Beringin", "Koridor Melati",   "Koridor Kenanga",
    "Koridor Anggrek",  "Koridor Bakung",   "Koridor Flamboyan", "Koridor Akasia",
    "Koridor Mahoni",   "Koridor Randu",    "Koridor Sawo",     "Koridor Nangka",
    "Koridor Rambutan", "Koridor Durian",   "Koridor Mangga",   "Koridor Jambu",
    "Koridor Kedondong", "Koridor Salak",   "Koridor Sirsak",   "Koridor Markisa",
    "Koridor Kelapa",   "Koridor Pinang",   "Koridor Aren",     "Koridor Rotan",
    "Koridor Bambu",    "Koridor Pandan",   "Koridor Serai",    "Koridor Kayu Manis",
    "Koridor Pala",     "Koridor Cengkeh"};

double uniformReal(std::mt19937& rng, double lo, double hi) {
    std::uniform_real_distribution<double> dist(lo, hi);
    return dist(rng);
}

int uniformInt(std::mt19937& rng, int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(rng);
}

double roundToTenth(double value) {
    return std::round(value * 10.0) / 10.0;
}

}

int main(int argc, char* argv[]) {
    const unsigned int seed = kDefaultSeed;
    const std::string outputPath = (argc > 1) ? argv[1] : "data/dataset_synthetic.csv";

    std::mt19937 rng(seed);
    std::vector<Route> routes;
    routes.reserve(kRecordCount);

    int archetypeSeen[6] = {0, 0, 0, 0, 0, 0};

    for (int i = 0; i < kRecordCount; ++i) {
        const int archetypeIndex = i % 6;
        const Archetype& archetype = kArchetypes[archetypeIndex];

        const double distance =
            roundToTenth(uniformReal(rng, archetype.distMin, archetype.distMax));

        int congestion = uniformInt(rng, archetype.congMin, archetype.congMax);
        if (archetypeIndex == 3 && archetypeSeen[3] == 0) {
            congestion = 0;
        }
        if (archetypeIndex == 0 && archetypeSeen[0] == 0) {
            congestion = 4;
        }
        ++archetypeSeen[archetypeIndex];

        const double speed = uniformReal(rng, archetype.speedMin, archetype.speedMax);
        const double congestionFactor = 1.0 + 0.15 * congestion;
        double minutes = distance / speed * 60.0 * congestionFactor;
        minutes = roundToTenth(minutes + uniformReal(rng, -1.5, 1.5));
        if (minutes < 3.0) {
            minutes = 3.0;
        }

        const int capacity = uniformInt(rng, archetype.capMin, archetype.capMax);
        const double occupancyRate = uniformReal(rng, archetype.occMin, archetype.occMax);
        int passengers = static_cast<int>(std::llround(capacity * occupancyRate));
        if (passengers < 1) {
            passengers = 1;
        }

        int frequency = uniformInt(rng, archetype.freqMin, archetype.freqMax);
        frequency -= static_cast<int>(distance / 25.0);
        if (frequency < 1) {
            frequency = 1;
        }

        Route route;
        route.id = "R";
        if (i + 1 < 10) {
            route.id += "00";
        } else if (i + 1 < 100) {
            route.id += '0';
        }
        route.id += std::to_string(i + 1);
        route.name = kRouteNames[i];
        route.distanceKm = distance;
        route.travelMinutes = minutes;
        route.congestion = congestion;
        route.capacity = capacity;
        route.passengers = passengers;
        route.frequency = frequency;

        routes.push_back(route);
    }

    routes[22].distanceKm = routes[4].distanceKm;
    routes[22].travelMinutes = routes[4].travelMinutes;
    routes[22].congestion = routes[4].congestion;
    routes[22].capacity = routes[4].capacity;
    routes[22].passengers = routes[4].passengers;
    routes[22].frequency = routes[4].frequency;

    std::ofstream out(outputPath);
    if (!out) {
        std::cerr << "Gagal membuka file output: " << outputPath << '\n';
        return 1;
    }

    out << "id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,"
           "kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed\n";
    out << std::fixed << std::setprecision(1);
    for (const Route& route : routes) {
        out << route.id << ',' << route.name << ',' << route.distanceKm << ','
            << route.travelMinutes << ',' << route.congestion << ',' << route.capacity
            << ',' << route.passengers << ',' << route.frequency << ",SYNTHETIC," << seed
            << '\n';
    }
    out.close();

    if (!out) {
        std::cerr << "Gagal menulis file output: " << outputPath << '\n';
        return 1;
    }

    int overCapacity = 0;
    int congestionCounts[5] = {0, 0, 0, 0, 0};
    double minDistance = routes.front().distanceKm;
    double maxDistance = routes.front().distanceKm;
    double minTime = routes.front().travelMinutes;
    double maxTime = routes.front().travelMinutes;

    for (const Route& route : routes) {
        if (route.passengers > route.capacity) {
            ++overCapacity;
        }
        ++congestionCounts[route.congestion];
        if (route.distanceKm < minDistance) {
            minDistance = route.distanceKm;
        }
        if (route.distanceKm > maxDistance) {
            maxDistance = route.distanceKm;
        }
        if (route.travelMinutes < minTime) {
            minTime = route.travelMinutes;
        }
        if (route.travelMinutes > maxTime) {
            maxTime = route.travelMinutes;
        }
    }

    std::cout << "Dataset dibuat: " << outputPath << '\n';
    std::cout << "Jumlah record: " << routes.size() << '\n';
    std::cout << "Seed: " << seed << '\n';
    std::cout << "Data origin: SYNTHETIC\n";
    std::cout << "Over capacity: " << overCapacity << '\n';
    std::cout << "Congestion level 0-4: " << congestionCounts[0] << ' ' << congestionCounts[1]
              << ' ' << congestionCounts[2] << ' ' << congestionCounts[3] << ' '
              << congestionCounts[4] << '\n';
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Jarak km min/max: " << minDistance << " / " << maxDistance << '\n';
    std::cout << "Waktu menit min/max: " << minTime << " / " << maxTime << '\n';

    return 0;
}
