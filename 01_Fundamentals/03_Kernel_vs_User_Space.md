# Module 1: Kernel vs User Space

Understanding the boundary between the OS Kernel and User Applications is critical for driver development.

---

## 1. The Separation

### Key Concept: Protection Rings
- **User Space**: Applications (Browser, Shell, Python) run here. They cannot access hardware directly. They must ask the kernel via **System Calls**.
- **Kernel Space**: The OS Kernel and Drivers run here. They share a single global address space. If a driver crashes, the whole system crashes (Kernel Panic).

### Advanced Alternative: Microkernels
- **Monolithic Kernel (Linux)**: Drivers are part of the kernel. Fast, but risky.
- **Microkernel (Minix, QNX, Zircon)**: Drivers run as *User Space* processes. If a driver crashes, the kernel restarts it. The system stays up. Slower due to message passing overhead.

---

## 2. System Calls (Syscalls)

The API between User and Kernel.

### Key Concept: `ioctl`, `read`, `write`
- When you write `print("hello")` in Python, it eventually calls `write()` syscall.
- The CPU switches from EL0 to EL1.
- The Kernel checks permissions, executes the driver code, and returns to EL0.

### Advanced Alternative: `io_uring` & Kernel Bypass
- **io_uring**: A new Linux interface that uses shared memory ring buffers to submit syscalls asynchronously. Reduces the overhead of switching between User/Kernel modes.
- **Kernel Bypass (DPDK)**: The application maps the network card directly into User Space memory. The application writes to the hardware directly, completely skipping the kernel network stack. Ultra-low latency (used in High-Frequency Trading).

---

## 3. Concurrency in the Kernel

### Key Concept: Preemption & Locking
- **Spinlocks**: A lock where the CPU loops ("spins") until the lock is free. Used in interrupt context where sleeping is not allowed.
- **Mutex**: A lock where the CPU "sleeps" (context switches to another task) if the lock is busy.

### Advanced Alternative: RCU (Read-Copy-Update)
- **RCU**: A synchronization mechanism that allows multiple readers to access data *without any locks* even while a writer is updating it. The writer creates a copy, updates it, and swaps the pointer. Old readers finish with the old data; new readers see new data. Essential for high-performance scaling.
