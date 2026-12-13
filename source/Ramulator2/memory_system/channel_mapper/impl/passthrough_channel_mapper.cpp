#include "Ramulator2/base/base.h"
#include "Ramulator2/memory_system/channel_mapper/i_channel_mapper.h"

namespace Ramulator {

// Pass-through channel mapper for addr_vec-native frontends.
// Assumes addr_vec[0] is already set by the frontend (or defaults to 0).
// Copies req.addr to req.intra_channel_addr unchanged.
class PassThroughChannelMapper final : public IChannelMapper, public Implementation {
  RAMULATOR_REGISTER_IMPLEMENTATION(IChannelMapper, PassThroughChannelMapper, "PassThroughChannelMapper");

 public:
  void init() override {}

  void setup(int num_channels, int tx_offset) override {}

  void apply(Request& req) const override {
    req.intra_channel_addr = req.addr;
  }
};

}  // namespace Ramulator
