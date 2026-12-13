target_sources(${CHAMPSIM_TARGET}
    PRIVATE
    channel_mapper/impl/cache_line_interleave.cpp
    channel_mapper/impl/gem5_port_interleave.cpp
    channel_mapper/impl/passthrough_channel_mapper.cpp
    impl/generic_dram_system.cpp)
