import csv, sys, glob, statistics

prefix = sys.argv[1]
files = sorted(glob.glob(f"results/{prefix}_run*.csv"))
if not files:
    print(f"No file found for prefix '{prefix}'")
    sys.exit(1)

# config -> threads -> list of times
data = {}
counts = {}

for f in files:
    with open(f) as fh:
        reader = csv.DictReader(fh)
        for row in reader:
            t = int(row["threads"])
            for cfg in ["merge_static", "merge_dynamic", "binary_static", "binary_dynamic"]:
                data.setdefault(cfg, {}).setdefault(t, []).append(float(row[f"{cfg}_time_s"]))
                counts[(cfg, t)] = int(row[f"{cfg}_triangles"])

print(f"{'config':<18} {'threads':>7} {'median_s':>12} {'p90_s':>12} {'triangles':>12}")
for cfg in ["merge_static", "merge_dynamic", "binary_static", "binary_dynamic"]:
    for t in sorted(data[cfg].keys()):
        times = sorted(data[cfg][t])
        med = statistics.median(times)
        p90 = times[int(0.9 * (len(times) - 1))]
        print(f"{cfg:<18} {t:>7} {med:>12.6f} {p90:>12.6f} {counts[(cfg,t)]:>12}")
