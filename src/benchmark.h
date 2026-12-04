#ifndef BENCHMARK_H
#define BENCHMARK_H
#include <string>
#include <vector>
#include "sorting_algorithms.h"

struct BenchmarkResult {
    std::string algorithm;
    std::string dataset;
    int size = 0;
    double timeMs = 0.0;
    long long comparisons = 0;
    long long moves = 0;
    long long swaps = 0;
    bool correct = false;
    int threshold = 0;
};

std::vector<int> makeDataset(int n, const std::string& kind, unsigned int seed);
BenchmarkResult benchmarkOne(const std::string& algorithm, const std::string& datasetName,
                             const std::vector<int>& input, int threshold, int repetitions);

#endif
