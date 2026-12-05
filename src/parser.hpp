#pragma once

#include <fstream>

#include "process.hpp"

// Read rfile, update NUM_RAND_VALS, and
// store random values in RAND_VALS.
void parseRandomFile(
    std::ifstream& RAND_FILE,
    int& NUM_RAND_VALS,
    std::vector<int>& RAND_VALS
);

// Create Process objects and push them to PROCESSES.
bool parseProcessFromInputFile(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE,
    std::vector<Process>& PROCESSES
);

// Read instruction from the input file and
// update inst_type and inst_val.
bool getNextInstruction(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE,
    char& inst_type,
    int& inst_val
);
