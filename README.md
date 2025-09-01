
# canctl: A Comprehensive SocketCAN Utility for Embedded Linux

`canctl` is a C-based command-line utility for controlling and diagnosing CAN bus interfaces on Embedded Linux systems.  
It provides an integrated toolchain for interface management, packet transmission/reception, and hardware bring-up of external MCP2515 controllers over SPI.

---

## Features

- **MCP2515 Bring-Up**  
  - Custom Device Tree Overlays for MCP2515 CAN controllers over SPI  
  - Enables multiple simultaneous CAN interfaces by resolving kernel resource conflicts  

- **Advanced SocketCAN Control**  
  - Hardware-level message filtering (`setsockopt`)  
  - High-precision kernel timestamping with `recvmsg()`  

- **Interface Management**  
  - Wraps `iproute2` commands for bitrate configuration and interface up/down control  
  - Unified access through a single command-line utility  

- **Robust Architecture**  
  - Modular C codebase with POSIX-compliant argument parsing (`getopt_long`)  
  - Portable and managed with Git  

---

## Build and Installation

```bash
# Clone the repository
git clone https://github.com/yourusername/canctl-socketcan-utility.git
cd canctl-socketcan-utility

# Build
make

# Install (optional, requires root privileges)
sudo make install
````

---

## Usage Examples

```bash
# List available CAN interfaces
./canctl list

# Bring up can0 at 500k bitrate
./canctl up can0 500000

# Transmit a CAN frame (ID 123, data DEADBEEF)
./canctl tx can0 123#DEADBEEF

# Receive frames with timestamping
./canctl rx can0
```

---

## Project Structure

```
├── src/                # Source code
│   ├── canctl.c        # Main CLI utility
│   ├── can_ops.c       # CAN transmit/receive logic
│   ├── dts/            # Device Tree Overlays for MCP2515
├── include/            # Header files
├── Makefile            # Build system
└── README.md           # Documentation
```

---

## Technical Details

* Developed in **C** for embedded Linux
* Built on the **SocketCAN framework**
* Utilizes **Device Tree Overlays** for hardware configuration
* Tested with **MCP2515 controllers over SPI** on Raspberry Pi
  
