# Build and Deployment Instructions — Open5G_Core_DPDK_SmartNIC_UPF

## Requirements
- Linux (Ubuntu 22.04+ recommended)
- CMake >= 3.16, g++/clang++ (C++17)

### DPDK (required for the UPF fast path)
- DPDK 21.11+ (22.11/23.x recommended)
- Hugepages configured
- NIC bound to VFIO/UIO with a supported PMD

## System setup (DPDK)

### Hugepages
```bash
sudo sysctl -w vm.nr_hugepages=4096
sudo mkdir -p /mnt/huge
sudo mount -t hugetlbfs nodev /mnt/huge
```

### VFIO (recommended)
```bash
sudo modprobe vfio-pci
# Bind NIC to vfio-pci (example)
# sudo dpdk-devbind.py -b vfio-pci 0000:af:00.0
dpdk-devbind.py --status
```

## Build

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_DPDK=ON ..
cmake --build -j
```

Outputs: `build/bin/{upf,smf,amf,pfcp_test}`

## Run

### Start UPF (DPDK mode)

> EAL args must be passed via `--eal -- ...`

Example for two ports (N3=0, N6=1) and 8 lcores:
```bash
sudo ./build/bin/upf \
  --pfcp-bind 0.0.0.0:8805 \
  --n3-port 0 --n6-port 1 \
  --n6-dst-mac 02:00:00:00:00:02 \
  --rss \
  --eal -- \
    -l 1-8 \
    -n 4 \
    --file-prefix cgupf \
    --socket-mem 2048,2048
```

### Program a demo PFCP session (SMF)
```bash
./build/bin/smf --upf 127.0.0.1:8805
```

This installs an uplink TEID of **0xABCDEFFF**.

## Tests
PFCP codec test (no DPDK required):
```bash
./build/bin/pfcp_test
```

## Lab notes
- N6 uses a **static destination MAC** (`--n6-dst-mac`). In production, replace with ARP/ND + routing.
- RSS is enabled for IPv4/UDP and spreads UDP/2152 across RX queues.
