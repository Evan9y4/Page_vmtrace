#pragma once


// Making it inherit from a general class just makes this easier
#include  "PageReplacement.h"

// Queue keeps entries in order, great for FIFO
#include <queue>

// Unordered_set is quick to determine what pages are already a resident (aka in memory)
#include <unordered_set>

class FIFO : public PageReplacement {

private:
    int capacity;
    std::queue<unsigned long> pages;
    std::unordered_set<unsigned long> resident_pages;

public:
    FIFO(int max_pages) {
	capacity = max_pages;
    }

    // Determines if a page caused a page fault
    bool access(unsigned long page_num) {

	// Page is already in memory!!
	if (resident_pages.count(page_num)) {
	    return false;
	}

	// Memory is full, so we remove the oldest
	if (pages.size() == capacity) {
	    unsigned long oldest = pages.front();
	    pages.pop();

	    resident_pages.erase(oldest);
	}

	// If we reached this point, then there is a new page to add!
	pages.push(page_num);
	resident_pages.insert(page_num);

	return true;
    }
};
