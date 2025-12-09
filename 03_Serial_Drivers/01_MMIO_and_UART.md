# Module 3: Memory Mapped I/O & UART

This module bridges the gap between hardware registers and software drivers.

---

## 1. Talking to Hardware: MMIO vs Port I/O

How do we send data to a device?

### Key Concept: Memory Mapped I/O (MMIO)
- **Mechanism**: The hardware listens to specific physical memory addresses.
- **Usage**: You use standard pointers (`volatile uint32_t *ptr = 0x09000000`) to read/write.
- **Platform**: ARM uses MMIO almost exclusively. x86 uses it for high-speed devices (PCIe).

**Deep Dive: The `volatile` Keyword**
- Compilers optimize code. If you write:
  ```c
  *ptr = 1;
  *ptr = 2;
  ```
  The compiler might delete the first write because it thinks "only the last value matters".
- **Hardware Disagrees**: The first write might be "Reset Device", the second "Start Device". Both MUST happen.
- `volatile` tells the compiler: "Do not optimize this access. Read/Write exactly as I say."

**Deep Dive: Memory Barriers**
- Even with `volatile`, the **CPU** (not compiler) might reorder writes for performance.
- **`dmb` (Data Memory Barrier)**: Ensures all previous memory accesses complete before any subsequent ones.
- **`dsb` (Data Synchronization Barrier)**: Stricter. Waits for writes to reach the device.

### Advanced Alternative: Port I/O (x86 Legacy)
- **Mechanism**: Special CPU instructions (`inb`, `outb`) and a separate address space (0-65535).
- **Usage**: Used for legacy devices (PS/2 keyboard, RTC) on x86.
- **Next Step**: Modern x86 drivers map Port I/O regions into MMIO space so they can be accessed uniformly.

---

## 2. The UART Protocol

Universal Asynchronous Receiver-Transmitter. The "Hello World" of drivers.

### Key Concept: Framing & Baud Rate
- **Asynchronous**: No clock wire. Both sides must agree on the speed (**Baud Rate**, e.g., 115200).
- **Frame**: Start Bit (0) -> Data Bits (8) -> Stop Bit (1).
- **FIFO**: Hardware buffers (First-In-First-Out) so the CPU doesn't have to handle every single byte immediately.

```mermaid
sequenceDiagram
    participant TX as Transmitter
    participant RX as Receiver
    
    Note over TX, RX: Idle Line (High)
    TX->>RX: Start Bit (Low)
    TX->>RX: D0
    TX->>RX: D1
    TX->>RX: ...
    TX->>RX: D7
    TX->>RX: Stop Bit (High)
```

**Deep Dive: FIFO Watermarks**
- You don't want an interrupt for *every* byte.
- **Trigger Level**: Set the FIFO to interrupt only when it is 1/2 full (e.g., 8 bytes).
- **Timeout**: If 3 bytes arrive and sit there (not reaching the trigger), a "Receive Timeout" interrupt fires so you don't wait forever.

### Advanced Alternative: DMA-based UART
- **Problem**: Interrupt-per-byte is slow (115200 baud = ~11k interrupts/sec).
- **Solution**: Configure DMA to copy incoming data from UART FIFO to RAM automatically. Only interrupt the CPU when the buffer is half full or a timeout occurs (Idle Line Detect).

---

## 3. Driver Structure (Character Device)

In Linux, a UART is a "Character Device".

### Key Concept: `cdev` and File Operations
- **Everything is a File**: `/dev/ttyS0`.
- **Struct `file_operations`**: You implement `open`, `read`, `write`, `close`.
- **Registration**: `alloc_chrdev_region()`, `cdev_init()`, `cdev_add()`.

### Advanced Alternative: TTY Subsystem
- **Raw Char Device**: You handle every byte.
- **TTY Layer**: Linux provides a massive layer above your driver that handles line editing (Backspace, Ctrl+C), echoing, and baud rate settings (`termios`). Your driver just becomes a "TTY Port".
