# Module 7: The USB Stack

Universal Serial Bus (USB) is a complex, polled, host-controlled bus.

---

## 1. Architecture

### Key Concept: Host-Centric

```mermaid
graph TD
    Host[Host Controller] -->|Polls| Hub
    Hub -->|Port 1| Mouse
    Hub -->|Port 2| Keyboard
    Hub -->|Port 3| FlashDrive
```

- **Host Controller (HCD)**: The master. Devices *never* send data unless the Host asks for it.
- **Enumeration**: When you plug in a device, the Host detects voltage change on D+/D- lines, resets the port, and asks "Who are you?" (Get Descriptor).
- **Address**: Host assigns a 7-bit address (1-127).

**Deep Dive: The Enumeration States**
1.  **Attached**: Voltage detected.
2.  **Powered**: Port power enabled.
3.  **Default**: Reset complete. Device answers to Address 0.
4.  **Address**: Host sends `SET_ADDRESS`. Device now answers to new address (e.g., 5).
5.  **Configured**: Host sends `SET_CONFIGURATION`. Device is now ready to use.

### Advanced Alternative: USB On-The-Go (OTG) & Type-C
- **OTG**: A device (like a phone) can switch roles and become a Host (to read a flash drive).
- **Type-C**: Negotiates power (PD) and Alternate Modes (DisplayPort, Thunderbolt) over the same connector using the CC pins.

---

## 2. Endpoints and Pipes

Data flows through "Pipes" to "Endpoints".

### Key Concept: Endpoint Types
1.  **Control (EP0)**: Used for setup/configuration. Bi-directional.
2.  **Interrupt**: Small data, guaranteed latency (Mouse, Keyboard). Polled by host.
3.  **Bulk**: Large data, guaranteed delivery, no latency guarantee (Flash drive).
4.  **Isochronous**: Streaming data, no retry (Webcam, Audio).

### Advanced Alternative: Streams (USB 3.0)
- **Streams**: Allows a single Bulk Endpoint to multiplex multiple data streams (like NVMe queues) to increase throughput for high-speed storage (UASP).

---

## 3. URB (USB Request Block)

The fundamental unit of communication in Linux.

### Key Concept: `struct urb`
- Similar to `sk_buff` (Net) or `bio` (Block).
- **Lifecycle**:
    1.  Driver allocates URB (`usb_alloc_urb`).
    2.  Fills it (Target Device, Endpoint, Buffer, Completion Callback).
    3.  Submits it (`usb_submit_urb`).
    4.  Host Controller processes it.
    5.  Callback is called when done.

**Deep Dive: Scatter-Gather in USB**
- Standard URBs use a single buffer.
- **`urb->sg`**: For high performance (Mass Storage), you can attach a Scatter-Gather list to the URB.
- The Host Controller (xHCI) fetches data directly from the scattered pages in RAM, avoiding a `memcpy` to a contiguous buffer.

### Advanced Alternative: Gadget API
- **Gadget API**: Writing the *Device* side firmware (e.g., making your Raspberry Pi act as a Keyboard).
- You define descriptors and handle "Get Report" requests from the Host.
