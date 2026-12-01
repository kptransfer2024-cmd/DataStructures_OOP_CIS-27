import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results.csv")

print("Total records:", len(df))

data = df.copy()

if data.empty:
    raise ValueError("No simulation data available.")

algorithms = ["Random", "Greedy", "BFS", "Hybrid"]

print("Final experiment records:", len(data))


summary = data.groupby("Algorithm").agg(
    Games=("Food", "count"),
    AverageFood=("Food", "mean"),
    MedianFood=("Food", "median"),
    StdFood=("Food", "std"),
    MaxFood=("Food", "max"),
    AverageSteps=("Steps", "mean"),
    AverageBFSCalls=("BFSCalls", "mean"),
    AverageTimeMs=("TimeMs", "mean")
)

summary = summary.reindex(algorithms)

summary["TimePerStepUs"] = (
    summary["AverageTimeMs"]
    / summary["AverageSteps"] * 1000
)

outcomes = pd.crosstab(
    data["Algorithm"], data["Status"]
)

outcomes = outcomes.reindex(
    index=algorithms,
    columns=["WON", "DEAD", "TIMEOUT"],
    fill_value=0
)

print("\nSummary Statistics:")
print(summary.round(3).to_string())

print("\nGame Outcomes:")
print(outcomes)



colors = [
    "tab:gray",
    "tab:green",
    "tab:blue",
    "tab:orange"
]



food_groups = []
labels = []

for algorithm in algorithms:

    scores = data[data["Algorithm"] == algorithm]["Food"]

    food_groups.append(scores)

    labels.append(
        f"{algorithm}\nMean: {scores.mean():.1f}"
    )

fig, ax = plt.subplots(figsize=(8, 5))

box = ax.boxplot(
    food_groups,
    patch_artist=True,
    showmeans=True
)

for patch, color in zip(box["boxes"], colors):
    patch.set_facecolor(color)
    patch.set_alpha(0.6)

ax.set_xticks(range(1, 5))
ax.set_xticklabels(labels)

ax.set_title("Which Snake Eats More?")
ax.set_ylabel("Food Eaten")
ax.set_ylim(0, 105)
ax.grid(axis="y", alpha=0.25)

fig.tight_layout()
fig.savefig("food_distribution.png", dpi=300)



fig, ax = plt.subplots(figsize=(8, 5))

for algorithm, color in zip(algorithms, colors):

    x = summary.loc[algorithm, "TimePerStepUs"]
    y = summary.loc[algorithm, "AverageFood"]

    ax.scatter(x, y, color=color, s=120)

    ax.annotate(
        algorithm,
        (x, y),
        xytext=(8, 8),
        textcoords="offset points"
    )

ax.set_title("Thinking Fast or Eating More?")
ax.set_xlabel("CPU Time per Step (microseconds)")
ax.set_ylabel("Average Food Eaten")

ax.set_xlim(0, summary["TimePerStepUs"].max() * 1.2)
ax.set_ylim(0, summary["AverageFood"].max() * 1.2)

ax.grid(alpha=0.25)

fig.tight_layout()
fig.savefig("performance_tradeoff.png", dpi=300)



greedy = summary.loc["Greedy"]
bfs = summary.loc["BFS"]
hybrid = summary.loc["Hybrid"]

food_improvement = (
    hybrid["AverageFood"]
    / greedy["AverageFood"] - 1
) * 100

bfs_reduction = (
    1 - hybrid["AverageBFSCalls"]
    / bfs["AverageBFSCalls"]
) * 100

time_reduction = (
    1 - hybrid["TimePerStepUs"]
    / bfs["TimePerStepUs"]
) * 100

print("\nHybrid Performance:")

print(f"Food improvement over Greedy: {food_improvement:.2f}%")

print(f"BFS calls reduction: {bfs_reduction:.2f}%")

print(f"CPU time per step reduction: {time_reduction:.2f}%")

plt.show()