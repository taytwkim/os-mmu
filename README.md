# OS Memory Management

I am revisiting one of the labs from my Operating Systems class (NYU Fall 2024, Professor Hubertus Franke) for fun and to brush up on my C++.

This lab simulates processes issuing reads and writes, which can lead to page faults. We assume a simple machine where each process has 64 virtual pages and all processes share up to 128 physical frames. The page count is fixed, and the frame count is set by a command-line argument.

The input file first describes each process, including how many virtual memory areas (VMAs) it has and whether each one is write-protected or file-mapped. It then lists the instructions to simulate: context switches, reads, writes, and process exits.

Pages are mapped to frames on demand. When no free frames remain, we choose a page to evict and reuse its frame. The lab explores six replacement algorithms: FIFO, Random, Clock, Enhanced Second Chance, Aging, and Working Set.

## Usage

`make` at the top level directory to compile. `make clean` to remove the executable.

```bash
make 
make clean
```

How to run the program:

```bash
./mmu –f<num_frames> -a<algo> [-o<options>] inputfile rfile
```

* `-f` sets the number of frames (can be up to 128).
* `-a` sets the eviction algorithm (`f`, `r`, `c`, `e`, `a`, `w`). More below.
* `-o` sets output options.
    * `O` prints the trace for instructions and memory operations.
    * `P` prints the page table for each process at the end of the simulation.
    * `F` prints the frame table at the end of the simulation.
    * `S` prints per-process and overall metrics.

Arguments can be provided in any order.

`rfile` is a file containing random numbers. It is used to seed a uniform repeatable behavior.

### Eviction Policies

When no free frame is available, we have to evict one. The replacement policy decides which frame to evict.

- **FIFO (`-af`)** — Evict the frame at the hand, then advance the hand, wrapping around the frame table.
- **Random (`-ar`)** — Pick a frame using the numbers in `rfile`.
- **Clock (`-ac`)** — Like FIFO, but give recently accessed pages a second chance based on their `referenced` bit.
- **Enhanced Second Chance (`-ae`)** — Use both the `referenced` and `modified` bits to choose the victim. ESC also periodically resets the r-bit of all mapped pages.
- **Aging (`-aa`)** — Keep a weighted score (`age`) for each frame and evict the frame with the lowest score.
- **Working Set (`-aw`)** — Track roughly when each frame was last used and look for one that hasn’t been used recently.

### Testing

There are scripts for testing and grading.

```bash
mkdir -p myout

# write results to myout
./runit.sh myout ./mmu

# compare myout with reference output
./gradeit.sh refout myout
```

Expected output:

```
input  frames    f  r  c  e  a  w
1       16       .  .  .  .  .  .
1       31       .  .  .  .  .  .
2       16       .  .  .  .  .  .
2       31       .  .  .  .  .  .
3       16       .  .  .  .  .  .
3       31       .  .  .  .  .  .
4       16       .  .  .  .  .  .
4       31       .  .  .  .  .  .
5       16       .  .  .  .  .  .
5       31       .  .  .  .  .  .
6       16       .  .  .  .  .  .
6       31       .  .  .  .  .  .
7       16       .  .  .  .  .  .
7       31       .  .  .  .  .  .
8       16       .  .  .  .  .  .
8       31       .  .  .  .  .  .
9       16       .  .  .  .  .  .
9       31       .  .  .  .  .  .
10      16       .  .  .  .  .  .
10      31       .  .  .  .  .  .
11      16       .  .  .  .  .  .
11      31       .  .  .  .  .  .
SUM             22 22 22 22 22 22
```