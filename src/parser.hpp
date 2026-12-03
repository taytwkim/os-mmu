#pragma once

#include <fstream>

#include "process.hpp"

// Read rfile and store random numbers in a vector.
void parseRandomFile(
    std::ifstream& RAND_FILE,
    int& NUM_RAND_VALS,
    std::vector<int>& RAND_VALS
);

// Get next random number, wrap around if necessary.
int getRandom(
    const int& NUM_RAND_VALS,
    const std::vector<int>& RAND_VALS,
    int& RAND_INDEX,
    int burst
);

// Find the next valid line and return true.
bool readNextValidInputLine(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE
);

bool parseProcessFromInputFile(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE,
    std::vector<Process>& PROCESSES
);