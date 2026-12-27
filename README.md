# CAN telemetry over TCP (C++17, Linux)

`client` reads CAN frames (SocketCAN or a built-in simulator), sends them over TCP,
and `server` validates them and writes a CSV log. Both use localhost only.

## Build and test
    cmake -S . -B build && cmake --build build
    ctest --test-dir build --output-on-failure

## Run without CAN
    ./build/server 5555 frames.csv     # terminal 1
    ./build/client 5555 sim            # terminal 2

## Run with a virtual CAN bus (needs sudo, can-utils)
    sudo modprobe vcan
    sudo ip link add dev vcan0 type vcan
    sudo ip link set up vcan0
    ./build/server                     # terminal 1
    ./build/client 5555 vcan0          # terminal 2
    cansend vcan0 5A0#64               # terminal 3

## Git practice: one branch and commit per change
1. Filter by CAN ID from the command line
2. Add timestamps to the log
3. Reconnect if the server restarts
