#!/bin/sh
# Host simulation: builds every project source except main.c as C++ against
# sim/xc.h, in both CLOCK_FPGA_RENDER modes, and runs all scenarios.
# Needs g++. Screenshots (PPM) go to sim/out.
set -e
cd "$(dirname "$0")/.."
mkdir -p sim/build sim/out
SRC=$(ls *.c | grep -v '^main\.c$')
CXX="g++ -std=c++17 -O2 -Wall -Wextra -Wno-unknown-pragmas -I sim -I ."
$CXX -x c++ $SRC -x none sim/sim.cpp -o sim/build/sim_pic
$CXX -DCLOCK_FPGA_RENDER=1 -x c++ $SRC -x none sim/sim.cpp -o sim/build/sim_fpga
rc=0
for s in fresh edit cancel timeout nortc stuck; do sim/build/sim_pic $s sim/out || rc=1; done
sim/build/sim_fpga fpga sim/out || rc=1
sim/build/sim_fpga migrate sim/out || rc=1
exit $rc
