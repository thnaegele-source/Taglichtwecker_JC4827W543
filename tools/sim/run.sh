#!/bin/sh
# Vorschau ohne Board: tools/sim/run.sh  (braucht g++, python3 mit pillow) -> tools/sim/build/*.png
set -e
cd "$(dirname "$0")"
mkdir -p build
R=../..
{ for f in $R/Taglichtwecker_JC4827W543.ino $(ls $R/*.ino | grep -v Taglichtwecker_JC); do cat "$f"; echo; done; } > build/sketch.inc
${PYTHON:-python3} -c "from PIL import Image; open('build/panorama.rgb','wb').write(Image.open('../panorama_480x272.png').convert('RGB').tobytes())"
for f in sim.cpp $R/Ui.cpp $R/Panorama.cpp $R/Weather.cpp $R/HomeAssistant.cpp $R/Firmware.cpp $R/Globals.cpp; do
  g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wno-unused-function -Wno-format-truncation -Imock -I$R -I. -c "$f" -o "build/$(basename "$f").o" &
done
wait
g++ -fsanitize=address,undefined build/*.o -o build/sim
ASAN_OPTIONS=detect_leaks=0 ./build/sim
${PYTHON:-python3} -c "
from PIL import Image; import glob,os
for p in glob.glob('build/*.ppm'): Image.open(p).save(p[:-3]+'png'); os.remove(p)"
