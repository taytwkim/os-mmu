#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <unistd.h>
#include <vector>

#include "frame.hpp"
#include "pager.hpp"
#include "parser.hpp"
#include "process.hpp"

// Usage: ./mmu –f<num_frames> -a<algo> [-o<options>] inputfile randomfile

bool OUTPUT_OPTION_O_FLAG;  // print trace
bool OUTPUT_OPTION_P_FLAG;  // print process tables at the end of simulation
bool OUTPUT_OPTION_F_FLAG;  // print frame table
bool OUTPUT_OPTION_S_FLAG;  // print per-process stats

// cost/cycles for each operation
const std::map<std::string, int> COSTS = {
    {"r", 1},
    {"w", 1},
    {"c", 130},
    {"e", 1230},
    {"MAP", 350},
    {"UNMAP", 410},
    {"IN", 3200},
    {"OUT", 2750},
    {"FIN", 2350},
    {"FOUT", 2800},
    {"ZERO", 150},
    {"SEGV", 440},
    {"SEGPROT", 410},
};

unsigned long long TOTAL_COST = 0;
int INST_INDEX = 0;

std::ifstream INPUT_FILE;
std::string INPUT_LINE;

std::ifstream RAND_FILE;
std::vector<int> RAND_VALS; 
int NUM_RAND_VALS;

Frame_Eviction_Policy POLICY;
std::vector<Process> PROCESSES;
Frame_Table FRAME_TABLE;
Pager *PAGER;

// Unmap page of the evicted frame.
void evict_frame(FTE* victim_fte)
{
    Process& proc = PROCESSES[victim_fte->pid];
    PTE& pte = proc.page_table[victim_fte->vpage];

    pte.setPresent(false);

    ++proc.stats.unmaps;
    TOTAL_COST += COSTS.at("UNMAP");
    
    if (OUTPUT_OPTION_O_FLAG) {
        std::cout << " UNMAP " << victim_fte->pid << ':' << victim_fte->vpage << '\n';
    }

    // Write back dirty pages.
    if (pte.isModified()) {
        bool file_mapped = pte.isFileMapped();
        if (OUTPUT_OPTION_O_FLAG) {
            std::cout << (file_mapped ? " FOUT\n" : " OUT\n");
        }
        if (file_mapped) {
            ++proc.stats.fouts;
            TOTAL_COST += COSTS.at("FOUT");
        } else {
            ++proc.stats.outs;
            TOTAL_COST += COSTS.at("OUT");
            pte.setHasBeenPagedOut(true);
        }
    }

    // Clear PTE flags.
    pte.setReferenced(false);
    pte.setModified(false);

    // Clear frame.
    victim_fte->pid = -1;
    victim_fte->vpage = -1;
}

void process_exit_cleanup(int pid)
{
    // Exit current process.
    // Walk its page table in order, unmap resident pages,
    // write back dirty file-mapped pages with FOUT,
    // and return the frames to the free pool.

    Process& proc = PROCESSES[pid];
    std::array<PTE, NUM_VIRTUAL_PAGES>& page_table = proc.page_table;

    if (OUTPUT_OPTION_O_FLAG) {
        std::cout << "EXIT current process " << pid << '\n';
    }

    int vpage = 0;

    for (PTE& pte : page_table) {
        if (pte.isPresent()) {
            ++proc.stats.unmaps;
            TOTAL_COST += COSTS.at("UNMAP");
            if (OUTPUT_OPTION_O_FLAG) {
                std::cout << " UNMAP " << pid << ':' << vpage << '\n';
            }
            if (pte.isModified() and pte.isFileMapped()) {
                ++proc.stats.fouts;
                TOTAL_COST += COSTS.at("FOUT");
                if (OUTPUT_OPTION_O_FLAG) {
                    std::cout << " FOUT\n";
                }
            }
            int frame_id = pte.getFrameNumber();
            FTE *fte =  FRAME_TABLE.get_fte(frame_id);
            fte->pid = -1;
            fte->vpage = -1;
            FRAME_TABLE.push_free_pool(frame_id);
        }
        pte = PTE{}; // clear the PTE
        ++vpage;
    }
}

