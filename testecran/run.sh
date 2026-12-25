#!/bin/sh
# Génère les images de l'écran (T-Dongle) sur PC dans images/ : ./run.sh (après une compilation pio de tdongle, pour les bibliothèques)
cd "$(dirname "$0")" && L=../.pio/libdeps/tdongle && mkdir -p build images && cp ../src/screen.cpp build/ &&
g++ -std=gnu++17 -O1 -w -DLCD_PINS=1,2,3,4,5,6 -DBTN_PIN=0 -DARDUINO=100 -Ibuild -Istubs -I../src -I"$L/Adafruit GFX Library/src" -I$L/U8g2_for_Adafruit_GFX/src \
  main.cpp "$L/Adafruit GFX Library/src/Adafruit_GFX.cpp" $L/U8g2_for_Adafruit_GFX/src/U8g2_for_Adafruit_GFX.cpp -x c $L/U8g2_for_Adafruit_GFX/src/u8g2_fonts.c -o build/ecran &&
rm -f images/* && build/ecran && python3 -c "
import glob
from PIL import Image
for f in glob.glob('images/*.ppm'):
    Image.open(f).resize((640, 320), Image.NEAREST).save(f[:-4] + '.png')
" && rm images/*.ppm && ls images
