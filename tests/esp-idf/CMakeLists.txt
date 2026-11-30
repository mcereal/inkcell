# inkcell on an ESP32-S3, checked against the golden sheet: every gallery page rendered on the
# chip, hashed as examples/gallery hashes it, and compared with tests/golden/manifest.txt. A page
# that matches is a page whose pixels are the host's to the bit - the rasteriser's integer
# arithmetic is the same on a 32-bit Xtensa as on a 64-bit desktop.
#
# CI builds it. On a board - an ESP32-S3 with 16 MB of flash and 8 MB of octal PSRAM, such as
# an N16R8 module; a page is 3 MB - it prints the result:
#
#   . $IDF_PATH/export.sh
#   idf.py set-target esp32s3 build
#   idf.py -p <port> flash monitor      # "inkcell golden: N pages, 0 differ, K skipped ..."
#
# A page too large for the board's PSRAM is skipped, not failed: on 8 MB the two wide scenes
# (scaffold_wide at 2240x1260, dashboard at 1600x1000) do not fit.
cmake_minimum_required(VERSION 3.16)
# The golden sheet is drawn with the emoji pack.
set(INKCELL_EMOJI ON CACHE BOOL "Compile the emoji pack into inkcell")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(inkcell-esp-idf-golden)
