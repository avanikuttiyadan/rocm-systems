* Fixed `NCCL_P2P_MAX_PEERS` below the communicator size on 256-channel P2P pools, where send/recv could decode the wrong part of a transfer or drop it.
