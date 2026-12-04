#include "process.hpp"

#include <iostream>

int Process::find_vma_index(int vpage) const
{
    int index = 0;
    for (const VMA& vma : VMAs) {
        if (vpage >= vma.startPage && vpage <= vma.endPage) {
            return index;
        }
        ++index;
    }
    return -1;
}

void Process::pte_first_init(int vpage)
{
    PTE& pte = page_table[vpage];
    pte.setInitialized(true);

    int vma_index = find_vma_index(vpage);

    if (vma_index == -1) {
        pte.setValidVMA(false);
        return;
    }

    pte.setValidVMA(true);
    VMA& vma = VMAs[vma_index];
    pte.setWriteProtected(vma.writeProtected);
    pte.setFileMapped(vma.fileMapped);
}

void Process::print_page_table() const
{
    std::cout << "PT[" << pid << "]:";

    for (int virtualPage = 0; virtualPage < NUM_VIRTUAL_PAGES; ++virtualPage) {
        
        const PTE& pte = page_table[virtualPage];
        
        if (pte.isPresent()) {
            std::cout << ' ' << virtualPage << ':'
                      << (pte.isReferenced() ? 'R' : '-')
                      << (pte.isModified() ? 'M' : '-')
                      << (pte.hasBeenPagedOut() ? 'S' : '-');
        }
        else {
            std::cout << (pte.hasBeenPagedOut() ? " #" : " *");
        }
    }

    std::cout << '\n';
}
