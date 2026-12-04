# OS Memory Management

I am revisiting one of the labs from my Operating Systems class (NYU Fall 2024, Professor Hubertus Franke) for fun and to brush up on my C++.

## Usage

`make` at the top level directory to compile. `make clean` to remove the executable.

```bash
make 
make clean
```

How to run the program:

```
./mmu –f<num_frames> -a<algo> [-o<options>] inputfile rfile
```

Arguments can be provided in any order.

* `-f` sets the number of frames (can be up to 128).
* `-a` sets the eviction algorithm. More below.
* `-o` sets output options.
    * `O` prints the trace for instructions and memory operations.
    * `P` prints the page table for each process at the end of the simulation.
    * `F` prints the frame table at the end of the simulation.
    * `S` prints additional per-process and total metrics.

`rfile` is a file containing random numbers. It is used to seed a uniform repeatable behavior.

### Testing

There are scripts for testing and grading.

```bash
mkdir -p myout

# write results to myout
./runit.sh myout ./mmu

# compare myout with reference output
./gradeit.sh refout myout
```