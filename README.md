# Page Replacement Simulator

> CSE323 · Operating Systems Design · North South University

A **CSE323 Operating Systems Design** project that simulates demand paging in virtual memory. FIFO, LRU, Optimal and CLOCK page-replacement algorithms run **concurrently on separate threads** over the same page reference string, with full frame-by-frame trace tables and hit-ratio comparison.

## Short Introduction

Modern computers run programs far bigger than RAM — so the operating system keeps only the *working set* in physical memory and shuffles pages in and out. When a new page must be loaded and all frames are full, the OS must decide which page to evict. That decision is a page-replacement algorithm, and a bad one can double the number of page faults. This simulator shows the classic algorithms in action: **FIFO** evicts the oldest page, **LRU** evicts the page unused longest, **OPT** cheats and evicts the page that will be needed furthest in the future, and **CLOCK** approximates LRU with a single reference bit. All four run at the same time on separate threads and the results are compared — you can literally watch OPT beat FIFO on the famous textbook reference string.

## Algorithms

| Algorithm | Idea | Approximation of |
|---|---|---|
| FIFO | Evict the oldest loaded page | — |
| LRU | Evict the page unused longest | Perfect |
| OPT | Evict the page needed furthest in the future | Theoretical lower bound |
| CLOCK | Sweep a hand; clear reference bits; evict first 0 | LRU (approximation) |

## Features

- Runs all four algorithms **concurrently on pthreads**
- Frame-by-frame trace table (every reference, every frame, fault markers)
- Fault / hit counts and hit-ratio summary per algorithm
- Automatic "best performer" comparison
- Three input modes: classic textbook string, random generation, manual entry
- Configurable number of frames (1-12)

## How to Build & Run

```bash
gcc main.c -o paging -pthread -Wall
./paging
```

## Sample Output

```
================ RESULTS (frames=3, 20 references) ================
Reference string: 7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1

  FIFO    faults=15   hits=5    hit ratio=25.0%
  LRU     faults=12   hits=8    hit ratio=40.0%
  OPT     faults=9    hits=11   hit ratio=55.0%
  CLOCK   faults=14   hits=6    hit ratio=30.0%

Best performer on this string: OPT (9 page faults)
```

*These exact numbers are the classic results from the Silberschatz operating systems textbook — used as the correctness test for the simulator.*

## OS Concepts Demonstrated

- Virtual memory and demand paging
- Page fault handling
- Frame allocation and replacement policies
- Belady's anomaly discussion (FIFO can get worse with more frames)
- Concurrent execution of independent simulations (pthreads + mutex)

## Tech Stack

- **C (C11)** with POSIX threads

