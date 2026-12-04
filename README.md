# SmartSort: Adaptive Hybrid Sorting and Pareto Analysis

## Project overview
SmartSort compares Merge Sort, Quick Sort, Heap Sort, Hybrid Merge Sort, and Hybrid Quick Sort. Hybrid algorithms use Insertion Sort for small partitions once the partition size is at or below a configurable threshold. The project records execution time, comparisons, data movements, swaps, and output correctness.

## Requirements
- C++17 compiler (`g++` from MinGW-w64 or another GCC installation)
- Python 3.10 or newer
- Python packages listed in `requirements.txt`

## Folder structure
```text
SmartSort/
├── src/
│   ├── main.cpp
│   ├── sorting_algorithms.h
│   ├── sorting_algorithms.cpp
│   ├── benchmark.h
│   └── benchmark.cpp
├── results/                 # generated CSV files
├── graphs/
│   ├── graphs.py
│   └── output/              # generated PNG graphs and analysis CSVs
├── reports/                 # place report and presentation here
├── requirements.txt
└── README.md
```

## Build and run (PowerShell, from the SmartSort root)
```powershell
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp src/sorting_algorithms.cpp src/benchmark.cpp -o SmartSort.exe
.\SmartSort.exe
```
Optional arguments are threshold and repetitions:
```powershell
.\SmartSort.exe 32 5
```
This means insertion-sort threshold 32 and 5 timing repetitions. Benchmark CSV files are written to `results/`.

## Install Python dependencies and create graphs
```powershell
python -m pip install -r requirements.txt
python graphs/graphs.py
```
Generated charts and Pareto data appear in `graphs/output/`.

## Datasets and experiments
The benchmark tests random, sorted, reverse-sorted, nearly-sorted, and duplicate-heavy inputs at sizes 1,000; 5,000; 10,000; 50,000; and 100,000. The threshold experiment tests thresholds 8, 16, 24, 32, 48, 64, 96, and 128 on 10,000; 50,000; and 100,000 random elements.

## Metrics and interpretation
- Runtime is averaged over repeated runs. Data generation and copying occur outside the timed section.
- Comparisons counts algorithmic key comparisons where instrumented.
- Moves counts assignments made by insertion/merge routines; swaps counts explicit swaps. These are useful operation indicators but are not interchangeable, so interpret them separately.
- Correctness checks both sorted order and preservation of the original values.
- Pareto analysis minimizes runtime and comparison count at the largest random input size. A result is non-dominated if no other algorithm is at least as good on both measures and strictly better on one.

## Complexity overview
| Algorithm | Average time | Worst-case time | Extra space (typical) |
|---|---:|---:|---:|
| Insertion Sort | O(n²) | O(n²) | O(1) |
| Merge Sort | O(n log n) | O(n log n) | O(n) |
| Quick Sort | O(n log n) | O(n²) | O(log n) average recursion |
| Heap Sort | O(n log n) | O(n log n) | O(1) auxiliary |
| Hybrid Merge | O(n log n) | O(n log n) | O(n) |
| Hybrid Quick | O(n log n) average | O(n²) | O(log n) typical stack with smaller-side recursion |

## Important experimental note
The threshold of 32 is an initial value, not a universal optimum. Use `threshold_results.csv` and the threshold charts to discuss how the best threshold can vary by algorithm, machine, compiler, and input distribution. The hybrid versions switch based on subarray size; they do not continuously measure CPU speed at runtime.


## SmartSort 2.0: automatic benchmark recommendations

The upgraded C++ menu adds four modes:
1. Full benchmark plus the existing threshold experiment, then recommendations.
2. Custom benchmark: enter size, dataset type, threshold and repetitions; all five sorting algorithms are tested.
3. Analyze a previously saved benchmark CSV without rerunning algorithms.
4. Run the full benchmark and analyze both the new results and the backed-up previous CSV.

Build from the SmartSort project root:
```powershell
g++ -std=c++17 -O2 -Wall -Wextra .\src\main.cpp .\src\sorting_algorithms.cpp .\src\benchmark.cpp -o SmartSort.exe
```
Run the interactive menu:
```powershell
.\SmartSort.exe
```
You can also use command-line modes:
```powershell
.\SmartSort.exe 32 3 --full
.\SmartSort.exe 32 3 --custom
.\SmartSort.exe 32 3 --analyze results/benchmark_results.csv
.\SmartSort.exe 32 3 --both
```
For `--custom`, the program asks for the array size, dataset type, hybrid threshold, and repetitions. Custom measurements are appended to `results/custom_benchmark_results.csv`.

### How the balanced Pareto recommendation works
Only correct results are eligible. Results are compared only when they have the same dataset and input size. A candidate is Pareto-dominated if another correct candidate has both no higher runtime and no higher comparison count, and is strictly better in at least one metric. The program then recommends a non-dominated candidate with the lowest average of normalized runtime and normalized comparison count. Equal weighting is used. This is a balanced recommendation for the measured scenario, not a universal claim that one algorithm is always best.

Recommendation files are written separately for each input CSV, for example:
- `results/recommendations_benchmark_results.csv`
- `results/recommendations_benchmark_results_previous.csv`
- `results/recommendations_custom_benchmark_results.csv`

Before a full benchmark overwrites `results/benchmark_results.csv`, its previous version is copied to `results/benchmark_results_previous.csv`. The original five algorithms, datasets, correctness validation, CSV fields, and threshold experiment remain in place. Run `python graphs/graphs.py` after the benchmark to refresh charts.

## SmartSort 2.0: automatic custom threshold tuning

For menu option 2, the program asks for array size, dataset, and timing repetitions only. It automatically tests Hybrid Merge and Hybrid Quick at thresholds 8, 16, 24, 32, 48, 64, 96, and 128, alongside Merge Sort, Quick Sort, and Heap Sort. The current custom CSV is backed up to `results/custom_benchmark_results_previous.csv` before a new custom run. Recommendations compare only correct results for the same dataset and input size, find the Pareto frontier for runtime and comparisons, and choose the lowest equal-weight normalized score among frontier candidates. For a hybrid winner, the recommended threshold is shown explicitly.

Compile on Windows from the project root:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra .\src\main.cpp .\src\sorting_algorithms.cpp .\src\benchmark.cpp -o SmartSort.exe
```
