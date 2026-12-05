#pragma once

#include "frame.hpp"

// ========== BASE CLASS ========== //

class Pager {
private:
    Frame_Table& frame_table;
    virtual int select_victim_frame() = 0;

protected:
    Pager(Frame_Table& frame_table);

public:
    virtual ~Pager() = default;
    int get_frame();
};

// ========== FIFO ========== //

class FIFO_Pager : public Pager {
private:
    int num_frames;
    int select_victim_frame() override;
    int hand;

public:
    FIFO_Pager(Frame_Table& frame_table);
};

// ========== RANDOM ========== //

class Random_Pager : public Pager {
private:
    int num_frames;
    int select_victim_frame() override;
    int num_rand_val;
    const std::vector<int>& rand_vals;
    int rand_index;

public:
    Random_Pager(Frame_Table& frame_table, const std::vector<int>& rand_vals);
};
