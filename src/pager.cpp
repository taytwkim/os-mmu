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
    : Pager(frame_table),
      num_frames(frame_table.get_num_frames()),
      hand(0) {}

int FIFO_Pager::select_victim_frame()
{
    int victim = hand;
    hand = (hand + 1) % num_frames;
    return victim;
}

// ========== RANDOM ========== //

Random_Pager::Random_Pager(Frame_Table& frame_table, const std::vector<int>& rand_vals)
    : Pager(frame_table),
      num_frames(frame_table.get_num_frames()),
      num_rand_val(rand_vals.size()),
      rand_vals(rand_vals), 
      rand_index(0) {}

int Random_Pager::select_victim_frame()
{
    int victim = rand_vals[rand_index] % num_frames;
    rand_index = (rand_index + 1) % num_rand_val;
    return victim;
}

// ========== CLOCK ========== //

Clock_Pager::Clock_Pager(Frame_Table& frame_table, std::vector<Process>& processes)
    : Pager(frame_table),
      num_frames(frame_table.get_num_frames()),
      processes(processes),
      hand(0) {}

int Clock_Pager::select_victim_frame()
{
    while (true) {
        int victim = hand;
        hand = (hand + 1) % num_frames;

        FTE* fte = frame_table.get_fte(victim);
        PTE& pte = processes[fte->pid].page_table[fte->vpage];
        
        if (!pte.isReferenced()) {
            return victim;
        }

        pte.setReferenced(false);
    }
}

// ========== ENHANCED SECOND CHANCE ========== //

ESC_Pager::ESC_Pager(Frame_Table& frame_table, std::vector<Process>& processes, const int& inst_index)
    : Pager(frame_table),
      num_frames(frame_table.get_num_frames()),
      processes(processes),
      hand(0),
      curr_inst_index(inst_index),
      last_cleared_index(0) {}

int ESC_Pager::select_victim_frame()
{
    bool clear_references = curr_inst_index - last_cleared_index >= 48;
    int best_class = 4;
    int victim = hand;

    for (int offset = 0; offset < num_frames; ++offset) {
        int frame_index = (hand + offset) % num_frames;
        FTE* fte = frame_table.get_fte(frame_index);
        PTE& pte = processes[fte->pid].page_table[fte->vpage];
        int frame_class = 2 * pte.isReferenced() + pte.isModified();

        if (frame_class < best_class) {
            best_class = frame_class;
            victim = frame_index;
        }

        if (clear_references) {
            pte.setReferenced(false);
        } else if (frame_class == 0) {
            break;
        }
    }

    if (clear_references) {
        last_cleared_index = curr_inst_index;
    }
    hand = (victim + 1) % num_frames;
    return victim;
}

// ========== AGING ========== //

Aging_Pager::Aging_Pager(Frame_Table& frame_table, std::vector<Process>& processes)
    : Pager(frame_table),
      num_frames(frame_table.get_num_frames()),
      processes(processes),
      hand(0) {}

int Aging_Pager::select_victim_frame()
{
    int victim = hand;
    FTE* victim_fte = frame_table.get_fte(victim);

    for (int offset = 0; offset < num_frames; ++offset) {
        int frame_index = (hand + offset) % num_frames;
        FTE* fte = frame_table.get_fte(frame_index);
        PTE& pte = processes[fte->pid].page_table[fte->vpage];

        fte->age_right_shift();
        if (pte.isReferenced()) {
            fte->age_set_leftmost_bit();
        }
        pte.setReferenced(false);

        if (fte->age < victim_fte->age) {
            victim = frame_index;
            victim_fte = fte;
        }
    }

    hand = (victim + 1) % num_frames;
    return victim;
}

// ========== WORKING SET ========== //

Working_Set_Pager::Working_Set_Pager(Frame_Table& frame_table, std::vector<Process>& processes, const int& inst_index)
    : Pager(frame_table),
      num_frames(frame_table.get_num_frames()),
      processes(processes),
      hand(0),
      curr_inst_index(inst_index) {}

int Working_Set_Pager::select_victim_frame()
{
    int victim = hand;
    int oldest_inst_index = curr_inst_index;

    for (int offset = 0; offset < num_frames; ++offset) {
        int frame_index = (hand + offset) % num_frames;
        FTE* fte = frame_table.get_fte(frame_index);
        PTE& pte = processes[fte->pid].page_table[fte->vpage];

        if (pte.isReferenced()) {
            fte->last_used_inst_index = curr_inst_index;
            pte.setReferenced(false);
        } else if (curr_inst_index - fte->last_used_inst_index >= 50) {
            victim = frame_index;
            break;
        }

        if (fte->last_used_inst_index < oldest_inst_index) {
            victim = frame_index;
            oldest_inst_index = fte->last_used_inst_index;
        }
    }

    hand = (victim + 1) % num_frames;
    return victim;
}
