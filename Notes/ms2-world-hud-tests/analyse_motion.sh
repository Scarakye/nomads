# bash analyse_motion.sh [probe_motion] : reads Saved/QA/ms2-world-hud/motion (measure_motion.py) or .../probe_motion (probe_motion.py). No Editor needed.
H=F:/UnrealProjects/Nomads; N=${1:-motion}; D=$H/nomads_v1/Saved/QA/ms2-world-hud/$N; S=analyse_motion; [ "$N" = probe_motion ] && S=analyse_probe
powershell -NoProfile -ExecutionPolicy Bypass -File $H/Notes/ms2-world-hud-tests/to_bmp.ps1 $D
"/c/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe" $H/Notes/ms2-world-hud-tests/$S.py $D | tee $D/result.txt
rm -rf $D/bmp
