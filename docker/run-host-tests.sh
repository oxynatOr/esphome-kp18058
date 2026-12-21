#!/bin/sh
# Runs inside the gcc container: builds and runs the host test (simulated chip on the bit-banged bus).
set -eu
g++ -std=c++17 -O1 -Wall -Wextra -Werror -I/src/tests/host/stubs -I/src/components/kp18058 -o /tmp/kp18058_test /src/tests/host/test.cpp
/tmp/kp18058_test
