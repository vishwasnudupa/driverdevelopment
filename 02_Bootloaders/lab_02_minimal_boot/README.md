# Lab 2: Minimal Bootloader

This lab demonstrates the simplest possible code that can run on the hardware.

## Files
- `boot.s`: The assembly code. It writes directly to the UART memory address (`0x09000000`) to print characters.
- `linker.ld`: Tells the linker to place our code at `0x40000000`, which is where QEMU expects the kernel.
- `Makefile`: Automates building and running.

## How to Run

1.  **Build**:
    ```bash
    make
    ```

2.  **Run**:
    ```bash
    make run
    ```

3.  **Expected Output**:
    You should see `Hi!` printed in the terminal, and then it will hang (Ctrl+A, X to exit).

## Key Concept Demonstrated
**Memory Mapped I/O (MMIO)**: We didn't use `printf`. We just wrote a number to a specific memory address, and the hardware translated that write into an electrical signal on the UART TX wire.
