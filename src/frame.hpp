#pragma once

#include <cstdint>
#include <deque>
#include <vector>

struct FTE {
    int pid = -1;
    int vpage = -1;
    std::uint32_t age = 0;
    int last_used_inst_index;

    void age_right_shift();
    void age_set_leftmost_bit();
    void age_reset();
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
