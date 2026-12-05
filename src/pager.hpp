#pragma once

#include "frame.hpp"
#include "process.hpp"

enum Frame_Eviction_Policy {
    FIFO,
    RANDOM,
    CLOCK,
    ESC,    // Enhanced Second Chance
    AGING,
    WORKING_SET
};

// ========== BASE CLASS ========== //

class Pager {
private:
    virtual int select_victim_frame() = 0;

protected:
    Frame_Table& frame_table;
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

// ========== Clock ========== //

/*
 * Clock is FIFO with a second chance for recently accessed pages. 
 * It keeps a hand pointing at a frame like FIFO. 
 * When the free pool is empty, it checks the referenced bit 
 * in that frame’s PTE.
 *
 * if referenced == 0 → Pick this frame as the victim and advance the hand.
 * if referenced == 1 → Clear the bit, advance the hand, and keep looking.
 */

class Clock_Pager : public Pager {
private:
    int num_frames;
    int select_victim_frame() override;
    std::vector<Process>& processes;
    int hand;

public:
    Clock_Pager(Frame_Table& frame_table, std::vector<Process>& processes);
};

// ========== Enhanced Second Chance ========== //

/* 
 * Evict frame based on referenced and modifed bits.
 * 
 * Highest priority
 * #0   r=0     m=0
 * #1   r=0     m=1
 * #2   r=1     m=0
 * #3   r=1     m=1 
 *
 * last_cleared is the inst # where we last cleared the reference bit of all frames.
 *
 * During frame eviction:
 *      - If we cleared r-bits within the last 48 instructions:
 *          Start at hand, stop and return if we find a #0 frame.
 *          If there is no #0, do a full scan, return the first encountered
 *          frame with the highest priority.
 *          Hand should be set as the next frame of the selected frame.
 * 
 *      - If we have not cleared in the last 48 instructions:
 *          Do a full scan and find the first encountered frame with the highest priority.
 *          While we're at it, clear the reference bits.
 *          Hand should be set as the next frame of the selected frame.
 */

class ESC_Pager : public Pager {
private:
    int num_frames;
    int select_victim_frame() override;
    std::vector<Process>& processes;
    int hand;
    const int& curr_inst_index;
    int last_cleared_index;

public:
    ESC_Pager(Frame_Table& frame_table, std::vector<Process>& processes, const int& inst_index);
};