# Standard Linux Drivers & Architecture

This guide visualizes the flow of data in standard Linux subsystems.

---

## 1. The Linux Device Model (LDM)

The core philosophy: **Separation of Concern**.
- **Bus**: How the CPU talks to the device (I2C, PCI, USB).
- **Device**: The physical hardware description (from Device Tree or Discovery).
- **Driver**: The software logic that knows how to talk to the Device.

```mermaid
graph TD
    User[User Space App] -->|Syscall| VFS[Virtual File System]
    VFS -->|/dev/xyz| Driver[Device Driver]
    
    subgraph Kernel Space
        Driver -->|Register Access| Bus[Bus Subsystem]
        Bus -->|I2C/PCI/USB| Controller[Host Controller Driver]
    end
    
    Controller -->|Physical Wires| HW[Hardware Device]
```

---

## 2. Character Device (GPIO, UART, I2C)

The simplest stack. Direct path from User to Hardware.

**Use Cases**:
- Controlling LEDs (GPIO).
- Reading Sensors (I2C/SPI).
- Serial Consoles (UART).

```mermaid
sequenceDiagram
    participant User as User App
    participant VFS as VFS Layer
    participant Cdev as Char Driver
    participant HW as Hardware

    User->>VFS: write(fd, "A", 1)
    VFS->>Cdev: fops->write()
    Note over Cdev: Copy from User Space
    Cdev->>HW: Write Register (MMIO)
    HW-->>Cdev: (Optional) Interrupt Done
    Cdev-->>VFS: return 1 (byte written)
    VFS-->>User: return 1
```

---

## 3. Block Device (Storage)

Complex because of caching, scheduling, and merging.

**Use Cases**:
- SSDs (NVMe).
- Hard Drives (SATA).
- SD Cards (MMC).

```mermaid
graph TD
    App[Application] -->|write| FS[Filesystem Ext4/XFS]
    FS -->|submit_bio| Block[Block Layer]
    
    subgraph Block Layer
        Block -->|Merge| Queue[Request Queue]
        Queue -->|Sort| Scheduler[IO Scheduler]
    end
    
    Scheduler -->|Dispatch| Driver[Disk Driver]
    Driver -->|DMA| RAM[System RAM]
    Driver -->|Command| Disk[SSD/HDD]
    Disk -->|Interrupt| Driver
```

---

## 4. Network Device

Packet-based. No device file.

**Use Cases**:
- Ethernet (TCP/IP).
- WiFi (802.11).

```mermaid
graph BT
    HW[NIC Hardware] -->|DMA| Ring[RX Ring Buffer]
    HW -->|Interrupt| Driver[Network Driver]
    Driver -->|NAPI Poll| Ring
    Driver -->|sk_buff| Protocol[TCP/IP Stack]
    Protocol -->|Socket| App[User Application]
```

---

## 5. Input Subsystem (evdev)

Standardizes input events (Mouse clicks, Key presses).

**Use Cases**:
- Keyboards, Mice.
- Touchscreens.
- Gamepads.

```mermaid
graph TD
    HW[Hardware] -->|Interrupt| Driver[Device Driver]
    Driver -->|input_report_key| Core[Input Core]
    Core -->|Event| Handler[evdev Handler]
    Handler -->|/dev/input/event0| App[Android / X11 / Wayland]
```

---

## 6. Industrial I/O (IIO)

Designed for sensors (ADC, Accelerometers, Gyroscopes).

**Use Cases**:
- Reading temperature (`/sys/bus/iio/devices/...`).
- High-speed ADC data capture.

```mermaid
graph TD
    HW[Sensor] -->|SPI/I2C| Driver[IIO Driver]
    Driver -->|Raw Value| Sysfs[/sys/bus/iio/...]
    Driver -->|Buffered Data| Buffer[Ring Buffer]
    
    User[User App] -->|read file| Sysfs
    User -->|read /dev/iio:device0| Buffer
```
