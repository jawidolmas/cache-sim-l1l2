#include <iostream>
#include <iomanip>
#include <cstdint>
#include "../src/trace_reader.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "usage: test_trace FILE\n";
        return 1;
    }

    TraceReader reader(argv[1]);
    if (!reader.is_open()) {
        std::cerr << "cannot open file\n";
        return 1;
    }

    TraceEntry entry;
    uint64_t count = 0;

    while (reader.next(entry)) {
        if (count < 20) {
            std::cout << ' ' << entry.type << ' '
                      << std::hex << std::setw(8) << std::setfill('0')
                      << entry.address
                      << std::dec << std::setfill(' ')
                      << ',' << entry.size << '\n';
        }
        count++;
    }

    std::cerr << "entries: " << count << '\n';
    return 0;
}