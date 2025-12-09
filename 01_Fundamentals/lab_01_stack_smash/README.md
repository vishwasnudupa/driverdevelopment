# Advanced Lab 1: Stack Smashing

Understanding the stack frame is crucial for debugging kernel panics ("Oops").

## The Concept
When a function is called, the CPU pushes the **Return Address** onto the stack. When the function returns, it pops that address and jumps to it.
If we write past the end of a local array (`buffer`), we can overwrite that Return Address.

## How to Run (Linux/WSL)

1.  **Compile**:
    ```bash
    gcc -fno-stack-protector -z execstack stack_smash.c -o stack_smash
    ```
    *   `-fno-stack-protector`: Disables "Canaries" (random values checked before return).
    *   `-z execstack`: Allows code execution on the stack (not strictly needed here but good for shellcode).

2.  **Find Address**:
    Run `./stack_smash A`. It will print `Address of hacker_function: 0x...` (e.g., `0x00401136`).

3.  **Craft Payload**:
    We need 64 bytes of junk + 8 bytes (SFP) + 8 bytes (Return Address).
    *Note: On x86_64, the offset might vary due to alignment. You might need to experiment (72 bytes, 80 bytes).*

    Example (using Python to generate input):
    ```bash
    # Try 72 bytes of 'A' then the address (in Little Endian)
    ./stack_smash $(python3 -c "import sys; sys.stdout.buffer.write(b'A'*72 + b'\x36\x11\x40\x00\x00\x00\x00\x00')")
    ```

4.  **Success**:
    If you see `[!!!] YOU HAVE BEEN HACKED! [!!!]`, you successfully hijacked the control flow!
