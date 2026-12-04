# SmartSort: Adaptive Hybrid Sorting with Pareto Performance Analysis

## 1. Abstract
SmartSort is a C++ benchmarking project that compares classical sorting algorithms with hybrid variants. Hybrid Merge Sort and Hybrid Quick Sort switch to Insertion Sort when a subarray becomes smaller than a configurable threshold. The program measures runtime, comparisons, data movements, swaps, and correctness over multiple input sizes and input distributions. Python scripts visualize the benchmark results and identify non-dominated choices using a two-objective Pareto analysis of runtime and comparisons.

## 2. Problem Statement
Different sorting algorithms behave differently depending on input size and input distribution. A single algorithm may not provide the best practical performance in every situation. The project investigates whether hybrid algorithms that use a simple sorting method on small subproblems can improve practical performance, and how competing algorithms trade off runtime against operation counts.

## 3. Objectives
- Implement Merge Sort, Quick Sort, Heap Sort, Insertion Sort, Hybrid Merge Sort, and Hybrid Quick Sort.
- Apply a threshold-based switch to Insertion Sort for small subarrays.
- Test five data distributions and multiple input sizes.
- Measure runtime and algorithmic operation counts.
- Verify every result for sorted order and value preservation.
- Generate charts and identify the Pareto front.
- Experiment with different thresholds instead of assuming one threshold is always optimal.

## 4. Tools and Technologies
C++17, g++, Python 3, pandas, matplotlib, and Visual Studio Code.

## 5. Proposed Methodology
1. Generate a reproducible dataset for a selected size and distribution.
2. Give each algorithm a fresh copy of the same dataset.
3. Time only the sorting operation and repeat the run several times.
4. Record average runtime, comparisons, moves, swaps, threshold, and correctness in CSV.
5. Repeat across algorithms, sizes, and distributions.
6. Run a separate threshold experiment for the hybrid algorithms.
7. Generate runtime and Pareto charts from the CSV files.

## 6. Threshold-Based Hybrid Design
For a subarray of length `k`:
- If `k <= threshold`, use Insertion Sort on that subarray.
- Otherwise, continue splitting/partitioning with Merge Sort or Quick Sort.

The threshold is a configurable empirical parameter. The program does not continuously measure the speed of algorithms while sorting; it uses the threshold chosen before the run.

## 7. Algorithms and Complexity
| Algorithm | Average Time | Worst Time | Typical Extra Space |
|---|---|---|---|
| Insertion Sort | O(n²) | O(n²) | O(1) |
| Merge Sort | O(n log n) | O(n log n) | O(n) |
| Quick Sort | O(n log n) | O(n²) | O(log n) average stack |
| Heap Sort | O(n log n) | O(n log n) | O(1) auxiliary |
| Hybrid Merge Sort | O(n log n) | O(n log n) | O(n) |
| Hybrid Quick Sort | O(n log n) average | O(n²) | O(log n) typical stack |

## 8. Experimental Setup
Record the computer processor, RAM, operating system, compiler version, compiler flags, threshold, repetitions, and date of testing. Use optimized compilation (`-O2`).

## 9. Results and Discussion
Insert the generated charts:
- `graphs/output/runtime_random.png`
- `graphs/output/runtime_by_dataset.png`
- `graphs/output/pareto_front.png`
- `graphs/output/threshold_hybrid_merge.png`
- `graphs/output/threshold_hybrid_quick.png`

Discuss observed results from your own CSV data. Do not assume that a hybrid algorithm always wins; explain results in terms of measured data and the machine/compiler used.

## 10. Pareto Analysis
The project minimizes two objectives: average runtime and number of comparisons at the largest tested random input size. A result is Pareto-dominated if another result is no worse on both objectives and strictly better on at least one. The remaining results form the Pareto front. This shows trade-offs instead of selecting a winner based on only one metric.

## 11. Limitations
- Benchmark results can vary with operating system load, compiler, hardware, and run-to-run noise.
- Comparison, move, and swap counters represent different operation types and should not be treated as identical units.
- Quick Sort can still have quadratic worst-case time despite median-of-three pivot selection.
- The threshold is empirical and may not be optimal for all machines or datasets.

## 12. Conclusion
Summarize which algorithms were fastest for the tested distributions, whether hybrid algorithms helped, what threshold trends appeared, and which algorithms were non-dominated in the Pareto analysis. Base all claims on generated results.

## 13. Future Scope
- Add automatic threshold selection using repeated calibration runs.
- Add more pivot strategies and additional distributions.
- Compare memory consumption and cache behavior.
- Add a graphical interface for choosing algorithms, input sizes, and thresholds.

## 14. References
1. Cormen, Leiserson, Rivest, and Stein, *Introduction to Algorithms*.
2. Sedgewick and Wayne, *Algorithms*.
3. C++ reference documentation for `std::chrono`, vectors, and algorithms.
4. pandas and matplotlib official documentation.
