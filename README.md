# Cache Simulator

A CPU cache simulator written in C++17. It models how a memory address is
mapped to a cache line, and measures hits and misses for synthetic access
patterns and for real memory traces captured with Valgrind.

## Status

- [x] Milestone 1: Direct-mapped L1 cache
- [x] Milestone 2: N-way set associativity, LRU and FIFO replacement
- [ ] Milestone 3: Real memory traces (Valgrind) and L1/L2 hierarchy (in progress)
    - [x] Matrix multiplication workload, two loop orders
    - [x] Trace capture with Valgrind lackey
    - [x] Trace reader and replay through one cache
    - [ ] L1 and L2 hierarchy
- [ ] Milestone 4: Prefetcher and benchmark report

## Cache configuration

The Cache class is configured by total size, block size, number of ways,
and replacement policy. The number of sets is calculated:

    num_sets = total_size / (block_size * ways)

A cache with 1 way is a direct-mapped cache. The block size is 64 bytes
in all experiments.

## How it works

Each address is split into three fields:

    [ tag | set index | block offset ]

- Block offset: selects a byte inside the block (6 bits for 64-byte blocks).
- Set index: selects the set (log2 of the number of sets).
- Tag: identifies which block currently occupies a line.

An access is a hit if a valid line in the selected set has a matching tag.
Otherwise it is a miss, and a line is replaced:

1. If the set has an invalid line, use it.
2. Otherwise evict the line with the smallest last_used timestamp.

The two policies differ in one place only:

- LRU updates last_used on every hit, so the oldest timestamp is the
  least recently used line.
- FIFO sets last_used only when a block is loaded, so the oldest
  timestamp is the line that has been in the cache longest.

The split uses bit shifts and masks:

    offset = address & (block_size - 1)
    index  = (address >> offset_bits) & (num_sets - 1)
    tag    = address >> (offset_bits + index_bits)

## Build and run

Requirements: g++ with C++17 support, make, and Valgrind (Linux or WSL2).
Run all commands from the repository root.

    make                 build the simulator (binary: sim)
    make run             build and run the built-in experiments
    make clean           remove build outputs

Two modes:

    ./sim                               built-in experiments
    ./sim TRACE_FILE CACHE_SIZE WAYS    replay a trace (LRU, 64-byte blocks)

Example:

    ./sim traces/matmul_ijk_32.trace 4096 8

### Capturing traces

The workload is a matrix multiplication of two N x N matrices of double.
It must be compiled without optimization, so that memory accesses are not
removed by the compiler.

    g++ -O0 -g -std=c++17 workloads/matmul.cpp -o matmul
    ./matmul ijk 32
    ./matmul ikj 32

    valgrind --tool=lackey --trace-mem=yes ./matmul ijk 32 2>&1 >/dev/null \
        | grep -E '^ [LSM] ' > traces/matmul_ijk_32.trace

Trace files are about 90 MB and are not committed to the repository.

Trace format (one data access per line): a letter (L load, S store,
M modify), the address in hex, and the size in bytes. The simulator skips
instruction lines. A modify entry is replayed as two accesses, a load and
a store to the same address.

## Results: synthetic patterns

All runs use a 32 KB cache with LRU and 1,000,000 accesses.

### Sequential and random

The results are identical for 1, 2, 4, and 8 ways, except for random 1 MB,
which varies by about 0.01 percentage points.

| Pattern    | Setting     | Hit ratio (%) | Explanation                             |
|------------|-------------|---------------|-----------------------------------------|
| Sequential | step 4      | 93.75         | 1 miss, then 15 hits per block          |
| Sequential | step 64     | 0.00          | Every access is a new block             |
| Sequential | step 128    | 0.00          | Every access is a new block             |
| Random     | range 16 KB | 99.97         | 256 cold misses, data fits              |
| Random     | range 32 KB | 99.95         | 512 cold misses, data fills cache       |
| Random     | range 1 MB  | about 3.1     | Capacity misses, cache is 1/32 of range |

More ways do not help these patterns. They have no conflict misses, and
the 1 MB case is limited by capacity, not by associativity.

### Strided pattern, hit ratio (%)

K is the number of distinct blocks that map to the same set. The pattern
cycles through them for 1000 rounds.

