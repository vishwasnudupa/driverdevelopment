# Module 2: U-Boot Internals

**Das U-Boot** is the de-facto standard bootloader for embedded Linux.

---

## 1. The Stages of U-Boot

U-Boot is often too big to fit in the tiny internal SRAM of an SoC.

### Key Concept: SPL (Secondary Program Loader)
1.  **BootROM** (Silicon): Loads SPL from Flash to internal SRAM.
2.  **SPL** (Tiny U-Boot): Initializes the main RAM (DDR). Loads the full U-Boot to RAM.
3.  **U-Boot** (Full): Has command line, network support, USB, etc. Loads Linux.

**Deep Dive: `board_init_f` vs `board_init_r`**
- **`board_init_f` (Front)**: Runs from **SRAM** (or Flash). Stack is small. Global variables are NOT available (BSS not initialized). Goal: Turn on DRAM.
- **`board_init_r` (Rear)**: Runs from **DRAM**. Full C environment. Goal: Load the OS.

### Advanced Alternative: Falcon Mode
- **Falcon Mode**: SPL skips the full U-Boot and loads the Linux Kernel directly.
- **Benefit**: Extremely fast boot time (milliseconds). Used in automotive/industrial.

---

## 2. Relocation

### Key Concept: Self-Relocation
- U-Boot is linked to run at a specific address.
- However, it might be loaded anywhere.
- During startup, U-Boot calculates its own size, reserves memory at the *top* of RAM, copies itself there, and "fixes up" all pointers (relocation table) so it can run from the new location.
- **Why?** To free up the lower RAM for the Linux Kernel.

```mermaid
graph TD
    subgraph RAM_Before[RAM Before Relocation]
        LowRAM[Low RAM: U-Boot Loaded Here]
        HighRAM[High RAM: Empty]
    end
    
    subgraph RAM_After[RAM After Relocation]
        LowRAM_Free[Low RAM: Free for Linux]
        HighRAM_UB[High RAM: U-Boot Running Here]
    end
    
    LowRAM -->|Copy & Fixup| HighRAM_UB
```

**Deep Dive: The GOT (Global Offset Table)**
When code moves, absolute pointers break.
- U-Boot uses `-fPIC` (Position Independent Code).
- All global variable accesses go through the GOT.
- During relocation, U-Boot iterates through the GOT and adds the "Relocation Offset" (New Address - Old Address) to every entry.

---

## 3. U-Boot Driver Model (DM)

Modern U-Boot works like the Linux Kernel.

### Key Concept: The Driver Model
- Old U-Boot: Hardcoded drivers (`serial_init()`).
- New U-Boot: `U_BOOT_DRIVER` macros. Drivers are probed based on the Device Tree.
- **Class**: `UCLASS_SERIAL`, `UCLASS_ETH`.
- **Ops**: `putc`, `getc`.

**Deep Dive: The `uclass`**
A `uclass` defines the standard API for a type of device.
- `UCLASS_SERIAL` mandates that every driver must implement `putc` and `getc`.
- The upper layer (command line) just calls `serial_putc()`, which finds the active device in the `uclass` and calls its specific `ops->putc`.

### Advanced Alternative: UEFI Implementation in U-Boot
- U-Boot can now *act* as a UEFI implementation.
- This means standard generic Linux distros (Fedora, Debian) can boot on an embedded board using standard GRUB, thinking they are on a PC.
