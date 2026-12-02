#pragma once
#include <string>

struct TestSummary {
    int passed = 0;
    int total = 0;
    std::wstring report;
};

class EngineTests {
public:
    static TestSummary RunAll();
};