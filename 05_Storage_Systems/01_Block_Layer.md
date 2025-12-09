# Module 5: The Linux Block Layer

Storage devices are accessed in "blocks" (usually 512 bytes or 4KB), not byte-by-byte like UARTs.

---

## 1. The `bio` Structure

The fundamental unit of I/O in the Linux Kernel.

### Key Concept: `struct bio`
- Represents an in-flight I/O request.
- Contains:
    - **Target Device**: Which disk?
    - **Sector**: Where on disk?
    - **Size**: How much data?
    - **Pages**: List of RAM pages containing the data (Scatter-Gather).

**Deep Dive: The Completion Callback (`bi_end_io`)**
- Since I/O is asynchronous, the submitter (Filesystem) attaches a callback function.
- When the driver finishes, it calls `bio_endio()`.
- This triggers the callback, which wakes up the waiting process or frees the memory.

### Advanced Alternative: `struct request` & I/O Schedulers
- **Merging**: If you read sector 10 and then sector 11, the OS merges them into one larger request to reduce overhead.
- **Sorting (Elevator Algorithm)**: The OS reorders requests to minimize disk head movement (for HDDs). For NVMe/SSDs, we use **blk-mq** (Multi-Queue) which bypasses complex scheduling.

---

## 2. Block Device Operations

### Key Concept: `submit_bio`
- The filesystem (Ext4, XFS) calls `submit_bio()`.
- The Block Layer processes it (merging/splitting).
- Eventually, it calls your driver's `make_request` function (or places it in a queue for you to fetch).

**Deep Dive: Splitting**
- What if a `bio` is too big for the hardware (e.g., 1MB bio, but hardware max transfer is 128KB)?
- The Block Layer automatically **splits** the bio into smaller chunks.
- The original bio waits until *all* chunks are complete.

### Advanced Alternative: Zoned Storage (SMR/ZNS)
- **Zoned Namespaces**: You cannot overwrite data randomly. You must write sequentially within a "Zone". Requires special filesystem support (F2FS, Btrfs).
