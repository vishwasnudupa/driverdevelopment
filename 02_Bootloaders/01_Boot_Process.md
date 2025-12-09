# Module 2: The Boot Process

How does a CPU go from "Power On" to "Running Linux"?

---

## 1. The Reset Vector

When power is applied, the CPU Program Counter (PC) is hardcoded to a specific address (e.g., `0x00000000` or `0xFFFF0000`).

### Key Concept: The First Instruction
- The CPU fetches the instruction at the **Reset Vector**.
- This code is usually stored in Read-Only Memory (ROM/Flash) soldered to the board.
- Its job: Initialize the very basics (Stack Pointer) and jump to the main bootloader.

```mermaid
graph TD
    Power[Power On] --> Reset[Reset Vector Fetch]
    Reset --> BootROM[Internal BootROM]
    BootROM -->|Load SPL| SRAM[Internal SRAM]
    SRAM -->|Init DRAM| DRAM[External DDR RAM]
    DRAM -->|Load U-Boot| UBoot[Full U-Boot]
    UBoot -->|Load Kernel| Linux[Linux Kernel]
```

**Deep Dive: The Fetch Cycle**
At `t=0`:
1.  Voltage stabilizes.
2.  Reset line is released.
3.  CPU puts the Reset Address on the Address Bus.
4.  The Memory Controller decodes this address to the Boot ROM (or SPI Flash).
5.  The Instruction is returned on the Data Bus.
6.  CPU decodes and executes.

### Advanced Alternative: BootROM & Secure Boot
- **BootROM**: Modern SoCs (like in phones) have a tiny immutable ROM inside the silicon. It validates the signature of the next stage (Flash) before running it.
- **Chain of Trust**: BootROM -> SPL (Secondary Program Loader) -> U-Boot -> Linux. Each stage verifies the next.

---

## 2. Firmware Interfaces (BIOS vs UEFI)

On x86 (and increasingly ARM), there is a standard firmware layer.

### Key Concept: BIOS (Legacy) vs UEFI (Modern)
- **BIOS**: 16-bit Real Mode. Very limited. Reads the first sector (512 bytes) of the disk (MBR) and executes it.
- **UEFI (Unified Extensible Firmware Interface)**: A mini-OS. Can read file systems (FAT32), load drivers, and has a shell. It loads an `.efi` executable (the bootloader like GRUB or systemd-boot).

**Deep Dive: UEFI Services**
UEFI provides two types of services:
1.  **Boot Services**: Available only while booting (Allocating memory, reading files). Terminated when OS takes over (`ExitBootServices`).
2.  **Runtime Services**: Available *after* OS boots (Setting the System Clock, Rebooting, NVRAM variables).

### Advanced Alternative: Coreboot & LinuxBoot
- **Coreboot**: Open-source firmware that replaces proprietary BIOS/UEFI. Initializes hardware very quickly and jumps to a payload.
- **LinuxBoot**: Uses the Linux Kernel *as* the firmware. You boot a tiny Linux kernel in Flash, which then uses `kexec` to boot the real OS.

---

## 3. Describing Hardware (Device Tree)

On x86, buses like PCIe are "discoverable" (you can ask "who is here?"). On embedded ARM, many devices (UART, I2C) are hardwired and cannot be discovered.

### Key Concept: Device Tree Blob (DTB)
- A data structure passed from the Bootloader to the Kernel.
- It says: "There is a UART at address `0x09000000`, interrupt 1".
- The Kernel reads this to know which drivers to load.

**Deep Dive: `compatible` Strings**
How does the kernel match a driver to a node?
- DTB: `compatible = "arm,pl011", "arm,primecell";`
- Driver: `static const struct of_device_id pl011_ids[] = { { .compatible = "arm,pl011" }, ... };`
The kernel iterates the DTB, finds a match in the driver list, and calls the driver's `probe()` function.

### Advanced Alternative: ACPI (Advanced Configuration and Power Interface)
- Used on x86 and server-grade ARM.
- More complex than DTB. It includes executable bytecode (AML) that the OS executes to handle power management events (e.g., closing a laptop lid).

---

## 4. Lab: Minimal Bootloader

In the `lab_02_minimal_boot` folder, we will write a tiny piece of assembly that:
1.  Runs at the Reset Vector (simulated by QEMU).
2.  Prints a character to the UART.
3.  Hangs.

This demonstrates the absolute first code a CPU runs.
