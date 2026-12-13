#include <stdexcept>

#include <fmt/format.h>

#include "Ramulator2/base/param.h"
#include "Ramulator2/controller/i_controller.h"
#include "Ramulator2/memory_system/channel_mapper/i_channel_mapper.h"
#include "Ramulator2/memory_system/i_memory_system.h"
#include "Ramulator2/translation/i_translation.h"

namespace Ramulator {

class GenericDRAMSystem final : public IMemorySystem, public Implementation {
  RAMULATOR_REGISTER_IMPLEMENTATION(IMemorySystem, GenericDRAMSystem, "GenericDRAM");

 protected:
  IChannelMapper* m_channel_mapper;
  std::vector<IController*> m_controllers;
  unsigned int m_clock_ratio = 1;
  int m_tx_bytes = 0;

 public:
  int s_num_read_requests = 0;
  int s_num_write_requests = 0;

 public:
  void init() override {
    RAMULATOR_PARSE_PARAM(m_clock_ratio, unsigned int, "clock_ratio").required();
    RAMULATOR_CREATE_CHILD(m_channel_mapper, IChannelMapper);

    // Each controller = one channel. DRAM config lives inside each controller.
    RAMULATOR_CREATE_CHILD_LIST(m_controllers, IController);
    if (m_controllers.empty()) {
      throw std::runtime_error("GenericDRAM requires at least one controller");
    }
    for (size_t i = 0; i < m_controllers.size(); i++) {
      dynamic_cast<Implementation*>(m_controllers[i])->set_id(fmt::format("Channel {}", i));
      m_controllers[i]->set_channel_id(static_cast<int>(i));
      m_controllers[i]->m_clock_ratio = m_clock_ratio;
    }

    // Setup channel mapper with controller info
    m_tx_bytes = m_controllers[0]->get_tx_bytes();
    m_channel_mapper->setup(static_cast<int>(m_controllers.size()), calc_log2(m_tx_bytes));

    m_stats.add("total_num_read_requests", s_num_read_requests);
    m_stats.add("total_num_write_requests", s_num_write_requests);
  };

  void setup(IFrontEnd* frontend, IMemorySystem* memory_system) override {
  }

  bool send(Request& req) override {
    // Validate request size: must be set and fit within one transaction.
    if (req.size_bytes <= 0 || req.size_bytes > m_tx_bytes) {
      throw std::runtime_error(fmt::format(
          "Request size_bytes must be set by the frontend (got {}, tx_bytes = {}).",
          req.size_bytes, m_tx_bytes));
    }

    // Channel mapper sets req.addr_vec[0] and req.intra_channel_addr.
    // Controller::send() handles address mapping internally.
    m_channel_mapper->apply(req);
    int channel_id = req.addr_vec[0];
    bool is_success = m_controllers[channel_id]->send(req);

    if (is_success) {
      switch (req.type_id) {
        case Request::Type::Read: {
          s_num_read_requests++;
          break;
        }
        case Request::Type::Write: {
          s_num_write_requests++;
          break;
        }
      }
    }
    return is_success;
  };

  void tick() override {
    for (auto controller : m_controllers) {
      controller->tick();
    }
  };

  void reset_stats() override {
    s_num_read_requests = 0;
    s_num_write_requests = 0;
  }

  int get_clock_ratio() override {
    return m_clock_ratio;
  }

  float get_tCK() override {
    if (!m_controllers.empty()) {
      return m_controllers[0]->get_tCK();
    }
    return -1.0f;
  }

  int get_tx_bytes() override {
    return m_tx_bytes;
  }

#if (USER_CODES == ENABLE)
  // Each controller owns one channel, so the system capacity is the sum over channels.
  size_t get_capacity() const override {
    size_t capacity = 0;
    for (auto controller : m_controllers) {
      capacity += controller->get_capacity();
    }
    return capacity;
  }

  int get_channel() const override {
    return static_cast<int>(m_controllers.size());
  }

  int get_channel_width() const override {
    return m_controllers.empty() ? 0 : m_controllers[0]->get_channel_width();
  }

  int get_rate() const override {
    return m_controllers.empty() ? 0 : m_controllers[0]->get_rate();
  }

  size_t get_queue_occupancy(Request& req) const override {
    // The channel mapper fills req.addr_vec[0] with the channel id.
    m_channel_mapper->apply(req);
    const int channel_id = req.addr_vec[0];
    return m_controllers[channel_id]->get_queue_occupancy(req.type_id);
  }

  size_t get_queue_size(Request& req) const override {
    m_channel_mapper->apply(req);
    const int channel_id = req.addr_vec[0];
    return m_controllers[channel_id]->get_queue_size(req.type_id);
  }
#endif /* USER_CODES */
};

}  // namespace Ramulator
