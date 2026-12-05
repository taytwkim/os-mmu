#pragma once

#include <deque>
#include <vector>

enum Frame_Eviction_Policy {
    FIFO,
    RANDOM,
    CLOCK,
    ESC,    // Enhanced Second Chance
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
    std::deque<int> free_pool;  // free frame indices

public:
    Frame_Table(int num_frames = 0);
    int get_num_frames() const;
    FTE* get_fte(int frame_index);

    // return free frame idx, or -1 if there is no free frame.
    int try_free_pool();
    
    void push_free_pool(int frame_index);
    void print_frame_table() const;
};
