#include "frame.hpp"
#include <cstdlib>
#include <iostream>

#define CHECK(x) if (!(x)) { std::cerr << "failed: " #x "\n"; return EXIT_FAILURE; }

int main() {
    const Frame in{0xDA0, 2, {0x34, 0x12}};
    const auto out = decode(encode(in));
    CHECK(out && out->id == in.id && out->dlc == 2 && out->data == in.data);

    Wire corrupted = encode(in);
    corrupted[5] ^= 0xFF;
    CHECK(!decode(corrupted));

    CHECK(!decode(encode(Frame{0x1, 9, {}})));          // length too long
    CHECK(!decode(encode(Frame{0x20000000, 0, {}})));   // id above 29 bits
    std::cout << "all tests passed\n";
}
