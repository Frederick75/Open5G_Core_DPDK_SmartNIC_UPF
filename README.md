# Open5G Core — DPDK SmartNIC UPF (C++17)

This repo is a **production-style lab implementation** of a 5G Core split into **AMF/SMF/UPF** services, focusing on a **fully functional DPDK UPF fast path**:
- **PFCP (N4)** control plane programming of **PDR/FAR/QER**
- **DPDK** dataplane with **RSS**, **multi-lcore workers**, and **rte_hash** TEID session lookup
- **Per-lcore TEID cache** (direct-mapped) to reduce hash traffic
- **GTP-U** decapsulation pipeline (N3 → N6)
- Optional **RDMA hook module** (integration point)

Binaries:
- `upf` — DPDK SmartNIC-style UPF
- `smf` — PFCP client that programs a demo session
- `amf` — stub service scaffold
- `pfcp_test` — PFCP codec tests (no DPDK required)

Docs:
- `docs/BUILD_AND_DEPLOY.md`
- `docs/PROJECT_DESCRIPTION.md`
