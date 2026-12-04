from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "results"
OUT = ROOT / "graphs" / "output"
OUT.mkdir(parents=True, exist_ok=True)

main_file = RESULTS / "benchmark_results.csv"
threshold_file = RESULTS / "threshold_results.csv"
if not main_file.exists():
    raise SystemExit("Missing results/benchmark_results.csv. Run the C++ benchmark first.")

# Load and validate benchmark data
df = pd.read_csv(main_file)

required_columns = [
    "Algorithm", "Dataset", "Size", "Time_ms",
    "Comparisons", "Moves", "Correct"
]

missing = [col for col in required_columns if col not in df.columns]

if missing:
    raise ValueError(f"Missing required columns: {', '.join(missing)}")

df["Time_ms"] = pd.to_numeric(df["Time_ms"], errors="coerce")
df["Comparisons"] = pd.to_numeric(df["Comparisons"], errors="coerce")
df["Moves"] = pd.to_numeric(df["Moves"], errors="coerce")
df["Size"] = pd.to_numeric(df["Size"], errors="coerce")

df = df.dropna(subset=["Algorithm", "Dataset", "Size", "Time_ms", "Comparisons"])

if df.empty:
    raise ValueError("No valid benchmark records available for graph generation.")

# 1: runtime vs input size for random input
random_df = df[df["Dataset"] == "Random"]
plt.figure()
for name, group in random_df.groupby("Algorithm"):
    group = group.sort_values("Size")
    plt.plot(group["Size"], group["Time_ms"], marker="o", label=name)
plt.title("Sorting Algorithm Runtime on Random Data", fontsize=14, fontweight="bold")
plt.xlabel("Number of elements", fontsize=11)
plt.ylabel("Average runtime (ms)", fontsize=11)
plt.xticks(fontsize=9)
plt.yticks(fontsize=9)
plt.legend()
plt.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig(OUT / "runtime_random.png", dpi=180)
plt.close()

# 2: runtime across input distributions at the largest size
largest = int(df["Size"].max())
largest_df = df[df["Size"] == largest]
pivot = largest_df.pivot(index="Dataset", columns="Algorithm", values="Time_ms")
ax = pivot.plot(kind="bar")
ax.set_title(f"Runtime by Dataset Type ({largest:,} elements)")
ax.set_xlabel("Dataset")
ax.set_ylabel("Average runtime (ms)")
plt.xticks(rotation=20, ha="right")
plt.tight_layout()
plt.savefig(OUT / "runtime_by_dataset.png", dpi=180)
plt.close()

# 3: comparisons vs time Pareto scatter, at largest random input.
pareto = df[(df["Dataset"] == "Random") & (df["Size"] == largest)].copy()
pareto = pareto.dropna(subset=["Time_ms", "Comparisons"])
# A point is dominated when another is no worse on both measures and better on at least one.
front = []
for idx, row in pareto.iterrows():
    dominated = False
    for jdx, other in pareto.iterrows():
        if idx == jdx:
            continue
        no_worse = other["Time_ms"] <= row["Time_ms"] and other["Comparisons"] <= row["Comparisons"]
        strictly_better = other["Time_ms"] < row["Time_ms"] or other["Comparisons"] < row["Comparisons"]
        if no_worse and strictly_better:
            dominated = True
            break
    if not dominated:
        front.append(row)
front_df = pd.DataFrame(front).sort_values("Time_ms") if front else pd.DataFrame(columns=pareto.columns)
plt.figure()
plt.scatter(pareto["Time_ms"], pareto["Comparisons"])
for _, row in pareto.iterrows():
    plt.annotate(row["Algorithm"], (row["Time_ms"], row["Comparisons"]), xytext=(5, 4), textcoords="offset points")
if not front_df.empty:
    plt.plot(front_df["Time_ms"], front_df["Comparisons"], marker="o", linestyle="--", label="Pareto front")
    plt.legend()
plt.title(f"Pareto Analysis: Time vs Comparisons ({largest:,} random elements)")
plt.xlabel("Average runtime (ms) — lower is better")
plt.ylabel("Number of comparisons — lower is better")
plt.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig(OUT / "pareto_front.png", dpi=180)
plt.close()

# Save the non-dominated set and an aggregate CSV for the report.
front_df.to_csv(OUT / "pareto_front.csv", index=False)
summary = df.groupby(["Algorithm", "Dataset"], as_index=False).agg(
    mean_time_ms=("Time_ms", "mean"),
    mean_comparisons=("Comparisons", "mean"),
    mean_moves=("Moves", "mean"),
    all_runs_correct=("Correct", "all"),
)
summary.to_csv(OUT / "summary_by_algorithm_dataset.csv", index=False)

if threshold_file.exists():
    tdf = pd.read_csv(threshold_file)
    tdf["Time_ms"] = pd.to_numeric(tdf["Time_ms"], errors="coerce")
    for algorithm, group in tdf.groupby("Algorithm"):
        plt.figure()
        for n, sub in group.groupby("Size"):
            sub = sub.sort_values("Threshold")
            plt.plot(sub["Threshold"], sub["Time_ms"], marker="o", label=f"n={int(n):,}")
        plt.title(f"Threshold Tuning — {algorithm}")
        plt.xlabel("Insertion-sort threshold")
        plt.ylabel("Average runtime (ms)")
        plt.legend()
        plt.grid(True, alpha=0.3)
        plt.tight_layout()
        safe = algorithm.lower().replace(" ", "_")
        plt.savefig(OUT / f"threshold_{safe}.png", dpi=180)
        plt.close()

print("Graphs and analysis created in graphs/output/")
print("- runtime_random.png")
print("- runtime_by_dataset.png")
print("- pareto_front.png")
print("- pareto_front.csv")
print("- summary_by_algorithm_dataset.csv")
