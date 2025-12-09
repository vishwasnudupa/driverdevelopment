# Module 1: Environment Setup

We will set up a development environment using **QEMU** (to emulate an ARM64 board) and a **Cross-Compiler** (to build code on your PC that runs on ARM64).

---

## 1. The Toolchain (GCC)

Your PC is likely x86_64. The target is ARM64. You cannot use the standard `gcc`.

### Key Concept: Cross-Compilation
- **Host**: Where you compile (your PC).
- **Target**: Where the code runs (the emulated ARM64 board).
- **Toolchain**: The set of tools (`aarch64-linux-gnu-gcc`, `ld`, `as`, `objcopy`) designed to build ARM binaries on x86.

### Advanced Alternative: LLVM/Clang & Yocto
- **Clang**: Can cross-compile by just passing a flag (`--target=aarch64-linux-gnu`). It's often faster and provides better error messages than GCC.
- **Yocto/Buildroot**: Automated build systems that generate the *entire* toolchain and root filesystem from scratch.

---

## 2. The Emulator (QEMU)

QEMU translates ARM instructions to x86 instructions at runtime.

### Key Concept: Machine Emulation (`qemu-system-aarch64`)
- We will use the `virt` machine type, which is a generic ARM board supported by QEMU.
- Command example:
  ```bash
  qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel Image
  ```

### Advanced Alternative: Hardware-Assisted Virtualization (KVM)
- If you were running on an ARM64 server (e.g., AWS Graviton), you could use **KVM** (`-enable-kvm`). This runs instructions directly on the CPU (Virtualization) instead of translating them (Emulation), resulting in near-native speed.

---

## 3. Lab: Setup on Windows (WSL2)

Since you are on Windows, we will use **WSL2 (Ubuntu)**.

### Step 1: Install Dependencies
Open your WSL terminal and run:
```bash
sudo apt update
sudo apt install build-essential qemu-system-arm gcc-aarch64-linux-gnu gdb-multiarch
```

### Step 2: Verify Installation
Check if the compiler is available:
```bash
aarch64-linux-gnu-gcc --version
```
Check QEMU:
```bash
qemu-system-aarch64 --version
```

### Step 3: Workspace Layout
Ensure your directory looks like this:
```
~/AIdriverdev/
├── 01_Fundamentals/
├── 02_Bootloaders/
...
```

---

## 4. Building a "Bare Metal" Hello World

To verify the toolchain, let's build a tiny program that does nothing but loop.

**File: `test.s`**
```assembly
.global _start
_start:
    mov x0, #1      /* Move 1 into register x0 */
    b .             /* Branch to self (infinite loop) */
```

**Build:**
```bash
aarch64-linux-gnu-as test.s -o test.o
aarch64-linux-gnu-ld test.o -o test.elf
```

**Run in QEMU:**
```bash
qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel test.elf
```
*(Note: It will hang because of the infinite loop. Press `Ctrl+A` then `x` to exit QEMU).*
