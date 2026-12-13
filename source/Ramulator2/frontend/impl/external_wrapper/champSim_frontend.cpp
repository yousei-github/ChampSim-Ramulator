#include "ProjectConfiguration.h" // User file

#if (USER_CODES == ENABLE)

#include "ChampSim/champsim_constants.h"
#include "Ramulator2/base/param.h"
#include "Ramulator2/frontend/i_frontend.h"

namespace Ramulator
{

/**
 * @brief Frontend stub that lets ChampSim drive Ramulator 2.1 directly.
 *
 * ChampSim owns the clock and pushes requests straight into IMemorySystem::send()
 * from MEMORY_CONTROLLER::operate(), so this frontend never ticks and never
 * generates traffic of its own. It exists because IMemorySystem::connect_frontend()
 * needs a peer, and because ControllerBase::setup_base() sizes its per-core
 * statistics vectors from get_num_cores() and then indexes them by Request::source_id
 * (which ChampSim sets to the CPU id) -- so reporting the real core count is required,
 * not cosmetic.
 */
class CHAMPSIM : public IFrontEnd, public Implementation
{
    RAMULATOR_REGISTER_IMPLEMENTATION(IFrontEnd, CHAMPSIM, "ChampSim")

public:
    void init() override
    {
        // Unused on the ChampSim path (ChampSim paces the memory system itself from
        // MEMORY_CONTROLLER::io_freq_scale), but Ramulator 2.1 makes clock_ratio a
        // required parameter of every frontend, so it must be present in the config.
        RAMULATOR_PARSE_PARAM(m_clock_ratio, unsigned int, "clock_ratio").required();
    }

    int get_num_cores() override { return static_cast<int>(NUM_CPUS); }

    void tick() override {}

    bool is_finished() override { return true; }

    bool receive_external_requests(int req_type_id, Addr_t addr, int source_id, int ingress_id,
        std::function<void(Request&)> callback, int size_bytes) override
    {
        // Unused: ChampSim calls IMemorySystem::send() directly rather than routing
        // requests through the frontend.
        return true;
    }
};

} // namespace Ramulator

#endif /* USER_CODES */
