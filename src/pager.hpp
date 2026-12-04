#pragma once

#include "frame.hpp"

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

class FIFO_Pager : public Pager {
private:
    int hand;
    int num_frames;
    int select_victim_frame() override;

public:
    FIFO_Pager(Frame_Table& frame_table);
};