void Simulation()
{
    int curr_proc_pid;
    char inst_type;
    int inst_val;
    unsigned long num_context_switch = 0;
    unsigned long num_proc_exit = 0;

    while (getNextInstruction(INPUT_FILE, INPUT_LINE, inst_type, inst_val)) {
        if (OUTPUT_OPTION_O_FLAG) {
            std::cout << INST_INDEX << ": ==> " << inst_type << ' ' << inst_val << '\n';
        }

        ++INST_INDEX;

        if (inst_type == 'c') {
            // Context switch, inst_val = pid.
            curr_proc_pid = inst_val;
            ++num_context_switch;
            TOTAL_COST += COSTS.at("c");
        }
        else if (inst_type == 'e') {
            ++num_proc_exit;
            TOTAL_COST += COSTS.at("e");
            process_exit_cleanup(curr_proc_pid);
        } 
        else if (inst_type == 'r' || inst_type == 'w') {
            // Access the current process's virtual page, inst_val = vpage.
            // Once the page is present, set its referenced bit.
            // For a write, report SEGPROT if protected or set the modified bit.
            TOTAL_COST += COSTS.at(inst_type == 'r' ? "r" : "w");
            Process& proc = PROCESSES[curr_proc_pid];
            int vpage = inst_val;
            PTE& pte = proc.page_table[vpage];
            
            // Page fault exception
            if (!pte.isPresent()) {
                if (!pte.isInitialized()) {
                    // First time accessing this vpage.
                    // Set isWriteProtected and isFileMapped.
                    proc.pte_first_init(vpage);
                }

                if (!pte.isValidVMA()) {
                    ++proc.stats.segv;
                    TOTAL_COST += COSTS.at("SEGV");
                    if (OUTPUT_OPTION_O_FLAG) {
                        std::cout << " SEGV\n";
                    }
                    continue;
                }
                
                int frame_index = PAGER->get_frame();
                FTE* fte = FRAME_TABLE.get_fte(frame_index);

                if (fte->pid != -1) {
                    // frame was not free
                    evict_frame(fte);
                }

                const char* op;

                if (pte.isFileMapped()) {
                    op = "FIN";
                    ++proc.stats.fins;
                }
                else if (pte.hasBeenPagedOut()) {
                    op = "IN";
                    ++proc.stats.ins;
                }
                else {
                    op = "ZERO";
                    ++proc.stats.zeros;
                }
                
                TOTAL_COST += COSTS.at(op);

                // Update frame with new pid, vpage.
                fte->pid = curr_proc_pid;
                fte->vpage = vpage;
                fte->age_reset();
                fte->last_used_inst_index = INST_INDEX;

                pte.setFrameNumber(frame_index);
                pte.setPresent(true);
                
                ++proc.stats.maps;
                TOTAL_COST += COSTS.at("MAP");

                if (OUTPUT_OPTION_O_FLAG) {
                    std::cout << ' ' << op << '\n';
                    std::cout << " MAP " << frame_index << '\n';
                }
            }

            pte.setReferenced(1);

            if (inst_type == 'w') {
                if (pte.isWriteProtected()) {
                    ++proc.stats.segprot;
                    TOTAL_COST += COSTS.at("SEGPROT");
                    if (OUTPUT_OPTION_O_FLAG) {
                        std::cout << " SEGPROT\n";
                    }
                } else {
                    pte.setModified(1);
                }
            }
        }
    }

    if (OUTPUT_OPTION_P_FLAG) {
        for (const Process& proc : PROCESSES) {
            proc.print_page_table();
        }
    }

    if (OUTPUT_OPTION_F_FLAG) {
        FRAME_TABLE.print_frame_table();
    }

    if (OUTPUT_OPTION_S_FLAG) {
        for (const Process& proc : PROCESSES) {
            const Process_Stats& stats = proc.stats;
            std::cout << "PROC[" << proc.pid << "]: U=" << stats.unmaps
                      << " M=" << stats.maps << " I=" << stats.ins
                      << " O=" << stats.outs << " FI=" << stats.fins
                      << " FO=" << stats.fouts << " Z=" << stats.zeros
                      << " SV=" << stats.segv << " SP=" << stats.segprot << '\n';
        }
        std::cout << "TOTALCOST " << INST_INDEX << ' ' << num_context_switch
                  << ' ' << num_proc_exit << ' ' << TOTAL_COST << ' ' << sizeof(PTE) << '\n';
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
                        POLICY = Frame_Eviction_Policy::ESC;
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

    if (num_frames < 1 || num_frames > 128) {
        std::cerr << "-f: frame count must be between 1 and 128.\n";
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

    switch (POLICY) {
        case Frame_Eviction_Policy::RANDOM: {
            PAGER = new Random_Pager(FRAME_TABLE, RAND_VALS);
            break;
        }
        case Frame_Eviction_Policy::CLOCK: {
            PAGER = new Clock_Pager(FRAME_TABLE, PROCESSES);
            break;
        }
        case Frame_Eviction_Policy::ESC: {
            PAGER = new ESC_Pager(FRAME_TABLE, PROCESSES, INST_INDEX);
            break;
        }
        case Frame_Eviction_Policy::AGING: {
            PAGER = new Aging_Pager(FRAME_TABLE, PROCESSES);
            break;
        }
        case Frame_Eviction_Policy::WORKING_SET: {
            PAGER = new Working_Set_Pager(FRAME_TABLE, PROCESSES, INST_INDEX);
            break;
        }
        case Frame_Eviction_Policy::FIFO:
        default: {
            PAGER = new FIFO_Pager(FRAME_TABLE);
            break;
        }
    }

    Simulation();
    delete PAGER;
    return 0;
}
