#include "frame.hpp"
#include "net.hpp"
#include <arpa/inet.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>

// Usage: server [port] [logfile]   (handles one client, localhost only)
int main(int argc, char** argv) {
    const int port = argc > 1 ? std::atoi(argv[1]) : 5555;
    std::ofstream log(argc > 2 ? argv[2] : "frames.csv");
    if (!log) { std::cerr << "cannot open log file\n"; return 1; }

    Fd listener(::socket(AF_INET, SOCK_STREAM, 0));
    int yes = 1;
    ::setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<std::uint16_t>(port));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::bind(listener.get(), reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0 ||
        ::listen(listener.get(), 1) < 0) { std::perror("listen"); return 1; }

    Fd client(::accept(listener.get(), nullptr, nullptr));
    if (client.get() < 0) { std::perror("accept"); return 1; }

    log << "id,dlc,data\n";
    Wire w{};
    int ok = 0, bad = 0;
    while (recvAll(client.get(), w.data(), w.size())) {
        const auto f = decode(w);
        if (!f) { ++bad; continue; }
        log << std::hex << std::uppercase << f->id << ',' << int(f->dlc) << ',';
        for (int i = 0; i < f->dlc; ++i)
            log << std::setw(2) << std::setfill('0') << int(f->data[i]);
        log << std::dec << std::endl;   // flush so Ctrl+C loses nothing
        ++ok;
    }
    std::cout << "received " << ok << " frames, rejected " << bad << '\n';
}
