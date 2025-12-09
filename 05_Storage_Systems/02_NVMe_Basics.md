# Module 5: NVMe (Non-Volatile Memory Express)

The standard for high-speed SSDs over PCIe.

---

## 1. Architecture

NVMe is designed for parallelism.

### Key Concept: Submission & Completion Queues (SQ/CQ)

```mermaid
sequenceDiagram
    participant Host as CPU/Driver
    participant SQ as Submission Queue
    participant DB as Doorbell Reg
    participant SSD as NVMe Controller
    participant CQ as Completion Queue
    
    Host->>SQ: 1. Write Command (in RAM)
    Host->>DB: 2. Ring Doorbell (MMIO)
    SSD->>SQ: 3. DMA Fetch Command
    Note over SSD: Execute Command
    SSD->>CQ: 4. DMA Write Result
    SSD->>Host: 5. MSI-X Interrupt
    Host->>CQ: 6. Process Result
    Host->>DB: 7. Ring CQ Doorbell (Done)
```

- **Submission Queue (SQ)**: Host (CPU) writes commands here (e.g., "Read LBA 0").
- **Doorbell**: Host writes to a register to tell the SSD "I put something in the SQ".
- **Processing**: SSD fetches the command via DMA, executes it, and writes the result to the CQ.
- **Completion Queue (CQ)**: SSD writes status here.
- **Interrupt**: SSD fires an MSI-X interrupt to tell Host "Check the CQ".

**Deep Dive: The Phase Bit**
How does the Host know a new entry is in the CQ without reading a register?
- **Phase Bit**: A bit in the CQ entry.
- Initially, Host expects Phase=1.
- SSD writes entry with Phase=1.
- Host reads it, flips its expectation to Phase=0.
- SSD writes next round with Phase=0.
- This saves a PCIe register read (which is slow).

### Advanced Alternative: Polling Mode Drivers (SPDK)
- **SPDK (Storage Performance Development Kit)**: A User Space driver framework.
- Instead of waiting for interrupts, the CPU spins 100% of the time checking the CQ.
- **Benefit**: Eliminates interrupt overhead and context switches. capable of millions of IOPS per core.

---

## 2. NVMe Commands

### Key Concept: Admin vs I/O Queues
- **Admin Queue**: Used for setup (Create I/O Queues, Get Log Page, Identify Controller).
- **I/O Queues**: Used for actual Read/Write operations.
- **Parallelism**: You can have 65,535 I/O queues. Ideally one per CPU core to avoid locking.

**Deep Dive: PRP vs SGL**
- **PRP (Physical Region Page)**: A simple list of pages. Efficient for small transfers.
- **SGL (Scatter Gather List)**: More complex, allows chaining. Used for large transfers.
- NVMe supports both.

### Advanced Alternative: NVMe over Fabrics (NVMe-oF)
- Encapsulating NVMe commands inside TCP/IP or RDMA packets.
- Allows accessing a remote SSD across the network as if it were local PCIe.
