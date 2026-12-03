#pragma once

#include <vector>

struct VMA {
    int startPage;
    int endPage;
    int writeProtected;
    int fileMapped;
};

struct Process {
    int pid;
    int num_VMA;
    std::vector<VMA> VMAs;
};
