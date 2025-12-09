# Module 1: Architecture Refresher for Driver Developers

This module covers the foundational hardware concepts necessary for writing low-level drivers. We focus on ARM64 (AArch64) as our primary architecture, but concepts apply to x86_64 as well.

---

## 1. Execution Levels (Privilege Modes)

Drivers typically run in a high-privilege mode to access hardware registers directly.

### Key Concept: Exception Levels (ARM64)
The CPU operates in different modes with varying privileges:

```mermaid
graph BT
    EL0[EL0: User Applications] -->|Syscall / Exception| EL1
    EL1[EL1: OS Kernel & Drivers] -->|HVC Instruction| EL2
    EL2[EL2: Hypervisor] -->|SMC Instruction| EL3
    EL3[EL3: Secure Monitor / Firmware]
    
    style EL0 fill:#e1f5fe
    style EL1 fill:#fff9c4
    style EL2 fill:#ffe0b2
    style EL3 fill:#ffccbc
```

- **EL0 (User Mode)**: Where applications run. Restricted access.
- **EL1 (Kernel Mode)**: Where the OS Kernel and Drivers run. Full access to hardware registers.
- **EL2 (Hypervisor Mode)**: For virtualization.
- **EL3 (Secure Monitor)**: TrustZone/Security.

**Deep Dive: The Switching Mechanism**
How do you move from EL0 to EL1? You cannot just "jump" there. You must trigger an **Exception**.
1.  **Syscall**: The app executes `svc #0` (Supervisor Call).
2.  **Hardware Action**: The CPU saves the current state (PSTATE) into `SPSR_EL1` (Saved Program Status Register) and the return address into `ELR_EL1` (Exception Link Register).
3.  **Vector Table**: The CPU jumps to the Exception Vector Table entry for "Synchronous Exception".
4.  **Kernel Entry**: The kernel code at that vector handles the request.
5.  **Return**: The kernel executes `eret` (Exception Return), which atomically restores PSTATE from SPSR and jumps to ELR.

**Why it matters**: Your driver code (in EL1) can execute instructions that crash the system or access physical memory, which EL0 cannot do.

### Advanced Alternative: Virtualization & TrustZone
- **Hypervisors (EL2)**: Instead of writing a driver for the physical hardware, you might write a "backend" driver for a virtual machine (virtio).
- **Secure World (EL3)**: Trusted Execution Environments (TEE) run separate "secure" drivers that the normal OS cannot see.

---

## 2. Memory Management Unit (MMU)

The MMU translates **Virtual Addresses (VA)** used by software into **Physical Addresses (PA)** used by the hardware RAM/Devices.

### Key Concept: Virtual to Physical Translation

```mermaid
graph LR
    CPU[CPU Core] -->|Virtual Address| MMU
    
    subgraph MMU Hardware
        TLB[TLB Cache]
        Walker[Table Walker]
    end
    
    MMU -->|Physical Address| RAM[DRAM / Device]
    
    TLB -.->|Miss| Walker
    Walker -->|Read Tables| RAM
    Walker -.->|Refill| TLB
```

- **Page Tables**: Data structures in RAM that map VA -> PA.
- **TLB (Translation Lookaside Buffer)**: A CPU cache for these translations.
- **Kernel Space vs User Space**: The kernel maps itself into the upper range of virtual memory (e.g., `0xFFFF...`) and maps physical RAM linearly (mostly).

**Deep Dive: The Table Walk**
Modern CPUs use **4-Level Page Tables** (PGD -> PUD -> PMD -> PTE).
1.  **CR3 / TTBR0**: The CPU register holding the physical address of the top-level table.
2.  **The Walk**: When you access a VA, the MMU reads the top bits to index the PGD, follows the pointer to the PUD, and so on.
3.  **Cost**: A single memory access by your code might trigger *4 extra memory accesses* by the MMU to find the address. This is why the **TLB** is critical.

