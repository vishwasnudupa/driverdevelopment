# Module 6: The Linux Network Stack

The path of a packet from wire to application.

---

## 1. The `sk_buff` (Socket Buffer)

The most important data structure in networking.

### Key Concept: `struct sk_buff`

```mermaid
graph LR
    SKB[sk_buff Struct] -->|head| Start[Memory Start]
    SKB -->|data| PktStart[Packet Header]
    SKB -->|tail| PktEnd[Packet Data End]
    SKB -->|end| MemEnd[Memory End]
    
    subgraph Packet Data
        Start --- PktStart
        PktStart ---|Headers + Payload| PktEnd
        PktEnd --- MemEnd
    end
```

- Contains the packet data and metadata.
- **Headroom/Tailroom**: Empty space at the start/end of the buffer.
- **Zero-Copy**: As the packet moves up the stack (Driver -> IP -> TCP -> Socket), headers are "stripped" by just moving a pointer (`skb->data`), not copying memory.

**Deep Dive: Cloning vs Copying**
- **Clone (`skb_clone`)**: Creates a new `sk_buff` struct pointing to the *same* packet data. Used when multiple protocols need to see the same packet (e.g., Sniffer + TCP). Fast.
- **Copy (`skb_copy`)**: Duplicates the actual data. Slow. Used only when you need to modify the data and someone else is using it.

### Advanced Alternative: XDP (eXpress Data Path)
- **XDP**: Allows running a BPF program inside the driver, *before* the `sk_buff` is allocated.
- **Use Case**: DDoS mitigation. You can drop 20 million packets/second because you don't pay the cost of allocating `sk_buff` for bad packets.

---

## 2. DMA Ring Buffers

How NICs exchange packets with the CPU.

### Key Concept: RX/TX Rings
- **Circular Buffer**: A ring of descriptors in RAM.
- **Descriptor**: Contains Physical Address of the packet buffer + Status bits (Owned by Hardware vs Owned by Software).
- **Flow**:
    1.  Driver fills Ring with empty buffers.
    2.  NIC receives packet, DMA writes it to buffer, flips "Owner" bit.
    3.  NIC fires interrupt.
    4.  Driver sees "Owner" bit changed, processes packet, refills ring.

### Advanced Alternative: DPDK (Data Plane Development Kit)
- **Kernel Bypass**: The application maps the Ring Registers directly into User Space.
- **Poll Mode**: The app spins on the "Owner" bit.
- **Hugepages**: Uses 1GB pages to minimize TLB misses.

---

## 3. NAPI (New API)

### Key Concept: Interrupt Mitigation
- **Problem**: 10Gbps = 14 million packets/sec. You cannot handle 14M interrupts.
- **NAPI**:
    1.  First packet fires interrupt.
    2.  Driver disables interrupts and schedules a "SoftIRQ" (Polling).
    3.  Kernel calls `driver->poll()`.
    4.  Driver processes 64 packets (budget).
    5.  If ring is empty, re-enable interrupts. If not, reschedule poll.

**Deep Dive: The Budget**
- `poll(struct napi_struct *napi, int budget)`
- The kernel gives you a budget (usually 64).
- You process packets until you hit the budget or the ring is empty.
- If you hit the budget, you return. The kernel will call you again later. This prevents the network driver from starving other tasks (like the UI).
