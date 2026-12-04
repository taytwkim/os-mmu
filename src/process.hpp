#pragma once

#include <array>
#include <vector>

#define NUM_VIRTUAL_PAGES 64

struct PTE {
private:
    // Set to True after the first page fault.
    // writeProtected and fileMapped are set during init.
    unsigned int initialized : 1;
    unsigned int validVMA : 1;
    unsigned int present : 1;

    // The page has been accessed since the flag was last cleared.
    // A write that triggers SEGPROT still counts as a reference.
    // referenced is cleared when the page is evicted, but algorithms like
    // clock can also clear it while the page is still resident.
    unsigned int referenced : 1;
    unsigned int modified : 1;
    unsigned int writeProtected : 1;
    unsigned int fileMapped : 1;

    // If the page has been swapped out to disk at least once before,
    // this bit is true.
    // If the page was never modified (still ZERO),
    // it will not be swapped out to disk even if it is evicted.
    unsigned int pagedOut : 1;
    unsigned int frameNumber : 7;

public:
    bool isInitialized() const { return initialized; }
    void setInitialized(bool value) { initialized = value; }

    bool isValidVMA() { return validVMA; }
    void setValidVMA(bool value) { validVMA = value; }

    bool isPresent() const { return present; }
    void setPresent(bool value) { present = value; }

    bool isReferenced() const { return referenced; }
    void setReferenced(bool value) { referenced = value; }

    bool isModified() const { return modified; }
    void setModified(bool value) { modified = value; }

    bool isWriteProtected() const { return writeProtected; }
    void setWriteProtected(bool value) { writeProtected = value; }

    bool isFileMapped() const { return fileMapped; }
    void setFileMapped(bool value) { fileMapped = value; }

    bool hasBeenPagedOut() const { return pagedOut; }
    void setHasBeenPagedOut(bool value) { pagedOut = value; }

    unsigned int getFrameNumber() const { return frameNumber; }
    void setFrameNumber(unsigned int value) { frameNumber = value; }
};

struct VMA {
    int startPage;
    int endPage;
    int writeProtected;
    int fileMapped;
};

struct Process_Stats {
    unsigned long unmaps = 0;
    unsigned long maps = 0;
    unsigned long ins = 0;
    unsigned long outs = 0;
    unsigned long fins = 0;
    unsigned long fouts = 0;
    unsigned long zeros = 0;
    unsigned long segv = 0;
    unsigned long segprot = 0;
};

struct Process {
    int pid;
    int num_VMA;
    std::vector<VMA> VMAs;
    std::array<PTE, NUM_VIRTUAL_PAGES> page_table{};
    Process_Stats stats{};

    int find_vma_index(int vpage) const;

    // First time accessing a vpage.
    // Check whether vpage is in valid VMA
    // and set writeProtected and fileMapped.
    void pte_first_init(int vpage);
    
    void print_page_table() const;
};
