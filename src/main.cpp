#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>

int NUM_FRAMES;

enum Algorithm {
    FIFO,
    RANDOM,
    CLOCK,
    ENHANCED_SECOND_CHANCE,
    AGING,
    WORKING_SET
};

Algorithm ALGO;

bool O_FLAG;
bool P_FLAG;
bool F_FLAG;
bool S_FLAG;

char *INPUT_FILE_NAME;
std::ifstream INPUT_FILE;
std::string INPUT_LINE;

char *RAND_FILE_NAME;
std::vector<int> RAND_VALS; 
int NUM_RAND_VALS;
int RAND_INDEX;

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

std::vector<Process> PROCESSES;

// Read rfile and store random numbers in a vector.
void parseRandomFile()
{
    std::ifstream file(RAND_FILE_NAME);
    std::string line;

    std::getline(file, line);
    NUM_RAND_VALS = std::stoi(line);
    
    while (std::getline(file, line)) {
        RAND_VALS.push_back(std::stoi(line));
    }
}

// Get next random number, wrap around if necessary.
int myrandom(int burst)
{
    int val = 1 + (RAND_VALS[RAND_INDEX % NUM_RAND_VALS] % burst);
    ++RAND_INDEX;
    return val;
}

// returns true if we read a valid line.
static bool readValidInputLine()
{
    while (std::getline(INPUT_FILE, INPUT_LINE)) {
        const auto first = INPUT_LINE.find_first_not_of(" \t\r");
        if (first != std::string::npos && INPUT_LINE[first] != '#') {
            return true;
        }
    }
    return false;
}

bool parseProcessInfoFromInputFile()
{
    if (!readValidInputLine()) {
        return false;
    }

    int numProcesses = std::stoi(INPUT_LINE);
    
    if (numProcesses < 0) {
        return false;
    }

    for (int pid = 0; pid < numProcesses; ++pid) {
        if (!readValidInputLine()) {
            return false;
        }

        int numVMAs = std::stoi(INPUT_LINE);

        if (numVMAs < 0) {
            return false;
        }

        Process process{pid, numVMAs, {}};

        for (int i = 0; i < numVMAs; ++i) {
            if (!readValidInputLine()) {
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

int main(int argc, char *argv[])
{
    // ./mmu –f<num_frames> -a<algo> [-o<options>] inputfile randomfile
    int option;

    while ((option = getopt(argc, argv, "f:a:o:")) != -1) {
        switch (option) {
            case 'f': {
                NUM_FRAMES = std::stoi(optarg);
                break;
            }
            case 'a': {
                switch (optarg[0]) {
                    case 'F': {
                        ALGO = Algorithm::FIFO;
                        break;
                    }
                    case 'R': {
                        ALGO = Algorithm::RANDOM;
                        break;
                    }
                    case 'C': {
                        ALGO = Algorithm::CLOCK;
                        break;
                    }
                    case 'E': {
                        ALGO = Algorithm::ENHANCED_SECOND_CHANCE;
                        break;
                    }
                    case 'A': {
                        ALGO = Algorithm::AGING;
                        break;
                    }
                    case 'W': {
                        ALGO = Algorithm::WORKING_SET;
                        break;
                    }

                    default:
                        std::cerr << "Invalid algorithm type.\n";
                        return EXIT_FAILURE;
                }

                break;
            }
            case 'o': {
                int i = 0;

                while (optarg[i] != '\0') {
                    if (optarg[i] == 'O') O_FLAG = true;
                    if (optarg[i] == 'P') P_FLAG = true;
                    if (optarg[i] == 'F') F_FLAG = true;
                    if (optarg[i] == 'S') S_FLAG = true;
                    ++i;
                }
                break;
            }
            case '?':
                // getopt returns "?" for unknown options. 
                std::cerr << "Invalid argument.\n";
                return EXIT_FAILURE;
        }
    }

    if (optind + 2 > argc) {
        std::cerr << "Missing arguments.\n";
        return EXIT_FAILURE;
    }

    INPUT_FILE_NAME = argv[optind];
    INPUT_FILE.open(INPUT_FILE_NAME);

    if (!INPUT_FILE) {
        std::cerr << "Unable to open input file: " << INPUT_FILE_NAME << '\n';
        return EXIT_FAILURE;
    }

    RAND_FILE_NAME = argv[optind+1];
    
    if (!parseProcessInfoFromInputFile()) {
        std::cerr << "Invalid process information in " << INPUT_FILE_NAME << '\n';
        return EXIT_FAILURE;
    }
    
    return 0;
}
