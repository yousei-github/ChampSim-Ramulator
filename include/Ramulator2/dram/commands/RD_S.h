#ifndef RAMULATOR_DRAM_COMMANDS_RD_S_H
#define RAMULATOR_DRAM_COMMANDS_RD_S_H

#include "Ramulator2/dram/commands/RD.h"

namespace Ramulator::Cmd {

template <class T>
struct RD_S : RD<T> {};

}  // namespace Ramulator::Cmd

#endif  // RAMULATOR_DRAM_COMMANDS_RD_S_H
