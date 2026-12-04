#include "pager.hpp"

Pager::Pager(Frame_Table& frame_table) : frame_table(frame_table) {}

int Pager::get_frame()
{
    int frame = frame_table.try_free_pool();
    if (frame == -1 && frame_table.get_num_frames() > 0) {
        return select_victim_frame();
    }
    return frame;
}

FIFO_Pager::FIFO_Pager(Frame_Table& frame_table)
    : Pager(frame_table), hand(0), num_frames(frame_table.get_num_frames()) {}

int FIFO_Pager::select_victim_frame()
{
    int victim = hand;
    hand = (hand + 1) % num_frames;
    return victim;
}