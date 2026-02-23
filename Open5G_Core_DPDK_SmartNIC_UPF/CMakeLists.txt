cmake_minimum_required(VERSION 3.16)
project(Open5G_Core_DPDK_SmartNIC_UPF LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_DPDK "Enable DPDK fast path in UPF" ON)
option(ENABLE_RDMA "Enable RDMA hooks (libibverbs) in UPF" OFF)

add_library(common
    src/common/log.cpp
    src/common/bytes.cpp
    src/common/net.cpp
)
target_include_directories(common PUBLIC src)

add_library(pfcp
    src/pfcp/pfcp_codec.cpp
    src/pfcp/pfcp_schema.cpp
)
target_include_directories(pfcp PUBLIC src)
target_link_libraries(pfcp PUBLIC common)

add_library(upfcore
    src/upf/session_table_std.cpp
    src/upf/gtpu.cpp
    src/upf/dataplane_iface.cpp
)
target_include_directories(upfcore PUBLIC src)
target_link_libraries(upfcore PUBLIC pfcp common)

add_executable(smf
    src/smf/main.cpp
    src/smf/smf.cpp
    src/smf/pfcp_client.cpp
)
target_link_libraries(smf PRIVATE pfcp common)

add_executable(amf
    src/amf/main.cpp
)
target_link_libraries(amf PRIVATE common)

add_executable(pfcp_test
    src/test/pfcp_test.cpp
)
target_link_libraries(pfcp_test PRIVATE upfcore pfcp common)

add_executable(upf
    src/upf/main.cpp
    src/upf/upf.cpp
    src/upf/pfcp_server.cpp
)
target_link_libraries(upf PRIVATE upfcore pfcp common)

if(ENABLE_DPDK)
    find_path(DPDK_INCLUDE_DIR rte_eal.h PATH_SUFFIXES dpdk)
    find_library(DPDK_EAL rte_eal)
    find_library(DPDK_HASH rte_hash)
    find_library(DPDK_MBUF rte_mbuf)
    find_library(DPDK_ETHDEV rte_ethdev)
    find_library(DPDK_NET rte_net)
    find_library(DPDK_RING rte_ring)
    find_library(DPDK_MEMPOOL rte_mempool)
    find_library(DPDK_KVARGS rte_kvargs)
    find_library(DPDK_METER rte_meter)
    find_library(DPDK_PCI rte_pci)
    find_library(DPDK_BUS_PCI rte_bus_pci)

    set(DPDK_LIBRARIES
        ${DPDK_EAL} ${DPDK_HASH} ${DPDK_MBUF} ${DPDK_ETHDEV} ${DPDK_NET} ${DPDK_RING}
        ${DPDK_MEMPOOL} ${DPDK_KVARGS} ${DPDK_METER} ${DPDK_PCI} ${DPDK_BUS_PCI}
    )

    if(DPDK_INCLUDE_DIR AND DPDK_EAL AND DPDK_ETHDEV AND DPDK_HASH)
        message(STATUS "DPDK found: ${DPDK_INCLUDE_DIR}")
        target_compile_definitions(upf PRIVATE CGUPF_ENABLE_DPDK=1)
        target_include_directories(upf PRIVATE ${DPDK_INCLUDE_DIR})
        target_sources(upf PRIVATE
            src/upf/dpdk/eal.cpp
            src/upf/dpdk/eal_autoinit.cpp
            src/upf/dpdk/port.cpp
            src/upf/dpdk/worker.cpp
            src/upf/dpdk/session_table_dpdk.cpp
            src/upf/dpdk/gtpu_pipeline.cpp
        )
        target_link_libraries(upf PRIVATE ${DPDK_LIBRARIES})
    else()
        message(WARNING "ENABLE_DPDK=ON but DPDK not found; UPF will build without DPDK fast path.")
        target_compile_definitions(upf PRIVATE CGUPF_ENABLE_DPDK=0)
    endif()
else()
    target_compile_definitions(upf PRIVATE CGUPF_ENABLE_DPDK=0)
endif()

if(ENABLE_RDMA)
    find_library(IBVERBS ibverbs)
    if(IBVERBS)
        target_compile_definitions(upf PRIVATE CGUPF_ENABLE_RDMA=1)
        target_link_libraries(upf PRIVATE ${IBVERBS})
        target_sources(upf PRIVATE src/upf/rdma/rdma_hook.cpp)
    else()
        message(WARNING "ENABLE_RDMA=ON but ibverbs not found; building without RDMA hooks.")
    endif()
endif()

set_target_properties(smf upf amf pfcp_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
