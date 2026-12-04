#include "sorting_algorithms.h"
#include <algorithm>
#include <utility>

using std::vector;

static void insertionRange(vector<int>& a, int lo, int hi, Metrics& m) {
    for (int i = lo + 1; i <= hi; ++i) {
        int key = a[i];
        int j = i - 1;
        while (j >= lo) {
            ++m.comparisons;
            if (a[j] > key) {
                a[j + 1] = a[j];
                ++m.moves;
                --j;
            } else break;
        }
        a[j + 1] = key;
        ++m.moves;
    }
}

void insertionSort(vector<int>& a, Metrics& m) {
    if (!a.empty()) insertionRange(a, 0, static_cast<int>(a.size()) - 1, m);
}

static void mergeRange(vector<int>& a, int lo, int mid, int hi, Metrics& m) {
    vector<int> left(a.begin() + lo, a.begin() + mid + 1);
    vector<int> right(a.begin() + mid + 1, a.begin() + hi + 1);
    int i = 0, j = 0, k = lo;
    while (i < static_cast<int>(left.size()) && j < static_cast<int>(right.size())) {
        ++m.comparisons;
        if (left[i] <= right[j]) a[k++] = left[i++];
        else a[k++] = right[j++];
        ++m.moves;
    }
    while (i < static_cast<int>(left.size())) { a[k++] = left[i++]; ++m.moves; }
    while (j < static_cast<int>(right.size())) { a[k++] = right[j++]; ++m.moves; }
}

static void mergeRangeSort(vector<int>& a, int lo, int hi, Metrics& m, int threshold, bool hybrid) {
    if (lo >= hi) return;
    if (hybrid && hi - lo + 1 <= threshold) { insertionRange(a, lo, hi, m); return; }
    int mid = lo + (hi - lo) / 2;
    mergeRangeSort(a, lo, mid, m, threshold, hybrid);
    mergeRangeSort(a, mid + 1, hi, m, threshold, hybrid);
    mergeRange(a, lo, mid, hi, m);
}

void mergeSort(vector<int>& a, Metrics& m) {
    if (!a.empty()) mergeRangeSort(a, 0, static_cast<int>(a.size()) - 1, m, 1, false);
}

void hybridMergeSort(vector<int>& a, Metrics& m, int threshold) {
    if (threshold < 2) threshold = 2;
    if (!a.empty()) mergeRangeSort(a, 0, static_cast<int>(a.size()) - 1, m, threshold, true);
}

// Median-of-three pivot reduces the chance of pathological behavior on sorted inputs.
static int medianOfThree(vector<int>& a, int lo, int hi, Metrics& m) {
    int mid = lo + (hi - lo) / 2;
    if (a[lo] > a[mid]) { ++m.comparisons; std::swap(a[lo], a[mid]); ++m.swaps; }
    else ++m.comparisons;
    if (a[mid] > a[hi]) { ++m.comparisons; std::swap(a[mid], a[hi]); ++m.swaps; }
    else ++m.comparisons;
    if (a[lo] > a[mid]) { ++m.comparisons; std::swap(a[lo], a[mid]); ++m.swaps; }
    else ++m.comparisons;
    std::swap(a[mid], a[hi - 1]); ++m.swaps;
    return a[hi - 1];
}

static int partition3(vector<int>& a, int lo, int hi, Metrics& m) {
    if (hi - lo < 2) {
        int pivot = a[hi];
        int i = lo - 1;
        for (int j = lo; j < hi; ++j) { ++m.comparisons; if (a[j] < pivot) { ++i; std::swap(a[i], a[j]); ++m.swaps; } }
        std::swap(a[i + 1], a[hi]); ++m.swaps;
        return i + 1;
    }
    int pivot = medianOfThree(a, lo, hi, m);
    int i = lo, j = hi - 1;
    while (true) {
        while (true) { ++i; ++m.comparisons; if (!(a[i] < pivot)) break; }
        while (true) { --j; ++m.comparisons; if (!(a[j] > pivot)) break; }
        if (i >= j) break;
        std::swap(a[i], a[j]); ++m.swaps;
    }
    std::swap(a[i], a[hi - 1]); ++m.swaps;
    return i;
}

static void quickRange(vector<int>& a, int lo, int hi, Metrics& m, int threshold, bool hybrid) {
    // Recurse into the smaller side first to limit stack depth.
    while (lo < hi) {
        if (hybrid && hi - lo + 1 <= threshold) { insertionRange(a, lo, hi, m); return; }
        int p = partition3(a, lo, hi, m);
        if (p - lo < hi - p) {
            quickRange(a, lo, p - 1, m, threshold, hybrid);
            lo = p + 1;
        } else {
            quickRange(a, p + 1, hi, m, threshold, hybrid);
            hi = p - 1;
        }
    }
}

void quickSort(vector<int>& a, Metrics& m) {
    if (a.size() > 1) quickRange(a, 0, static_cast<int>(a.size()) - 1, m, 1, false);
}
void hybridQuickSort(vector<int>& a, Metrics& m, int threshold) {
    if (threshold < 2) threshold = 2;
    if (a.size() > 1) quickRange(a, 0, static_cast<int>(a.size()) - 1, m, threshold, true);
}

static void siftDown(vector<int>& a, int n, int root, Metrics& m) {
    while (true) {
        int largest = root, left = 2 * root + 1, right = 2 * root + 2;
        if (left < n) { ++m.comparisons; if (a[left] > a[largest]) largest = left; }
        if (right < n) { ++m.comparisons; if (a[right] > a[largest]) largest = right; }
        if (largest == root) return;
        std::swap(a[root], a[largest]); ++m.swaps;
        root = largest;
    }
}
void heapSort(vector<int>& a, Metrics& m) {
    int n = static_cast<int>(a.size());
    for (int i = n / 2 - 1; i >= 0; --i) siftDown(a, n, i, m);
    for (int end = n - 1; end > 0; --end) {
        std::swap(a[0], a[end]); ++m.swaps;
        siftDown(a, end, 0, m);
    }
}
