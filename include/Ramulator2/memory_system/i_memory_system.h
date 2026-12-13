#ifndef RAMULATOR_MEMORY_SYSTEM_I_MEMORY_SYSTEM_H
#define RAMULATOR_MEMORY_SYSTEM_I_MEMORY_SYSTEM_H

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "Ramulator2/base/base.h"
#include "Ramulator2/frontend/i_frontend.h"

#include "ProjectConfiguration.h" // User file

namespace Ramulator {

class IMemorySystem : public TopLevel<IMemorySystem> {
  RAMULATOR_REGISTER_INTERFACE(IMemorySystem, "memory_system")

  friend class Factory;

 protected:
  IFrontEnd* m_frontend;

 public:
  // Calls setup() on m_impl first, then on all gathered child components.
  // Important: setup() implementations must NOT recursively call children's setup().
  virtual void connect_frontend(IFrontEnd* frontend) {
    m_frontend = frontend;
    m_impl->setup(frontend, this);
    for (auto component : m_components) {
      component->setup(frontend, this);
    }
  };

  void finalize() {
    m_impl->finalize();
    for (auto component : m_components) {
      component->finalize();
    }
  }

  void update_stats_recursive() {
    m_impl->update_stats();
    for (auto component : m_components) {
      component->update_stats();
    }
  }

  void reset_stats_recursive() {
    m_impl->reset_stats();
    for (auto component : m_components) {
      component->reset_stats();
    }
  }
  void print_stats(std::ostream& os) { m_impl->print_stats(os); }
  ConfigNode collect_stats() const { return m_impl->collect_stats(); }

  virtual bool send(Request& req) = 0;
  virtual void tick() = 0;

  // Returns the clock ratio for the memory system (forwarded from controllers).
  virtual int get_clock_ratio() = 0;

  virtual float get_tCK() {
    return -1.0f;
  };

  // Returns the number of bytes per DRAM transaction (channel_width * internal_prefetch / 8).
  virtual int get_tx_bytes() = 0;

#if (USER_CODES == ENABLE)
  /**
   * @brief  Get the size of the physical space of the memory system
   * @return Size of the physical space [Byte]
   */
  virtual size_t get_capacity() const { return 0; };

  /** @brief Get the number of channels */
  virtual int get_channel() const { return 0; };

  /** @brief Get the channel data bus width [bit] */
  virtual int get_channel_width() const { return 0; };

  /** @brief Get the data rate [MT/s] */
  virtual int get_rate() const { return 0; };

  /**
   * @brief     Get the number of current members of the related queue
   * @param[in] req The memory request
   * @return    Number of the queue's current members
   */
  virtual size_t get_queue_occupancy(Request& req) const { return 0; };

  /**
   * @brief     Get the capacity of the related queue
   * @param[in] req The memory request
   * @return    Capacity
   */
  virtual size_t get_queue_size(Request& req) const { return 0; };
#endif /* USER_CODES */
};

}  // namespace Ramulator

#endif  // RAMULATOR_MEMORY_SYSTEM_I_MEMORY_SYSTEM_H
