#ifndef SORTING_ALGORITHMS_H
#define SORTING_ALGORITHMS_H

#include <string>
#include <vector>

struct Metrics {
    long long comparisons = 0;
    long long moves = 0;
    long long swaps = 0;
};

void insertionSort(std::vector<int>& a, Metrics& m);
void mergeSort(std::vector<int>& a, Metrics& m);
void quickSort(std::vector<int>& a, Metrics& m);
void heapSort(std::vector<int>& a, Metrics& m);
void hybridMergeSort(std::vector<int>& a, Metrics& m, int threshold);
void hybridQuickSort(std::vector<int>& a, Metrics& m, int threshold);

#endif
