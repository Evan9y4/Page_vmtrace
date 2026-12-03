#pragma once


#include "PageReplacement.h"

// Unordered maps helps keep track of when a page was last used
#include <unordered_map>


class LRU : public PageReplacement {


private:
    int capacity;
    unsigned long counter = 0;

    // Stores each resident page and the last access time
    std::unordered_map<unsigned long, unsigned long> pages;

public:

    LRU(int max_pages) : capacity(max_pages) {}

    // Returns true if the page caused a page fault
    bool access(unsigned long page_num) {

    counter++;

    // If a page is already a resident (aka in memory)
    if (pages.count(page_num)) {
	pages[page_num] = counter;
	return false;
    }

    // If we have the maximum allowed pages
    if (pages.size() == capacity) {

	unsigned long oldest_page = 0;
	unsigned long oldest_time = counter;

	for (const auto& page : pages) {

	    if (page.second < oldest_time) {
		oldest_time = page.second;
		oldest_page = page.first;
	    }
	}

	// Remove the oldest page so we can add the new one
	pages.erase(oldest_page);
    }

    // Adds the new page
    pages[page_num] = counter;

    return true;
    }

};
