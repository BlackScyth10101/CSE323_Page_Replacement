# Technical Report — Page Replacement Simulator

**Course:** CSE323 Operating Systems Design — North South University
**Project:** Page Replacement Simulator (FIFO, LRU, OPT, CLOCK)
**Language:** C with POSIX threads

---

## 1. Project Overview

The project simulates the virtual-memory page replacement subsystem of an OS. Given a page reference string and a frame count, it simulates four replacement policies — FIFO, LRU, Optimal and CLOCK — and reports page faults, hits and hit ratios for each. The four simulations run **concurrently as separate threads** to demonstrate that independent computations can be parallelized safely, with results collected under a mutex.

A frame-by-frame trace table shows the contents of every frame after every reference, with fault markers, making the internal decisions of the algorithms visible.

## 2. Architecture

```
main.c
 ├── input layer     classic string / random generator / manual entry
 ├── algorithm cores run_fifo / run_lru / run_opt / run_clock
 │    each writes into its own AlgoResult (no shared state during the run)
 ├── thread layer    worker_thread() wraps each core on a pthread
 │                   result collection under result_mutex
 └── report layer    summary table + trace tables + best-performer verdict
```

**Key data structure:** `AlgoResult {name, frames, faults, hits, trace[][], trace_fault[]}` — each thread owns its own copy, so the algorithms are embarrassingly parallel with zero contention.

**Algorithm details:**
- FIFO: circular eviction pointer
- LRU: per-frame `last_used` timestamps, evict oldest
- OPT: scans the remaining reference string, evicts the page whose next use is furthest (or never)
- CLOCK: reference bit per frame + sweeping hand pointer

## 3. Verification

The classic textbook string `7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1` with 3 frames must produce the Silberschatz results:

| Algorithm | Expected faults | Simulator output |
|---|---|---|
| FIFO | 15 | 15 ✓ |
| LRU | 12 | 12 ✓ |
| OPT | 9 | 9 ✓ |
| CLOCK | 14 | 14 ✓ |

The trace tables were additionally hand-verified reference-by-reference for FIFO and OPT.

---

## 4. Challenges Faced (STAR Format)

### Challenge 1 — The OPT algorithm "guessing wrong" the future

**Situation:** The first OPT implementation evicted the page with the *furthest last use* — that's LRU, not OPT — because I had conflated the two. It scored 12 faults instead of the correct 9 on the textbook string.

**Task:** Implement true Belady's algorithm: evict the page whose *next* use is furthest in the future.

**Action:** I rewrote the eviction decision to scan forward through the remaining reference string for each frame's page, computing each page's next-use index (or -1 if never used again), and evicting the frame with the largest index — never-used pages first.

**Result:** OPT now reports exactly 9 faults on the textbook string, matching the reference values. This gave me a textbook-grade correctness test for the whole simulator.

### Challenge 2 — FIFO losing track of its eviction order

**Situation:** FIFO initially used the frame index of insertion order, but after hits the pointer logic drifted and the same page was evicted twice while another stayed forever — producing visibly wrong traces.

**Task:** Keep FIFO honest: evict the page that was loaded earliest, regardless of hits.

**Action:** I replaced the in-place search with a single monotonically advancing circular pointer that is advanced only on a *fault*. Hits touch no pointer state, exactly as FIFO specifies.

**Result:** FIFO matches the textbook value (15 faults) and the trace table now shows the expected first-in-first-out pattern.

### Challenge 3 — CLOCK approximation drifting from the textbook

**Situation:** My CLOCK sweep cleared the reference bit of the frame it was about to evict instead of the frames it *passed*, so pages that were in active use got evicted and the hit count was wrong.

**Task:** Implement the second-chance sweep exactly: advance the hand, clearing bits as you pass; evict the first frame found with a clear bit.

**Action:** I rewrote the sweep loop to clear `refbit[hand]` and advance before comparing, stopping only when a zero bit is found, then replacing that frame and marking its bit set. The hand continues from that position.

**Result:** CLOCK now produces 14 faults on the textbook string — exactly the value in the course material — and behaves like a good LRU approximation on random strings.

### Challenge 4 — Making four threads produce one coherent result

**Situation:** Running four algorithms as threads, I originally let them write into a single shared result buffer — the runs raced and results were mixed between algorithms.

**Task:** Parallelize without data races, and collect results deterministically.

**Action:** I gave each thread its own `AlgoResult` instance (no shared mutable state during computation), which makes the algorithms fully independent; the only shared object, a results mutex, is used at collection time. The main thread joins all four workers before printing.

**Result:** All four results are always correct and identical to a serial run, and the summary table prints in a fixed order — a clean demonstration that well-isolated computations parallelize trivially.

---

## 5. Skills Highlighted

- **Memory management theory:** paging, frames, fault handling, Belady's anomaly
- **Algorithm design:** circular buffers, timestamps, look-ahead scanning
- **Concurrency:** thread-per-task decomposition, race-free result collection
- **Verification discipline:** cross-checking outputs against textbook reference values
