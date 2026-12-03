
#pragma once

#include "PageReplacement.h"

#include <vector>
#include <unordered_map>

class Clock : public PageReplacement {

private:
    struct Page {
        unsigned long page_num;
	
	// Reference bit gives each page a second chance. It starts at true 
	// and when the clock pass over it, sets it to false.
        bool reference_bit;
    };

    int capacity;

    // The page the clock is currently looking at
    int hand = 0;

    std::vector<Page> pages;
    std::unordered_map<unsigned long, int> resident_pages;

public:
    Clock(int max_pages) : capacity(max_pages) {}

    // Returns true if the page caused a page fault
    bool access(unsigned long page_num) {

        // Check whether the page is already resident
        if (resident_pages.count(page_num)) {
            int index = resident_pages[page_num];
            pages[index].reference_bit = true;
            return false;
        }

        // Memory has available space
        if (pages.size() < capacity) {

            int index = pages.size();

            pages.push_back({page_num, true});
            resident_pages[page_num] = index;

            return true;
        }

        // Memory is full: search for a page to replace
        while (pages[hand].reference_bit) {

	    // Set the pages 'second chance' to false
            pages[hand].reference_bit = false;
            hand = (hand + 1) % capacity;
        }

        // Evict the page at the clock hand
        unsigned long old_page = pages[hand].page_num;
        resident_pages.erase(old_page);

        // Insert the new page
        pages[hand] = {page_num, true};
        resident_pages[page_num] = hand;

        // Advance the clock hand
        hand = (hand + 1) % capacity;

        return true;
    }
};

