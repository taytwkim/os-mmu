#include "parser.hpp"

#include <fstream>
#include <sstream>

#include "process.hpp"

void parseRandomFile(
    std::ifstream& RAND_FILE,
    int& NUM_RAND_VALS,
    std::vector<int>& RAND_VALS
)
{
    std::string line;

    std::getline(RAND_FILE, line);
    NUM_RAND_VALS = std::stoi(line);
    
    while (std::getline(RAND_FILE, line)) {
        RAND_VALS.push_back(std::stoi(line));
    }
}

int getRandom(
    const int& NUM_RAND_VALS,
    const std::vector<int>& RAND_VALS,
    int& RAND_INDEX,
    int burst
)
{
    int val = 1 + (RAND_VALS[RAND_INDEX % NUM_RAND_VALS] % burst);
    ++RAND_INDEX;
    return val;
}

static bool readNextValidInputLine(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE
)
{
    while (std::getline(INPUT_FILE, INPUT_LINE)) {
        const auto first = INPUT_LINE.find_first_not_of(" \t\r");
        if (first != std::string::npos && INPUT_LINE[first] != '#') {
            return true;
        }
    }
    return false;
}

bool parseProcessFromInputFile(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE,
    std::vector<Process>& PROCESSES
)
{
    if (!readNextValidInputLine(INPUT_FILE, INPUT_LINE)) {
        return false;
    }

    int numProcesses = std::stoi(INPUT_LINE);
    
    if (numProcesses < 0) {
        return false;
    }

    for (int pid = 0; pid < numProcesses; ++pid) {
        if (!readNextValidInputLine(INPUT_FILE, INPUT_LINE)) {
            return false;
        }

        int numVMAs = std::stoi(INPUT_LINE);

        if (numVMAs < 0) {
            return false;
        }

        Process process{pid, numVMAs, {}};

        for (int i = 0; i < numVMAs; ++i) {
            if (!readNextValidInputLine(INPUT_FILE, INPUT_LINE)) {
                return false;
            }

            std::istringstream fields(INPUT_LINE);
            
            VMA vma{};
            
            if (!(fields >> vma.startPage >> vma.endPage >> vma.writeProtected >> vma.fileMapped)) {
                return false;
            }

            process.VMAs.push_back(vma);
        }

        PROCESSES.push_back(process);
    }

    return true;
}

bool getNextInstruction(
    std::ifstream& INPUT_FILE,
    std::string& INPUT_LINE,
    char& inst_type,
    int& inst_val
)
{
    if (!readNextValidInputLine(INPUT_FILE, INPUT_LINE)) {
        return false;
    }

    std::istringstream fields(INPUT_LINE);

    char type;
    int value;
    
    if (!(fields >> type >> value)) {
        return false;
    }

    inst_type = type;
    inst_val = value;
    
    return true;
}
