
#pragma once

#include "PageReplacement.h"

// Allows us to easily store access frquency and insertion order
#include <unordered_map>

class LFU : public PageReplacement {

private:
    struct Page {
        unsigned long frequency;
        unsigned long insertion_order;
    };

    int capacity;
    unsigned long counter = 0;

    std::unordered_map<unsigned long, Page> pages;

public:
    LFU(int max_pages) : capacity(max_pages) {}

    // Returns true if the page caused a page fault
    bool access(unsigned long page_num) {

        counter++;

        // Check whether the page is already resident
        if (pages.count(page_num)) {
	    
	    // If the accessed page is a resident, increase it's frequency score
            pages[page_num].frequency++;
            return false;
        }

        // Memory is full: find the least frequently used page
        if (pages.size() == capacity) {

	    // Victim is the page that gets evicted
            unsigned long victim = 0;
            unsigned long lowest_frequency = counter;
            unsigned long oldest_order = counter;

            for (const auto& page : pages) {

                if (page.second.frequency < lowest_frequency ||
                    (page.second.frequency == lowest_frequency &&
                     page.second.insertion_order < oldest_order)) {

                    lowest_frequency = page.second.frequency;
                    oldest_order = page.second.insertion_order;
                    victim = page.first;
                }
            }

            pages.erase(victim);
        }

        // Insert the new page with frequency 1
        pages[page_num] = {1, counter};

        return true;
    }
};

