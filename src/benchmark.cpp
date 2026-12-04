#include "benchmark.h"
#include <algorithm>
#include <chrono>
#include <random>

using namespace std;
using namespace std::chrono;

vector<int> makeDataset(int n, const string& kind, unsigned int seed) {
    vector<int> a(n);
    mt19937 rng(seed);
    uniform_int_distribution<int> dist(0, max(1, n * 10));
    for (int i = 0; i < n; ++i) a[i] = dist(rng);
    if (kind == "Sorted") sort(a.begin(), a.end());
    else if (kind == "Reverse") { sort(a.begin(), a.end()); reverse(a.begin(), a.end()); }
    else if (kind == "NearlySorted") {
        sort(a.begin(), a.end());
        if (n > 1) {
            int changes = max(1, n / 100);
            uniform_int_distribution<int> idx(0, n - 1);
            for (int k = 0; k < changes; ++k) swap(a[idx(rng)], a[idx(rng)]);
        }
    } else if (kind == "Duplicates") {
        uniform_int_distribution<int> small(0, 19);
        for (int& x : a) x = small(rng);
    }
    return a;
}

static bool sortedCorrectly(const vector<int>& a, const vector<int>& original) {
    if (!is_sorted(a.begin(), a.end())) return false;
    vector<int> x = a, y = original;
    sort(x.begin(), x.end()); sort(y.begin(), y.end());
    return x == y;
}

BenchmarkResult benchmarkOne(const string& algorithm, const string& datasetName,
                             const vector<int>& input, int threshold, int repetitions) {
    vector<int> output;
    Metrics lastMetrics;
    double totalMs = 0.0;
    repetitions = max(1, repetitions);
    for (int rep = 0; rep < repetitions; ++rep) {
        output = input;
        Metrics m;
        auto start = steady_clock::now();
        if (algorithm == "Insertion Sort") insertionSort(output, m);
        else if (algorithm == "Merge Sort") mergeSort(output, m);
        else if (algorithm == "Quick Sort") quickSort(output, m);
        else if (algorithm == "Heap Sort") heapSort(output, m);
        else if (algorithm == "Hybrid Merge") hybridMergeSort(output, m, threshold);
        else if (algorithm == "Hybrid Quick") hybridQuickSort(output, m, threshold);
        auto end = steady_clock::now();
        totalMs += duration<double, milli>(end - start).count();
        if (rep == repetitions - 1) lastMetrics = m;
    }
    BenchmarkResult r;
    r.algorithm = algorithm; r.dataset = datasetName; r.size = static_cast<int>(input.size());
    r.timeMs = totalMs / repetitions; r.comparisons = lastMetrics.comparisons;
    r.moves = lastMetrics.moves; r.swaps = lastMetrics.swaps;
    r.correct = sortedCorrectly(output, input); r.threshold = threshold;
    return r;
}
