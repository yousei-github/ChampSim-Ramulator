#!/usr/bin/env python3
"""Generate the Ramulator 2.1 YAML configurations consumed by ChampSim-Ramulator.

Ramulator 2.1 no longer resolves organisation/timing presets in C++: configs are
authored with the Python DSL that ships with Ramulator and exported fully expanded,
and Config::parse_config_file() then loads that machine-generated YAML verbatim.

The generated .yaml files are checked in, so neither the build nor the end-to-end
test suite needs Python. Re-run this script only when a preset or component choice
changes here, or after picking up a new Ramulator 2.1 revision.

Usage (from the ChampSim-Ramulator/ directory):

    python3 configs/r2/generate_configs.py

The Ramulator Python package is looked up in ../ramulator2/python by default;
override with RAMULATOR2_PYTHON=/path/to/ramulator2/python.
"""

import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_RAMULATOR_PYTHON = HERE.parent.parent.parent / "ramulator2" / "python"

ramulator_python = Path(os.environ.get("RAMULATOR2_PYTHON", DEFAULT_RAMULATOR_PYTHON))
if not (ramulator_python / "ramulator").is_dir():
    sys.exit(
        f"error: Ramulator 2.1 Python package not found at {ramulator_python}\n"
        f"       set RAMULATOR2_PYTHON to the 'python' directory of a Ramulator 2.1 checkout"
    )
sys.path.insert(0, str(ramulator_python))

import ramulator  # noqa: E402
from ramulator.export import dict_to_yaml  # noqa: E402

# ChampSim paces the memory system itself from MEMORY_CONTROLLER::io_freq_scale, so
# these ratios are never read on the ChampSim path. Ramulator 2.1 nevertheless makes
# clock_ratio a required parameter of every frontend and memory system, so both must
# carry a value. The numbers below match what the Ramulator 2.0 configs declared.
FRONTEND_CLOCK_RATIO = 8
MEMORY_CLOCK_RATIO = 3

# One entry per generated configs/r2/<name>.yaml. The organisation and timing presets
# are carried over unchanged from the Ramulator 2.0 configs so that results stay
# comparable across the 2.0 -> 2.1 upgrade.
CONFIGS = {
    "DDR3": dict(
        standard=ramulator.dram.DDR3,
        org_preset="DDR3_4Gb_x8",
        timing_preset="DDR3_1600K",
        overrides=dict(rank=1),
        controller=ramulator.controller.GenericDDR,
    ),
    "DDR4": dict(
        standard=ramulator.dram.DDR4,
        org_preset="DDR4_4Gb_x8",
        timing_preset="DDR4_2400R",
        overrides=dict(rank=1),
        controller=ramulator.controller.GenericDDR,
    ),
    "DDR5": dict(
        standard=ramulator.dram.DDR5,
        org_preset="DDR5_16Gb_x8",
        timing_preset="DDR5_3200AN",
        overrides=dict(rank=1),
        controller=ramulator.controller.GenericDDR,
    ),
    "HBM": dict(
        standard=ramulator.dram.HBM1,
        org_preset="HBM1_4Gb",
        timing_preset="HBM1_2Gbps",
        controller=ramulator.controller.HBM12,
    ),
    "HBM2": dict(
        standard=ramulator.dram.HBM2,
        org_preset="HBM2_4Gb",
        timing_preset="HBM2_2000Mbps",
        controller=ramulator.controller.HBM12,
    ),
    "HBM3": dict(
        standard=ramulator.dram.HBM3,
        org_preset="HBM3_4Gb",
        timing_preset="HBM3_6400Mbps",
        controller=ramulator.controller.HBM34,
        refresh_manager=lambda: ramulator.refresh_manager.HBM34PerBankRefresh(),
    ),
    "GDDR6": dict(
        standard=ramulator.dram.GDDR6,
        org_preset="GDDR6_16Gb_x16",
        timing_preset="GDDR6_14000_1250mV_quad",
        controller=ramulator.controller.GenericDDR,
    ),
    "LPDDR5": dict(
        standard=ramulator.dram.LPDDR5,
        org_preset="LPDDR5_8Gb_x16",
        timing_preset="LPDDR5_6400",
        overrides=dict(rank=1),
        controller=ramulator.controller.LPDDR5,
    ),
}


def build(name, spec):
    dram = spec["standard"](
        org_preset=spec["org_preset"],
        timing_preset=spec["timing_preset"],
        **spec.get("overrides", {}),
    )
    # Options: ['AllBank', 'HBM34PerBankRefresh', 'NoRefresh', 'PerBank'] from source/Ramulator2/controller/refresh/impl/
    make_refresh = spec.get("refresh_manager", ramulator.refresh_manager.AllBank)
    controller = spec["controller"](
        dram=dram,
        # Options: ['FRFCFS', 'FRFCFSRowHit'] from source/Ramulator2/controller/scheduler/impl/
        scheduler=ramulator.scheduler.FRFCFS(),
        refresh_manager=make_refresh(),
        # Options: ['ClosedCAP', 'Open'] from source/Ramulator2/controller/rowpolicy/impl/
        row_policy=ramulator.row_policy.ClosedCAP(cap=4),
        # Options: ['ChRaBaRoCo', 'MOP4CLXOR', 'PassThroughAddrMapper', 'RITAddrMapper', 'RoBaRaCoCh'] from source/Ramulator2/controller/addr_mapper/impl/
        addr_mapper=ramulator.addr_mapper.RoBaRaCoCh(),
    )
    memory_system = ramulator.memory_system.GenericDRAM(
        clock_ratio=MEMORY_CLOCK_RATIO,
        controllers=[controller],
        # Options: ['CacheLineInterleave', 'Gem5PortInterleave', 'PassThroughChannelMapper'] from source/Ramulator2/memory_system/channel_mapper/impl/
        channel_mapper=ramulator.channel_mapper.CacheLineInterleave(),
    )

    # ChampSim drives IMemorySystem::send() directly rather than routing requests
    # through a frontend, so it registers its own no-op "ChampSim" frontend (see
    # source/Ramulator2/frontend/impl/external_wrapper/champSim_frontend.cpp). That
    # implementation is local to this repository and therefore absent from Ramulator's
    # Python DSL, so the config is built with the upstream External frontend -- which
    # takes the identical single clock_ratio parameter -- and the impl name swapped here.
    frontend = ramulator.frontend.External(clock_ratio=FRONTEND_CLOCK_RATIO).to_config()
    frontend["impl"] = "ChampSim"

    return {"frontend": frontend, "memory_system": memory_system.to_config()}


def main():
    for name, spec in CONFIGS.items():
        config = build(name, spec)
        header = (
            f"# Ramulator 2.1 {name} configuration for ChampSim-Ramulator.\n"
            f"#\n"
            f"# AUTO-GENERATED by configs/r2/generate_configs.py -- DO NOT EDIT BY HAND.\n"
            f"# Organisation preset: {spec['org_preset']}   Timing preset: {spec['timing_preset']}\n"
        )
        out = HERE / f"{name}.yaml"
        out.write_text(header + dict_to_yaml(config))
        print(f"wrote {out.relative_to(HERE.parent.parent)}")


if __name__ == "__main__":
    main()
