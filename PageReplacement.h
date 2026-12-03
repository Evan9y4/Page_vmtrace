#pragma once


class PageReplacement {

public:
    virtual bool access(unsigned long page_num) = 0;

    virtual ~PageReplacement() = default;
};
