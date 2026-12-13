#include "Ramulator2/base/base.h"
#include "Ramulator2/controller/impl/hbm_controller_base.h"

namespace Ramulator {

class HBM12Controller final : public HBMControllerBase {
  RAMULATOR_REGISTER_IMPLEMENTATION_DERIVED(IController, HBM12Controller, HBMControllerBase, "HBM12")
};

}  // namespace Ramulator
