#include "frame.hpp"
#include "net.hpp"
#include <arpa/inet.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

// Usage: client [port] [sim | CAN interface such as vcan0]
int main(int argc, char** argv) {
    const int port = argc > 1 ? std::atoi(argv[1]) : 5555;
    const std::string source = argc > 2 ? argv[2] : "sim";

    Fd tcp(::socket(AF_INET, SOCK_STREAM, 0));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<std::uint16_t>(port));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::connect(tcp.get(), reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) {
        std::perror("connect"); return 1;
    }
    auto forward = [&](const Frame& f) {
        const Wire w = encode(f);
        return sendAll(tcp.get(), w.data(), w.size());
    };

    if (source == "sim") {                      // simulated vehicle speed frames
        for (int speed = 0; speed <= 100; speed += 5) {
            Frame f{0x5A0, 1, {static_cast<std::uint8_t>(speed)}};
            if (!forward(f)) return 1;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        return 0;
    }

    Fd can(::socket(PF_CAN, SOCK_RAW, CAN_RAW));
    sockaddr_can ca{};
    ca.can_family = AF_CAN;
    ca.can_ifindex = static_cast<int>(::if_nametoindex(source.c_str()));
    if (can.get() < 0 || ca.can_ifindex == 0 ||
        ::bind(can.get(), reinterpret_cast<sockaddr*>(&ca), sizeof ca) < 0) {
        std::cerr << "cannot open CAN interface " << source << '\n'; return 1;
    }
    can_frame in{};
    while (::read(can.get(), &in, sizeof in) == static_cast<ssize_t>(sizeof in)) {
        if (in.can_id & (CAN_RTR_FLAG | CAN_ERR_FLAG)) continue;   // data frames only
        Frame f;
        f.id = in.can_id & CAN_EFF_MASK;
        f.dlc = in.can_dlc;
        std::memcpy(f.data.data(), in.data, f.dlc);
        if (!forward(f)) return 1;
    }
}
