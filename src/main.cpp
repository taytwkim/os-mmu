#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>

#include "frame.hpp"
#include "pager.hpp"
#include "parser.hpp"
#include "process.hpp"

// Usage: ./mmu –f<num_frames> -a<algo> [-o<options>] inputfile randomfile

bool OUTPUT_OPTION_O_FLAG;
bool OUTPUT_OPTION_P_FLAG;
bool OUTPUT_OPTION_F_FLAG;
bool OUTPUT_OPTION_S_FLAG;

std::ifstream INPUT_FILE;
std::string INPUT_LINE;

std::ifstream RAND_FILE;
std::vector<int> RAND_VALS; 
int NUM_RAND_VALS;
int RAND_INDEX;

Frame_Eviction_Policy POLICY;

std::vector<Process> PROCESSES;

Frame_Table FRAME_TABLE;

Pager *PAGER;

void evict_frame(int victim)
{
    if (victim < 0) {
        return;
    }

    FTE* victim_frame = FRAME_TABLE.get_fte(victim);
    
    if (victim_frame->pid == -1) {
        return;
    }

    Process& proc = PROCESSES[victim_frame->pid];
    PTE& pte = proc.page_table[victim_frame->vpage];

    pte.setPresent(false);
    
    if (OUTPUT_OPTION_O_FLAG) {
        std::cout << " UNMAP " << victim_frame->pid << ':' << victim_frame->vpage << '\n';
    }

    if (pte.isModified()) {
        bool file_mapped = pte.isFileMapped();
        if (OUTPUT_OPTION_O_FLAG) {
            std::cout << (file_mapped ? " FOUT\n" : " OUT\n");
        }
        if (!file_mapped) {
            pte.setHasBeenPagedOut(true);
        }
    }

    // Clear PTE flags.
    pte.setReferenced(false);
    pte.setModified(false);

    // Clear frame.
    victim_frame->pid = -1;
    victim_frame->vpage = -1;
}

void Simulation()
{
    int curr_process_pid;
    char inst_type;
    int inst_val;
    int inst_index = 0;

    while (getNextInstruction(INPUT_FILE, INPUT_LINE, inst_type, inst_val)) {
        if (OUTPUT_OPTION_O_FLAG) {
            std::cout << inst_index << ": ==> " << inst_type << ' ' << inst_val << '\n';
        }

        ++inst_index;

        if (inst_type == 'c') {
            // Context switch, inst_val = pid.
            curr_process_pid = inst_val;
            continue;
        }
        else if (inst_type == 'e') {
            // Exit the current process.
            // Walk its page table in order, unmap resident pages,
            // write back dirty file-mapped pages with FOUT,
            // and return the frames to the free pool.
        } 
        else if (inst_type == 'r' || inst_type == 'w') {
            // Access the current process's virtual page, inst_val = vpage.
            // Once the page is present, set its referenced bit.
            // For a write, report SEGPROT if protected or set the modified bit.

            Process& proc = PROCESSES[curr_process_pid];
            int vpage = inst_val;
            PTE& pte = proc.page_table[vpage];

            if (!pte.isPresent()) {
                // Page fault exception

                if (!pte.isInitialized()) {
                    // First page fault for this vpage.
                    // Set isWriteProtected and isFileMapped.
                    proc.pte_first_init(vpage);
                }

                if (!pte.isValidVMA()) {
                    if (OUTPUT_OPTION_O_FLAG) {
                        std::cout << " SEGV\n";
                    }
                    continue;
                }
                
                int victim = PAGER->get_frame();
                evict_frame(victim);

                if (pte.isFileMapped()) {
                    // If the page is file mapped, 
                    // bring in the file.
                    std::cout << "FIN\n";
                }
                else if (pte.hasBeenPagedOut()) {
                    // If the page was previously paged out,
                    // bring the page back from the swap space.
                    std::cout << " IN\n";
                }
                else {
                    std::cout << " ZERO\n";
                }
            }

            pte.setReferenced(1);

            if (inst_type == 'w') {
                if (pte.isWriteProtected()) {
                    // SEGPROT
                }

                pte.setModified(1);
            }
        }
    }
}

int main(int argc, char *argv[])
{
    int option;
    int num_frames = 0;

    while ((option = getopt(argc, argv, "f:a:o:")) != -1) {
        switch (option) {
            case 'f': {
                num_frames = std::stoi(optarg);
                break;
            }
            case 'a': {
                switch (optarg[0]) {
                    case 'f': {
                        POLICY = Frame_Eviction_Policy::FIFO;
                        break;
                    }
                    case 'r': {
                        POLICY = Frame_Eviction_Policy::RANDOM;
                        break;
                    }
                    case 'c': {
                        POLICY = Frame_Eviction_Policy::CLOCK;
                        break;
                    }
                    case 'e': {
                        POLICY = Frame_Eviction_Policy::ENHANCED_SECOND_CHANCE;
                        break;
                    }
                    case 'a': {
                        POLICY = Frame_Eviction_Policy::AGING;
                        break;
                    }
                    case 'w': {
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
                    if (optarg[i] == 'O') OUTPUT_OPTION_O_FLAG = true;
                    if (optarg[i] == 'P') OUTPUT_OPTION_P_FLAG = true;
                    if (optarg[i] == 'F') OUTPUT_OPTION_F_FLAG = true;
                    if (optarg[i] == 'S') OUTPUT_OPTION_S_FLAG = true;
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

    FRAME_TABLE = Frame_Table(num_frames);
    
    FIFO_Pager fifo(FRAME_TABLE);
    PAGER = &fifo;
    
    Simulation();
    
    return 0;
}
