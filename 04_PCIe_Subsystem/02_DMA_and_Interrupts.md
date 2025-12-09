# Module 4: DMA and Interrupts

High-speed devices don't wait for the CPU to copy data.

---

## 1. Direct Memory Access (DMA)

### Key Concept: Bus Mastering
- **Bus Master**: The device takes control of the bus and writes directly to RAM.
- **Scatter-Gather**: The buffer in RAM might be fragmented (pages scattered). The driver creates a **Scatter-Gather List (SGL)** (Physical Address + Length pairs) and gives it to the device.

```mermaid
graph LR
    Driver[Driver] -->|Creates SGL| Device
    Device -->|Read SGL| RAM_SGL[SGL in RAM]
    RAM_SGL -->|Ptr 1| Page1[Data Page 1]
    RAM_SGL -->|Ptr 2| Page2[Data Page 2]
    Device -->|DMA Write| Page1
    Device -->|DMA Write| Page2
```

**Deep Dive: Arbitration**
What if the CPU and the Device try to access RAM at the same time?
- The **Memory Controller** arbitrates.
- Usually, writes are buffered.
- PCIe has "Traffic Classes" (QoS). Real-time traffic (Audio) can be prioritized over Bulk traffic (File copy).

### Advanced Alternative: Peer-to-Peer DMA (P2P)
- **P2P**: One PCIe device writes directly to another PCIe device (e.g., NVMe SSD -> GPU) without going through system RAM.
- **Benefit**: Reduces latency and CPU/RAM bandwidth usage.

---

## 2. Interrupts (Legacy vs MSI)

### Key Concept: MSI (Message Signaled Interrupts)
- **Legacy INTx**: Shared wires. Slow and complex.
- **MSI**: The device writes a small data packet to a special address (LAPIC).
- **MSI-X**: Extended MSI. Supports 2048 vectors. Allows targeting specific CPU cores for specific queues (e.g., Network RX Queue 0 -> CPU 0, Queue 1 -> CPU 1).

**Deep Dive: The Vector Table**
- In MSI-X, the device has a table in its BAR memory.
- Entry 0: Address `0xFEE00000`, Data `0x21` (Vector 33).
- Entry 1: Address `0xFEE00000`, Data `0x22` (Vector 34).
- The Driver can mask/unmask individual vectors by writing to this table.

### Advanced Alternative: Interrupt Coalescing
- **Coalescing**: The hardware waits to accumulate multiple events (or a timeout) before firing ONE interrupt.
- **Benefit**: Reduces CPU overhead significantly for high-bandwidth devices (100GbE NICs).
