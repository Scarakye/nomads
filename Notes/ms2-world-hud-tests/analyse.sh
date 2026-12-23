# bash analyse.sh <folder under Saved/QA/ms2-world-hud>
H=F:/UnrealProjects/Nomads; D=$H/nomads_v1/Saved/QA/ms2-world-hud/$1
powershell -NoProfile -ExecutionPolicy Bypass -File $H/Notes/ms2-world-hud-tests/to_bmp.ps1 $D
"/c/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe" $H/Notes/ms2-world-hud-tests/analyse_exposure.py $D
