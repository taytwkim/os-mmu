#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>

#include "parser.hpp"
#include "process.hpp"

int NUM_FRAMES;

enum Frame_Eviction_Policy {
    FIFO,
    RANDOM,
    CLOCK,
    ENHANCED_SECOND_CHANCE,
    AGING,
    WORKING_SET
};

Frame_Eviction_Policy POLICY;

bool O_FLAG;
bool P_FLAG;
bool F_FLAG;
bool S_FLAG;

std::ifstream INPUT_FILE;
std::string INPUT_LINE;

std::ifstream RAND_FILE;
std::vector<int> RAND_VALS; 
int NUM_RAND_VALS;
int RAND_INDEX;

std::vector<Process> PROCESSES;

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
                        POLICY = Frame_Eviction_Policy::FIFO;
                        break;
                    }
                    case 'R': {
                        POLICY = Frame_Eviction_Policy::RANDOM;
                        break;
                    }
                    case 'C': {
                        POLICY = Frame_Eviction_Policy::CLOCK;
                        break;
                    }
                    case 'E': {
                        POLICY = Frame_Eviction_Policy::ENHANCED_SECOND_CHANCE;
                        break;
                    }
                    case 'A': {
                        POLICY = Frame_Eviction_Policy::AGING;
                        break;
                    }
                    case 'W': {
                        POLICY = Frame_Eviction_Policy::WORKING_SET;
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

    char *input_filename = argv[optind];
    INPUT_FILE.open(input_filename);

    if (!INPUT_FILE) {
        std::cerr << "Unable to open input file: " << input_filename << '\n';
        return EXIT_FAILURE;
    }

    char *rand_filename = argv[optind+1];
    RAND_FILE.open(rand_filename);
    
    if (!RAND_FILE) {
        std::cerr << "Unable to open input file: " << rand_filename << '\n';
        return EXIT_FAILURE;
    }

    parseRandomFile(RAND_FILE, NUM_RAND_VALS, RAND_VALS);

    if (!parseProcessFromInputFile(INPUT_FILE, INPUT_LINE, PROCESSES)) {
        std::cerr << "Invalid process information in " << input_filename << '\n';
        return EXIT_FAILURE;
    }
    
    return 0;
}
