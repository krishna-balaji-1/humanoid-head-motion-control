"""Build and check both firmware variants, then plot the first two turns."""
import csv
from pathlib import Path
import subprocess
import tempfile
import matplotlib.pyplot as plt

root = Path(__file__).resolve().parents[1]
fig, axes = plt.subplots(2, 1, figsize=(9, 5), sharex=True)
fig.subplots_adjust(left=.14, right=.96, top=.78, bottom=.13, hspace=.22)
fig.text(.14,.91,"Two ways to turn the head",fontsize=18,weight="bold",color="#16283d")
fig.text(.14,.85,"D4 rotation   /   Simulated commands   /   5 ms update interval",color="#445770")
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "replay.exe"
    for mode, label, color in [(0,"Exponential","#ba481c"),(1,"Minimum jerk","#006d76")]:
        subprocess.run(["g++","-std=c++17","-Isimulation",f"-DUSE_QUINTIC={mode}",
                        "simulation/replay.cpp","-o",str(exe)],check=True,cwd=root)
        data = subprocess.check_output([str(exe)],text=True)
        rows = list(csv.DictReader(data.splitlines()))
        assert len(rows)==3601
        x = [int(r["ms"])/1000 for r in rows[:601]]
        y = [int(r["D4"]) for r in rows[:601]]
        axes[0].plot(x,y,lw=2.2,label=label,color=color)
        # Average the rate over 50 ms to reduce integer pulse quantization.
        axes[1].plot([t-.025 for t in x[10:]],[(b-a)/.05 for a,b in zip(y,y[10:])],
                     color=color,lw=1.8)
        print(label, "passed; D4 at 1100 and 2600 ms:",y[220],y[520])
axes[0].legend(frameon=False,loc="upper left",ncol=2)
for ax, label in zip(axes, ["Pulse width (µs)","Rate (µs/s)"]):
    ax.set_xlim(0,3)
    ax.grid(color="#e5eaf0")
    ax.spines[:].set_visible(False)
    ax.tick_params(length=0,pad=6,colors="#445770")
    ax.set_ylabel(label)
    ax.axvline(1.5,color="#64748b",ls="--",lw=1)
axes[1].set_xlabel("Time (s)")
fig.savefig(root/"docs/replay.png",dpi=160)
