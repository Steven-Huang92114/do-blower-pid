"""python tools/plot.py day.csv docs/day.png"""
import csv
import sys
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

src, dst = sys.argv[1:3]
data = defaultdict(lambda: defaultdict(list))
for r in csv.DictReader(open(src)):
    for k in ("hour", "do", "hz", "our"):
        data[r["mode"]][k].append(float(r[k]))

INK, MUTED, GRID = "#191919", "#666666", "#e6e6e6"
COLOR = {"Fixed 50 Hz": "#257de0", "On/off": "#f47230", "PI": "#00b894"}
plt.rcParams.update({"font.size": 10, "text.color": INK, "axes.labelcolor": MUTED,
                     "xtick.color": MUTED, "ytick.color": MUTED})
fig, ax = plt.subplots(3, 1, figsize=(9, 7.5), sharex=True, height_ratios=[3, 3, 1.5])
for mode in ("Fixed 50 Hz", "On/off", "PI"):
    d = data[mode]
    lw = 1 if mode == "On/off" else 2
    ax[0].plot(d["hour"], d["do"], color=COLOR[mode], lw=lw, label=mode)
    ax[1].plot(d["hour"], d["hz"], color=COLOR[mode], lw=lw)
ax[2].plot(data["PI"]["hour"], data["PI"]["our"], color=MUTED, lw=2)
ax[0].axhline(2, color=INK, lw=0.8, ls=":")
ax[0].set_title("Dissolved oxygen, mg/L (setpoint 2.0)", loc="left")
ax[1].set_title("Blower frequency, Hz", loc="left")
ax[2].set_title("Oxygen demand (disturbance), mg/L/h", loc="left")
ax[2].set_xlabel("Hour of day")
for a in ax:
    a.grid(axis="y", color=GRID, lw=0.8)
    a.set_axisbelow(True)
    a.set_xlim(0, 24)
    a.set_xticks(range(0, 25, 3))
    a.tick_params(length=0)
    for s in a.spines.values():
        s.set_visible(False)
ax[0].set_ylim(0)
ax[1].set_ylim(0, 65)
fig.suptitle("Simulated day, not plant data", x=0.99, ha="right", fontsize=9, color=MUTED)
fig.legend(loc="upper left", ncol=3, frameon=False)
fig.tight_layout(rect=(0, 0, 1, 0.97))
fig.savefig(dst, dpi=130)
