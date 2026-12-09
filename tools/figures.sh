#!/bin/sh
# The pictures the documentation shows, each taken by the command line from
# the machine it is a picture of. `make figures` writes them beside the pages
# that cite them; `make test-figures` writes them again somewhere else and
# insists the two agree, so a picture cannot outlive the machine that drew it.
#
# usage: figures.sh EMULATOR ROMS OUTPUT
set -eu

emulator=$1
roms=$2
output=$3

mkdir -p "$output/docs/cpc" "$output/docs/spectrum"

shoot() {
  "$emulator" boot --roms "$roms" "$@" > /dev/null
}

# A CPC's picture has its lines doubled and twice a Spectrum's pixels across;
# @2x in its name says it is drawn at twice the scale it is meant to be seen at.
shoot --machine cpc6128 --screenshot "$output/docs/cpc/ready@2x.png"
shoot --machine cpc6128 --type 'BORDER 6\n' --wait 10 --full-raster \
  --screenshot "$output/docs/cpc/raster@2x.png"
shoot --machine spectrum48 --screenshot "$output/docs/spectrum/sinclair.png"
shoot --machine spectrum48 --type 'b2\n' --wait 20 --full-raster \
  --screenshot "$output/docs/spectrum/raster.png"
shoot --machine spectrumplus2 --screenshot "$output/docs/spectrum/menu.png"
shoot --machine cpc6128 --type 'PRINT 2+2\n' \
  --screenshot "$output/docs/cpc/sum@2x.png" \
  --writes "$output/docs/cpc/writes@2x.png"