| K | 1 way | 2 ways | 4 ways | 8 ways |
|---|-------|--------|--------|--------|
| 2 | 0     | 99.9   | 99.9   | 99.9   |
| 3 | 0     | 0      | 99.9   | 99.9   |
| 4 | 0     | 0      | 99.9   | 99.9   |
| 5 | 0     | 0      | 0      | 99.9   |
| 9 | 0     | 0      | 0      | 0      |

When K is at most the number of ways, only the first round misses. When K
is larger, LRU always evicts the block that is needed next, so every
access misses.

### LRU versus FIFO hand test

Cache: 2 ways, 256 sets. Addresses A=0x0, B=0x4000, C=0x8000 all map to
set 0. Sequence: A B A C B.

| Policy | A    | B    | A   | C    | B    |
|--------|------|------|-----|------|------|
| LRU    | MISS | MISS | HIT | MISS | MISS |
| FIFO   | MISS | MISS | HIT | MISS | HIT  |

On the access to C, LRU evicts B (A was used more recently), while FIFO
evicts A (A was loaded first). This shows that only LRU reacts to hits.

## Results: matrix multiplication traces

Workload: C = A x B with N = 32, double elements (each matrix is 8 KB,
24 KB in total). Two loop orders compute the same result:

- ijk: the inner loop walks down a column of B.
- ikj: the inner loop walks along a row of B.

Each trace has about 5.94 million data accesses. Because the program is
compiled with -O0, most accesses are to the stack and nearly always hit.
For this reason all hit ratios are high, and the number of misses is the
clearer measure.

### Cache size, 8 ways, LRU

| Cache size | ijk misses | ikj misses | ijk hit (%) | ikj hit (%) |
|------------|------------|------------|-------------|-------------|
| 32768      | 17,380     | 17,381     | 99.7096     | 99.7095     |
| 8192       | 28,367     | 28,707     | 99.5260     | 99.5203     |
| 4096       | 54,952     | 50,263     | 99.0817     | 99.1601     |
| 2048       | 163,014    | 118,071    | 97.2758     | 98.0269     |
| 1024       | 207,435    | 167,941    | 96.5335     | 97.1936     |

- At 32 KB all three matrices fit, so the loop order makes no difference.
- At 8 KB the two orders are within about 1% of each other in misses.
- Below 4 KB, ijk has more misses than ikj: 9% more at 4 KB, 38% more
  at 2 KB, and 24% more at 1 KB.

### Associativity, 4 KB cache, LRU

| Ways | ijk misses | ikj misses | ijk hit (%) | ikj hit (%) |
|------|------------|------------|-------------|-------------|
| 1    | 207,474    | 183,683    | 96.5328     | 96.9305     |
| 2    | 112,323    | 92,906     | 98.1229     | 98.4475     |
| 4    | 68,178     | 58,975     | 98.8607     | 99.0145     |
| 8    | 54,952     | 50,263     | 99.0817     | 99.1601     |

More ways reduce misses for both orders. From 1 way to 8 ways, ijk misses
fall by 74% and ikj misses fall by 73%. The difference between the two
orders shrinks as ways increase, but ikj stays ahead.

## Project layout

    cache-sim-l1l2/
    |-- Makefile
    |-- README.md
    |-- .gitignore
    |-- src/
    |   |-- main.cpp            experiments and trace replay
    |   |-- address.hpp         split address into tag, index, offset
    |   |-- cache.hpp           CacheLine, Policy, Cache class
    |   |-- cache.cpp           Cache implementation
    |   |-- patterns.hpp        sequential, random, and strided generators
    |   |-- trace_reader.hpp    TraceEntry and TraceReader
    |   `-- trace_reader.cpp    trace file parsing
    |-- tests/
    |   `-- test_trace_reader.cpp
    |-- workloads/
    |   `-- matmul.cpp          traced program, two loop orders
    `-- traces/                 generated, not committed

## Planned work

- L1 and L2 hierarchy with local and global hit ratios
- Latency model and average memory access time
- Command-line options for policy and block size
- Larger matrices and a second workload (sorting)
- Next-line and stride prefetchers
- Benchmark tables in the README

## License

None for now.