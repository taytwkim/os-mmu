#pragma once

#include <iostream>
#include <vector>

enum Frame_Eviction_Policy {
    FIFO,
    RANDOM,
    CLOCK,
    ENHANCED_SECOND_CHANCE,
    AGING,
    WORKING_SET
};

struct FTE {
    int pid = -1;
    int virtualPage = -1;
};

class Pager {
private:
    int num_frames;
    std::vector<FTE> frame_table;
    int select_victim_frame();

public:
    Pager(int num_frames) : num_frames(num_frames), frame_table(num_frames) {}
    int get_num_frame() const { return num_frames; }
    FTE* get_frame(int index) { return &frame_table[index]; }
};

inline void print_frame_table(const std::vector<FTE>& frame_table)
{
    std::cout << "FT:";
    for (const FTE& frame : frame_table) {
        if (frame.pid == -1) {
            std::cout << " *";
        }
        else {
            std::cout << ' ' << frame.pid << ':' << frame.virtualPage;
        }
    }
    std::cout << '\n';
}
