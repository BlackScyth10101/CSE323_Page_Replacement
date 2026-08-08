# Demo Video Script — Page Replacement Simulator (2-3 minutes)

---

## [0:00-0:20] Introduction (20s)

> "This is my CSE323 project: a **page replacement simulator** in C. RAM is always smaller than what programs want, so operating systems move pages between memory and disk. When all frames are full and a new page arrives, the OS must choose one to evict — and that choice can double the number of page faults. This simulator runs the four classic algorithms — FIFO, LRU, Optimal and CLOCK — all at the same time on separate threads, and compares them."

## [0:20-0:45] The classic string test (25s)

> "I run the famous textbook reference string — 7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1 — with three frames. And here are the results: FIFO 15 faults, LRU 12, CLOCK 14, and Optimal just 9. These are the exact numbers from the Silberschatz textbook, which is how I verified the simulator is correct."

*(option 1 → show results table)*

## [0:45-1:30] The trace table — seeing the algorithms think (45s)

> "The trace table makes the decisions visible. Here, every row is a frame and every column is a reference; an X marks a page fault. Watch FIFO: it simply evicts the oldest page — you can see pages rotating out in arrival order. And now OPT: when page 3 arrives, it evicts the page that will be needed furthest in the future — that's why it's the theoretical optimum. This is what page replacement actually looks like inside an operating system."

*(toggle trace on / scroll through FIFO and OPT traces)*

## [1:30-2:00] Frames + random workloads (30s)

> "The simulator also generates random reference strings of any length, and the number of frames is configurable — with FIFO you can even demonstrate Belady's anomaly, where giving the system *more* frames makes performance worse. Here's a 40-reference random run: LRU beats FIFO, OPT is best, CLOCK lands in between — exactly the pattern you'd expect."

*(option 2 → 40 refs → option 4 → frames 4 → run again)*

## [2:00-2:30] Threading + close (30s)

> "One implementation detail: these four runs are executing *simultaneously* on separate threads — each algorithm owns its own result buffer, so they don't interfere, and the main thread collects them under a mutex. Concurrency that doesn't break correctness. Full source, STAR-format technical report and this demo are in the repository. Thanks for watching!"

---

## Checklist before recording
- [ ] Confirm the 15/12/9/14 numbers before recording
- [ ] Run the random demo once to pick a clean string
- [ ] Type slowly; pause on the results table
- [ ] Keep under 3 minutes
