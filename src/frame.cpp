#include "frame.hpp"

#include <iostream>

Frame_Table::Frame_Table(int num_frames) :
    num_frames(num_frames), frame_table(num_frames)
{
    // All frames initially start in the free pool.
    for (int index = 0; index < num_frames; ++index) {
        free_pool.push_back(index);
    }
}

int Frame_Table::get_num_frames() const
{
    return num_frames;
}

FTE* Frame_Table::get_fte(int frame_index)
{
    return &frame_table[frame_index];
}

int Frame_Table::try_free_pool()
{
    if (free_pool.empty()) {
        return -1;
    }

    int index = free_pool.front();
    free_pool.pop_front();
    return index;
}

void Frame_Table::push_free_pool(int frame_index)
{
    free_pool.push_back(frame_index);
}

void Frame_Table::print_frame_table() const
{
    std::cout << "FT:";
    for (const FTE& frame : frame_table) {
        if (frame.pid == -1) {
            std::cout << " *";
        }
        else {
            std::cout << ' ' << frame.pid << ':' << frame.vpage;
        }
    }
    std::cout << '\n';
}
