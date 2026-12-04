#pragma once

#include <deque>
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
    int vpage = -1;
};

class Frame_Table {
private:
    int num_frames;
    std::vector<FTE> frame_table;
    std::deque<int> free_pool;

public:
    Frame_Table(int num_frames = 0);
    int get_num_frames() const { return num_frames; }
    FTE* get_fte(int frame_index) { return &frame_table[frame_index]; }
    int try_free_pool();
    void print_frame_table() const;
};
