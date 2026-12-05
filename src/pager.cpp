#include "pager.hpp"

Pager::Pager(Frame_Table& frame_table) : frame_table(frame_table) {}

int Pager::get_frame()
{
    int frame = frame_table.try_free_pool();
    if (frame == -1) {
        return select_victim_frame();
    }
    return frame;
}

// ========== FIFO ========== //

FIFO_Pager::FIFO_Pager(Frame_Table& frame_table)
    : Pager(frame_table), num_frames(frame_table.get_num_frames()), hand(0) {}

int FIFO_Pager::select_victim_frame()
{
    int victim = hand;
    hand = (hand + 1) % num_frames;
    return victim;
}

// ========== RANDOM ========== //

Random_Pager::Random_Pager(Frame_Table& frame_table, const std::vector<int>& rand_vals)
    : Pager(frame_table), num_frames(frame_table.get_num_frames()),
      num_rand_val(rand_vals.size()), rand_vals(rand_vals), rand_index(0) {}

int Random_Pager::select_victim_frame()
{
    int victim = rand_vals[rand_index] % num_frames;
    rand_index = (rand_index + 1) % num_rand_val;
    return victim;
}
