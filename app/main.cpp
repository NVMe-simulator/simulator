#include <iostream>

#include <src/core/ssd.h>

int main() {
    NSimulator::TSsd ssd;
    const auto write = ssd.Write(100, 2);
    const auto read = ssd.Read(100, 2);
    std::cout << "Modeled latency for two blocks: write " << write.count() << " ns, read " << read.count() << " ns\n";
}
