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

// ========== CLOCK ========== //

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

// ========== ENHANCED SECOND CHANCE ========== //

/* 
 * Evict frame based on referenced and modifed bits.
 * 
 *  Highest priority
 *      #0   r=0     m=0
 *      #1   r=0     m=1
 *      #2   r=1     m=0
 *      #3   r=1     m=1 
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

// ========== AGING ========== //

/*
 * Adds a 32-bit unsigned age to each frame.
 * 
 * During frame eviction,
 *      1. Right-shift age by one.
 *      2. Set the leftmost bit if PTE's referenced bit is set.
 *      3. Clear the PTE's referenced bit.
 *      4. Find and return frame with the smallest age.
 * 
 * We still have hand, and return the first frame when there is a tie.
 * Reset age to zero whenever a page is mapped to the frame.
 */

class Aging_Pager : public Pager {
private:
    int num_frames;
    int select_victim_frame() override;
    std::vector<Process>& processes;
    int hand;

public:
    Aging_Pager(Frame_Table& frame_table, std::vector<Process>& processes);
};

// ========== WORKING SET ========== //

/* 
 * Working set assigns each frame a last-used instruction number.
 * 
 * 1. On MAP, set the frame's last-used to the current inst #.
 * 2. When you need a victim, scan starting at hand.
 *      If a page’s referenced bit is 1, update its last-used number 
 *      to the current instruction and clear the bit. 
 *      If the bit is 0 and 50 or more instructions have passed 
 *      since its last recorded use, pick that frame and stop.
 * 3. If you scan every frame without finding one that old, pick the frame with the oldest last-used number. 
 *      For a tie, keep the first frame you saw. Move hand to the frame after the victim.
 */

class Working_Set_Pager : public Pager {
private:
    int num_frames;
    int select_victim_frame() override;
    std::vector<Process>& processes;
    int hand;
    const int& curr_inst_index;

public:
    Working_Set_Pager(Frame_Table& frame_table, std::vector<Process>& processes, const int& inst_index);
};