**Why it matters**: When you program a DMA (Direct Memory Access) controller, you must give it **Physical Addresses**, not the Virtual Address your pointer holds.

### Advanced Alternative: IOMMU (SMMU)
- **IOMMU**: A hardware unit that translates addresses *for devices*, just like the MMU does for the CPU.
- **Benefit**: Allows devices to use Virtual Addresses. Protects memory from rogue devices (DMA attacks).

---

## 3. Caching & Coherency

CPUs have fast caches (L1, L2, L3). Devices (usually) write directly to RAM.

### Key Concept: Cache Coherency

```mermaid
sequenceDiagram
    participant CPU
    participant Cache
    participant RAM
    participant Device

    Note over CPU, Device: Non-Coherent DMA Write
    CPU->>Cache: Write Data (Dirty)
    Note right of Cache: Data sits here!
    Device->>RAM: DMA Read
    RAM-->>Device: Returns OLD Garbage
    
    Note over CPU, Device: Solution: Flush
    CPU->>Cache: Clean/Flush (Writeback)
    Cache->>RAM: Write Data
    Device->>RAM: DMA Read
    RAM-->>Device: Returns NEW Data
```

- **The Problem**: If the CPU writes data to a buffer, it might sit in the **Cache** and not reach **RAM**. If a device tries to read that buffer from RAM via DMA, it gets old garbage data.
- **The Solution**:
    - **Cache Cleaning (Flush)**: Pushing data from Cache -> RAM before device read.
    - **Cache Invalidation**: Discarding Cache data so the CPU re-reads fresh data from RAM after device write.
    - **Coherent Interconnects**: Hardware that automatically syncs CPU cache and Device access (common in PCIe, less common in simple embedded).

**Deep Dive: PoC vs PoU**
- **Point of Coherency (PoC)**: The point in the memory system where all agents (CPU, DMA, GPU) see the same copy of data (usually main RAM).
- **Point of Unification (PoU)**: The point where the Instruction Cache and Data Cache of a *single core* see the same data (usually L2).
- Drivers care about **PoC**.

### Advanced Alternative: Non-Temporal Access & Write Combining
- **Write Combining (WC)**: A memory setting where writes are buffered and sent in bursts to PCIe devices to improve throughput, bypassing the cache entirely.
- **Non-Temporal Instructions**: Hints to the CPU that "I will use this data once, don't pollute the cache with it."

---

## 4. Endianness

The order in which bytes are stored in memory.

### Key Concept: Little vs Big Endian
- **Little Endian**: Least significant byte at lowest address (Intel x86, most ARM).
- **Big Endian**: Most significant byte at lowest address (Network protocols, some legacy PowerPC).

**Why it matters**: If your CPU is Little Endian but the Device Register expects Big Endian, writing `0x1234` will result in the device seeing `0x3412`. You must use conversion functions like `cpu_to_be32()`.

### Advanced Alternative: Bi-Endian Processors
- Some architectures (like ARM) can switch endianness at runtime (per page or per process), though this is rare in practice.

---

## 5. Interrupts vs Polling

How the CPU knows the device needs attention.

### Key Concept: Interrupt Request (IRQ)
- **Polling**: The CPU sits in a loop reading a status register (`while (!ready) {}`). Wastes CPU cycles.
- **Interrupts**: The device sends an electrical signal. The CPU pauses current work, jumps to an **Interrupt Service Routine (ISR)**, handles the event, and resumes.

### Advanced Alternative: NAPI & MSI-X
- **NAPI (New API in Linux)**: A hybrid. When a packet arrives, switch to polling mode to process a batch of packets (high throughput), then re-enable interrupts when idle. Prevents "Interrupt Storms".
- **MSI-X (Message Signaled Interrupts)**: Instead of a physical wire, the device writes a specific value to a specific memory address to trigger an interrupt. Allows thousands of distinct interrupts (one per CPU core).
