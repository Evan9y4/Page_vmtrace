#include "FIFO.h"
#include <iostream>

int main() {
    FIFO fifo(3);

    unsigned long test_pages[] = {1, 2, 3, 1, 4, 2};

    for (unsigned long page : test_pages) {
        if (fifo.access(page)) {
            std::cout << "Page fault: " << page << std::endl;
        } else {
            std::cout << "Page hit: " << page << std::endl;
        }
    }
}
