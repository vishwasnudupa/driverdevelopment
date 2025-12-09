# Automotive Stacks & Drivers

Automotive software is distinct from standard IT software. It prioritizes **Safety**, **Real-Time** performance, and **Determinism**.

---

## 1. The Big Picture: AUTOSAR

**AUTOSAR (AUTomotive Open System ARchitecture)** is the global standard for car software. It allows you to swap hardware (ECUs) without rewriting the application software.

### A. Classic Platform (CP)
- **Target**: Microcontrollers (Cortex-M, Tricore, PowerPC).
- **OS**: OSEK/VDX (Static RTOS). No dynamic memory allocation (`malloc` is banned).
- **Use Case**: Engine Control, Braking (ABS), Airbags.
- **Architecture**:
    ```mermaid
    graph BT
        HW[Microcontroller] --> MCAL[MCAL Drivers]
        MCAL --> ECU[ECU Abstraction]
        ECU --> Service[Services (Diag, Mem, Comm)]
        Service --> RTE[RTE - Runtime Environment]
        RTE --> App[Application Layer (SWC)]
    ```
    - **MCAL (Microcontroller Abstraction Layer)**: The "Drivers". Standardized API for ADC, PWM, SPI, CAN. If you change chips, you only change the MCAL.

### B. Adaptive Platform (AP)
- **Target**: High-performance SoCs (Cortex-A, x86).
- **OS**: POSIX-compliant (Linux, QNX).
- **Use Case**: Infotainment, Autonomous Driving (ADAS), V2X.
- **Architecture**: Service-Oriented Architecture (SOA) using C++ and Ethernet.

---

## 2. In-Vehicle Networking (IVN) Drivers

Cars don't use TCP/IP for everything. They use specialized buses.

### A. CAN (Controller Area Network)
- **What**: A robust, two-wire differential bus. Broadcast based (everyone hears everything).
- **Driver Role**:
    - **Mailboxes**: Hardware filters to accept only specific IDs (e.g., Engine Speed ID 0x100).
    - **Bus Off**: Handling error states if the bus is noisy.
- **Linux Stack**: **SocketCAN**. It makes CAN look like a network interface (`can0`). You use sockets (`socket(PF_CAN)`) to read/write frames.

### B. LIN (Local Interconnect Network)
- **What**: Single-wire, cheap, slow (20kbps). Master-Slave.
- **Driver Role**:
    - **Schedule Table**: The Master driver must send headers at precise intervals. The Slave driver responds.
- **Use Case**: Windows, Wipers, Ambient Lighting.

### C. Automotive Ethernet (100BASE-T1)
- **What**: Ethernet over a single twisted pair (lighter weight).
- **Driver Role**:
    - **PTP (Precision Time Protocol)**: Syncing clocks across the car to nanosecond precision (802.1AS).
    - **AVB/TSN**: Audio Video Bridging / Time Sensitive Networking. Guarantees bandwidth for cameras.

---

## 3. Safety & Certification (ISO 26262)

You cannot just write code and ship it.

- **ASIL (Automotive Safety Integrity Level)**:
    - **ASIL-D**: Highest risk (Steering, Brakes). Code must be redundant and formally verified.
    - **ASIL-A**: Low risk (Rear lights).
- **MISRA C**: A strict subset of C. No pointer arithmetic, no variable length arrays, no `goto`.

---

## 4. Comparison: Linux vs AUTOSAR Driver

| Feature | Linux Driver | AUTOSAR MCAL Driver |
| :--- | :--- | :--- |
| **Allocation** | Dynamic (`kmalloc`) | Static (Configured at compile time) |
| **Concurrency** | Preemptive (Spinlocks/Mutex) | Cooperative / Interrupt-driven |
| **API** | `open`, `read`, `write` | `Adc_StartGroupConversion`, `Can_Write` |
| **Config** | Device Tree (Runtime) | ARXML / Tresos (Compile Time) |
| **Goal** | Throughput & Features | Latency & Safety |

---

## 5. Architecture Diagram: The Modern Car

```mermaid
graph TD
    subgraph Zone_Controller_Front
        Sensor[Radar/Camera] -->|MIPI/CSI| SoC[ADAS SoC (Linux/QNX)]
        SoC -->|Ethernet| Gateway
    end

    subgraph Body_Domain
        Switch[Window Switch] -->|LIN| MCU[Body MCU (AUTOSAR CP)]
        MCU -->|CAN| Gateway
    end

    subgraph Central_Gateway
        Gateway[Central Gateway]
        Gateway -->|PCIe| Cloud[Telematics Unit]
    end
```
