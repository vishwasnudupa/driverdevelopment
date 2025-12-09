# Driver Stacks Comparison: When to use what?

In Linux (and most OSs), drivers are categorized into three main "Stacks" or "Classes". Choosing the right one is the first step in design.

---

## 1. The Three Big Classes

### A. Character Devices (`cdev`)
- **What it is**: A stream of bytes. You read/write data sequentially.
- **Interface**: A file in `/dev` (e.g., `/dev/ttyS0`, `/dev/i2c-1`).
- **Key Operations**: `open`, `read`, `write`, `ioctl`.
- **Use Case**:
    - Low-speed interfaces (UART, I2C, SPI).
    - Control interfaces (GPIO, FPGA control registers).
    - Custom hardware that doesn't fit elsewhere.
- **Pros**: Simplest to write. Flexible (use `ioctl` for anything).
- **Cons**: Inefficient for massive data (CPU copy).

### B. Block Devices (`blkdev`)
- **What it is**: Random access storage. Data is transferred in fixed-size blocks (sectors).
- **Interface**: A file in `/dev` (e.g., `/dev/sda`, `/dev/nvme0n1`). Can be formatted with a filesystem.
- **Key Operations**: `submit_bio` (asynchronous I/O).
- **Use Case**:
    - Hard Drives, SSDs, NVMe.
    - RAM Disks.
    - SD Cards / Flash.
- **Pros**: Integrated with the OS Page Cache and Filesystems.
- **Cons**: Complex. Requires handling request queues and merging.

### C. Network Interfaces (`netdev`)
- **What it is**: Packet transmission.
- **Interface**: **NO device file**. You see it via `ip link` (e.g., `eth0`, `wlan0`).
- **Key Operations**: `ndo_start_xmit` (TX), `netif_rx` (RX).
- **Use Case**:
    - Ethernet, WiFi, Bluetooth, CAN bus.
- **Pros**: Hooks into the TCP/IP stack automatically.
- **Cons**: You cannot "open" it like a file. You must use Sockets.

---

## 2. The Bus Subsystems

These are "wrappers" that help you find your device. Your driver usually sits on a **Bus** and registers as a **Class**.

| Bus | Characteristics | Typical Class |
| :--- | :--- | :--- |
| **Platform** | Devices hardwired in silicon (SoC). Found via Device Tree. | Char / Net / Block |
| **PCIe** | High speed, discoverable. DMA is mandatory for performance. | Net (100G NIC) / Block (NVMe) |
| **USB** | Hot-pluggable, polled. Host Controller handles the wire. | Char (Serial) / Net (WiFi dongle) |
| **I2C/SPI** | Low speed, master-slave. | Char (Sensors, RTC) |

---

## 3. Kernel Space vs User Space

Do you *really* need to write a Kernel Module?

### Option A: Kernel Driver (The Classic Way)
- **Where**: `drivers/char/`, `drivers/net/`.
- **Why**:
    - You need to handle **Interrupts**.
    - You need to share the device between multiple apps.
    - You need security (privileged access).
- **Downside**: A bug crashes the whole system (BSOD/Kernel Panic). Hard to debug.

### Option B: User Space Driver (UIO / VFIO)
- **Where**: An application written in C/C++/Rust running in userspace.
- **Mechanism**:
    - **UIO (Userspace I/O)**: Kernel maps device registers to User Space. Kernel handles the IRQ (bare minimum) and notifies User Space.
    - **VFIO (Virtual Function I/O)**: Uses the IOMMU to allow User Space to do **DMA** safely.
- **Why**:
    - **Performance**: Bypass the kernel overhead (Context Switches). Used in High-Frequency Trading (DPDK) and High-Performance Storage (SPDK).
    - **Stability**: If the driver crashes, just restart the app. The OS stays up.
    - **License**: You don't want to open-source your driver (GPL).
- **Downside**: No standard kernel APIs (no TCP/IP stack, no Filesystem). You have to implement *everything* yourself.

---

## 4. Decision Matrix: What should I build?

| Scenario | Recommended Stack | Why? |
| :--- | :--- | :--- |
| **"I built a custom FPGA accelerator."** | **Char Device (`cdev`)** | You need `ioctl` to send custom commands and `mmap` for data. |
| **"I'm making a new SSD controller."** | **Block Device (`blkdev`)** | You want to put a filesystem (Ext4) on it. |
| **"I'm making a specialized router."** | **User Space (DPDK)** | You need to process 100M packets/sec. Kernel is too slow. |
| **"I'm reading a temperature sensor."** | **Industrial I/O (IIO)** | Linux has a specific subsystem for sensors. Don't write a raw Char driver. |
| **"I'm writing a driver for a USB Toaster."** | **USB Class Driver** | Likely a Char device, or use `libusb` in User Space. |
| **"I want to learn."** | **Char Device** | Start here. It teaches you the basics of VFS, locking, and memory. |
