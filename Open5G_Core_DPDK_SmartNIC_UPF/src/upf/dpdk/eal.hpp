#pragma once
namespace cg::upf::dpdk { bool init_eal_from_cmdline(int argc, char** argv, int eal_arg_index); void shutdown_eal(); }
