# Detailed Project Description — Open5G Core DPDK SmartNIC UPF

## What this builds
A production-style lab 5GC user-plane stack:
- **SMF** (PFCP client) programs sessions and rules (PDR/FAR/QER)
- **UPF** (PFCP agent + dataplane) enforces rules at line rate
- **AMF** scaffold (service separation like a real 5GC)

## UPF “SmartNIC style” dataplane
### Control plane: PFCP agent
- Receives PFCP Session Establishment Requests
- Decodes grouped IEs (CreatePDR/CreateFAR/CreateQER)
- Normalizes to an immutable **Session** snapshot
- Publishes TEID → Session mapping into a dataplane session table

### Session table: rte_hash (lockless read/write capable)
- Key: `TEID (u32)`
- Backend: `rte_hash` with `RTE_HASH_EXTRA_FLAGS_RW_CONCURRENCY_LF` when available
- Updates: publish immutable session objects; old versions are retired after readers drain (refcount).

### RSS + multi-lcore workers
- Each worker lcore owns **one RX queue** for N3 and **one TX queue** for N6.
- RSS spreads flows across queues so per-flow state stays on one core.

### Per-lcore TEID cache
- Direct-mapped cache (1024 entries) reduces `rte_hash_lookup_data()` calls under locality.

## Uplink dataflow (N3 → N6)
1. RX burst from N3 (`rte_eth_rx_burst`)
2. Parse Ethernet + IPv4 + UDP, verify UDP/2152
3. Parse GTP-U, extract TEID
4. Lookup Session by TEID (cache → rte_hash)
5. Select PDR and linked FAR/QER
6. FAR action:
   - Drop: free mbuf
   - Forward: decapsulate and send to N6
7. Decap: remove (Eth/IP/UDP/GTPU) in-place
8. Prepend Ethernet header for N6 (static dst MAC)
9. TX burst on N6 (`rte_eth_tx_burst`)

## What to extend for full carrier-grade
- Full PDI matching (UE IP + SDF filters), full downlink encapsulation + buffering
- QER shaping (token bucket, WRED policies)
- N6 routing + ARP/ND cache and dynamic neighbor discovery
- RCU/QSBR session reclamation for high churn
- Telemetry, tracing, HA and state replication
