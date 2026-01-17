#!/usr/bin/env bash
rm -rf rx_dumps
../build/rx_seqcrc32 /dev/ttyUSB0 921600 480000
