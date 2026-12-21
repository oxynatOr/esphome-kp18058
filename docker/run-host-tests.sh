#!/bin/sh
# Runs inside the gcc container: builds and runs the host tests (simulated chip on the bit-banged bus, colour temperature table).
set -eu
FLAGS="-std=c++17 -O1 -Wall -Wextra -Werror -I/src/tests/host/stubs"
g++ $FLAGS -I/src/components/kp18058 -o /tmp/kp18058_test /src/tests/host/test.cpp
g++ $FLAGS -I/src/components/rgbw_ct_table -o /tmp/ct_table_test /src/tests/host/test_ct_table.cpp
/tmp/kp18058_test
echo "-- rgbw_ct_table"
/tmp/ct_table_test
