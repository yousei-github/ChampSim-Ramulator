#ifndef RAMULATOR_CONTROLLER_I_CONTROLLER_H
#define RAMULATOR_CONTROLLER_I_CONTROLLER_H

#include <list>

#include "Ramulator2/base/base.h"

#include "ProjectConfiguration.h" // User file

namespace Ramulator {

class IController {
  RAMULATOR_REGISTER_INTERFACE(IController, "controller");

 public:
  int m_channel_id = -1;
  Clk_t m_clk = 0;
  unsigned int m_clock_ratio = 1;

  void print_stats(std::ostream& os) { m_impl->print_stats(os); }
  ConfigNode collect_stats() const { return m_impl->collect_stats(); }

  virtual void set_channel_id(int channel_id) {
    m_channel_id = channel_id;
  }

  virtual bool send(Request& req) = 0;
  virtual bool priority_send(Request& req) = 0;
  virtual void tick() = 0;

  virtual int get_tx_bytes() const = 0;
  virtual int get_num_levels() const = 0;
  virtual float get_tCK() const = 0;

#if (USER_CODES == ENABLE)
  /**
   * @brief     Get the number of current members of the related queue
   * @param[in] type The request type (Request::Type::Read or ::Write)
   * @return    Number of current members
   */
  virtual size_t get_queue_occupancy(const int type) const { return 0; };

  /**
   * @brief     Get the capacity of the related queue
   * @param[in] type The request type (Request::Type::Read or ::Write)
   * @return    Capacity
   */
  virtual size_t get_queue_size(const int type) const { return 0; };

  /**
   * @brief  Get the size of the physical space this controller's channel covers
   * @return Size of the physical space [Byte]
   */
  virtual size_t get_capacity() const { return 0; };

  /** @brief Get the channel data bus width [bit] */
  virtual int get_channel_width() const { return 0; };

  /** @brief Get the data rate [MT/s] */
  virtual int get_rate() const { return 0; };
#endif /* USER_CODES */
};

struct ReqBuffer {
  std::list<Request> buffer;
  size_t max_size;

  explicit ReqBuffer(size_t max_size = 32) : max_size(max_size) {
  }

  using iterator = std::list<Request>::iterator;
  iterator begin() {
    return buffer.begin();
  }
  iterator end() {
    return buffer.end();
  }

  size_t size() const {
    return buffer.size();
  }

  bool enqueue(const Request& request) {
    if (buffer.size() < max_size) {
      buffer.push_back(request);
      return true;
    }
    return false;
  }

  bool enqueue(Request&& request) {
    if (buffer.size() < max_size) {
      buffer.push_back(std::move(request));
      return true;
    }
    return false;
  }

  void remove(iterator it) {
    buffer.erase(it);
  }
};

}  // namespace Ramulator

#endif  // RAMULATOR_CONTROLLER_I_CONTROLLER_H
