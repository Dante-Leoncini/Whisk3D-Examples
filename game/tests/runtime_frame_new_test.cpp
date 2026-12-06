#include "RuntimeFrameNew.h"

#include <ctime>
#include <iostream>
#include <vector>

// Objeto minimo para probar la identidad (puntero, serial) sin linkear el Core.
struct Object { unsigned serial; };

static int failures = 0;

static void Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        failures++;
    }
}

static bool LegacyContains(const std::vector<NewRuntime>& entries, const NewRuntime& key) {
    for (size_t i = 0; i < entries.size(); i++)
        if (entries[i].o == key.o && entries[i].serial == key.serial) return true;
    return false;
}

static unsigned nextRandomState = 1;
static unsigned NextRandom() {
    nextRandomState = nextRandomState * 1664525u + 1013904223u;
    return nextRandomState;
}

static void CheckEquivalent(const std::vector<Object>& objects,
                            const std::vector<NewRuntime>& legacy,
                            const RuntimeFrameNew& current) {
    for (size_t i = 0; i < objects.size(); i++) {
        const NewRuntime key = { &objects[i], objects[i].serial };
        Check(current.contains(key) == LegacyContains(legacy, key), "membership differs from vector scan");
        const NewRuntime reused = { &objects[i], objects[i].serial + 1000 };
        Check(current.contains(reused) == LegacyContains(legacy, reused), "serial mismatch differs from vector scan");
    }
}

static void TestEquivalence() {
    std::vector<Object> objects(32);
    for (size_t i = 0; i < objects.size(); i++) objects[i].serial = (unsigned)i + 1;
    std::vector<NewRuntime> legacy;
    RuntimeFrameNew current;

    Check(current.empty(), "new frame starts empty");
    CheckEquivalent(objects, legacy, current);

    // Duplicados y reutilizacion de una misma direccion con otro serial.
    const NewRuntime first = { &objects[0], objects[0].serial };
    current.add(first); legacy.push_back(first);
    current.add(first); legacy.push_back(first);
    const NewRuntime reused = { &objects[0], objects[1].serial };
    current.add(reused); legacy.push_back(reused);
    CheckEquivalent(objects, legacy, current);

    current.clear(); legacy.clear();
    Check(current.empty(), "clear empties the frame");
    CheckEquivalent(objects, legacy, current);

    // Secuencia determinista de altas, limpiezas y consultas, incluidos duplicados.
    for (int step = 0; step < 2000; step++) {
        const unsigned operation = NextRandom() % 20;
        if (operation == 0) {
            current.clear();
            legacy.clear();
        } else if (operation < 8) {
            Object& object = objects[NextRandom() % objects.size()];
            const unsigned serial = (operation == 7) ? object.serial + 1000 : object.serial;
            const NewRuntime entry = { &object, serial };
            current.add(entry);
            legacy.push_back(entry);
        }
        CheckEquivalent(objects, legacy, current);
    }
}

static double Benchmark(const std::vector<Object>& objects, size_t spawnCount, bool indexed,
                        unsigned& hits) {
    std::vector<NewRuntime> legacy;
    RuntimeFrameNew current;
    for (size_t i = 0; i < spawnCount; i++) {
        const NewRuntime entry = { &objects[i], objects[i].serial };
        legacy.push_back(entry);
        current.add(entry);
    }

    const int rounds = 5;
    hits = 0;
    const std::clock_t begin = std::clock();
    for (int round = 0; round < rounds; round++) {
        for (size_t i = 0; i < objects.size(); i++) {
            const NewRuntime key = { &objects[i], objects[i].serial };
            const bool found = indexed ? (!current.empty() && current.contains(key))
                                       : (!legacy.empty() && LegacyContains(legacy, key));
            if (found) hits++;
        }
    }
    return double(std::clock() - begin) / CLOCKS_PER_SEC;
}

static void TestBenchmark() {
    const size_t objectCount = 10000;
    std::vector<Object> objects(objectCount);
    for (size_t i = 0; i < objects.size(); i++) objects[i].serial = (unsigned)i + 1;
    const size_t counts[] = { 0, 1, 10, 100, 1000 };
    for (size_t c = 0; c < sizeof(counts) / sizeof(counts[0]); c++) {
        unsigned legacyHits = 0, indexedHits = 0;
        const double legacy = Benchmark(objects, counts[c], false, legacyHits);
        const double indexed = Benchmark(objects, counts[c], true, indexedHits);
        Check(legacyHits == indexedHits, "benchmark hit counts differ");
        Check(indexedHits == (unsigned)(counts[c] * 5), "benchmark hit count is wrong");
        std::cout << "BENCH N=" << objectCount << " S=" << counts[c]
                  << " legacy_ms=" << legacy * 1000.0
                  << " set_ms=" << indexed * 1000.0
                  << " speedup=" << (indexed > 0 ? legacy / indexed : 0) << '\n';
    }
}

int main() {
    TestEquivalence();
    TestBenchmark();
    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "PASS: RuntimeFrameNew matches the vector scan\n";
    return 0;
}
