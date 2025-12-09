# Module 4: PCIe Subsystem

PCI Express (PCIe) is the backbone of modern computers.

---

## 1. Architecture

PCIe is a point-to-point serial link, unlike old PCI which was a shared parallel bus.

### Key Concept: Root Complex & Endpoints

```mermaid
graph TD
    CPU[CPU] --- RC[Root Complex]
    RC ---|Link 1| SW[Switch]
    RC ---|Link 2| EP1[Endpoint: NVMe]
    
    SW ---|Link 3| EP2[Endpoint: GPU]
    SW ---|Link 4| EP3[Endpoint: NIC]
```

- **Root Complex (RC)**: The "Host Bridge". Connects the CPU/RAM to the PCIe bus.
- **Endpoint (EP)**: The device (GPU, NVMe SSD, NIC).
- **Switch**: Expands one port into many (like a USB hub).
- **Topology**: Tree structure.

**Deep Dive: Packets (TLPs)**
PCIe communicates using **Transaction Layer Packets (TLPs)**.
- **Memory Read TLP**: "Read 64 bytes from Address X".
- **Completion TLP**: "Here is the data you asked for".
- **Routing**: Packets are routed by ID (Bus:Dev:Func) for config, or by Address for memory.

### Advanced Alternative: CXL (Compute Express Link)
- **CXL**: Built on top of PCIe physical layer (PCIe 5.0+).
- **Cache Coherency**: Allows the Device (Accelerator) to access CPU memory *coherently* and vice-versa.
- **Memory Expansion**: You can plug in RAM sticks via CXL to expand system memory.

---

## 2. Configuration Space

How does the CPU know what is plugged in?

### Key Concept: Enumeration (Bus Scanning)
- Every PCIe device has a 4KB (or 4MB) **Configuration Space**.
- **Bus:Device:Function (BDF)**: The address (e.g., `04:00.0`).
- The OS scans all possible BDFs by reading Vendor ID/Device ID from Config Space.
- If it returns `0xFFFF`, nothing is there.

**Deep Dive: Depth-First Search (DFS)**
The OS enumeration algorithm:
1.  Start at Bus 0.
2.  Find a Bridge (Switch).
3.  Assign it a secondary bus number (e.g., Bus 1).
4.  Dive into Bus 1. Scan all devices.
5.  If another Bridge is found, assign Bus 2, dive in.
6.  Return and continue.

### Advanced Alternative: Hot Plug
- **Hot Plug**: Adding/Removing devices while the OS is running.
- **Surprise Removal**: Pulling out a drive without unmounting. The driver must handle `0xFF` reads gracefully (which means "device gone").

---

## 3. Base Address Registers (BARs)

How does the device ask for memory?

### Key Concept: BAR Sizing
1.  OS writes `0xFFFFFFFF` to a BAR register in Config Space.
2.  OS reads it back. The device returns `0xFFFFF000` (example).
3.  This tells the OS: "I need 4KB of address space".
4.  OS allocates a physical address (e.g., `0xC0000000`) and writes it to the BAR.
5.  Now, any CPU write to `0xC0000000` goes to the device.

**Deep Dive: Address Decoding**
When you write to `0xC0000000`:
1.  The Root Complex sees the address.
2.  It checks its "Aperture" ranges. "Is this address routed to Port 1 or Port 2?"
3.  It forwards the packet down the tree.
4.  The Device sees the packet. It compares the address with its BAR.
5.  Match! It accepts the write.

### Advanced Alternative: Resizable BARs
- **Re-BAR**: Allows the device to negotiate a larger BAR size (e.g., mapping the entire VRAM of a GPU) for performance.
