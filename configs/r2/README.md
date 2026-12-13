# Ramulator 2.1 configurations

Machine-generated DRAM configurations for the `RAMULATOR2` build, together with the
generator that writes them. `generate_configs.py` produces every `*.yaml` in this
directory, and each generated file carries a `DO NOT EDIT BY HAND` header. Change the
generator, not the YAML.

Ramulator 2.1 resolves no organisation or timing presets in C++:
`Config::parse_config_file()` loads only fully-expanded YAML. The expanded files are
committed, so neither the build nor the end-to-end test suite needs Python.

## Which file to pass

The configuration arguments come before the trace. How many you pass depends on
`MEMORY_USE_HYBRID` in `include/ProjectConfiguration.h`:

```sh
# MEMORY_USE_HYBRID=DISABLE — one configuration
./bin/champsim_plus_ramulator --warmup-instructions 1000000 --simulation-instructions 10000000 \
  configs/r2/DDR4.yaml path/to/trace.champsimtrace.xz

# MEMORY_USE_HYBRID=ENABLE — two configurations, fast tier first
./bin/champsim_plus_ramulator --warmup-instructions 1000000 --simulation-instructions 10000000 \
  configs/r2/HBM.yaml configs/r2/DDR4.yaml path/to/trace.champsimtrace.xz
```

The `RAMULATOR2` path ignores `--stats`. With `PRINT_STATISTICS_INTO_FILE` enabled it
writes a `.statistics` file named after the trace.

## Available standards

| File | Organisation | Timing | Capacity | Data rate | Channel width | Transaction | Per 64 B line | Controller | Refresh |
|---|---|---|---|---|---|---|---|---|---|
| `DDR3.yaml` | `DDR3_4Gb_x8` | `DDR3_1600K` | 4 GiB | 1600 | 64 bit | 64 B | 1 | `GenericDDR` | `AllBank` |
| `DDR4.yaml` | `DDR4_4Gb_x8` | `DDR4_2400R` | 4 GiB | 2400 | 64 bit | 64 B | 1 | `GenericDDR` | `AllBank` |
| `DDR5.yaml` | `DDR5_16Gb_x8` | `DDR5_3200AN` | 8 GiB | 3200 | 32 bit | 64 B | 1 | `GenericDDR` | `AllBank` |
| `HBM.yaml` | `HBM1_4Gb` | `HBM1_2Gbps` | 512 MiB | 2000 | 128 bit | 32 B | 2 | `HBM12` | `AllBank` |
| `HBM2.yaml` | `HBM2_4Gb` | `HBM2_2000Mbps` | 1 GiB | 2000 | 64 bit | 32 B | 2 | `HBM12` | `AllBank` |
| `HBM3.yaml` | `HBM3_4Gb` | `HBM3_6400Mbps` | 512 MiB | 6400 | 32 bit | 32 B | 2 | `HBM34` | `HBM34PerBankRefresh` |
| `GDDR6.yaml` | `GDDR6_16Gb_x16` | `GDDR6_14000_1250mV_quad` | 1 GiB | 14000 | 16 bit | 32 B | 2 | `GenericDDR` | `AllBank` |
| `LPDDR5.yaml` | `LPDDR5_8Gb_x16` | `LPDDR5_6400` | 1 GiB | 6400 | 16 bit | 32 B | 2 | `LPDDR5` | `AllBank` |

Capacity is the product of `org.count` multiplied by `channel_width / 8`. The data rate
is the first entry of the `timing` list. The transaction size is
`internal_prefetch_size * channel_width / 8`, unless the standard sets
`data_payload_bytes` — see `get_tx_bytes()` in `include/Ramulator2/dram/dram_spec.h`.
None of the eight standards above sets that override.

Every run prints the resulting capacity and data rate in its startup banner, so the
part a configuration models is always visible.

## Shared component choices

All eight configurations model **one channel** and **one rank**, and share these
components:

| Component | Choice |
|---|---|
| Scheduler | `FRFCFS` |
| Row policy | `ClosedCAP`, cap 4 |
| Address mapper | `RoBaRaCoCh` |
| Channel mapper | `CacheLineInterleave` |

Every `frontend` and `memory_system` block also carries a `clock_ratio`, because
Ramulator 2.1 marks that parameter required. The ChampSim path never reads it:
`MEMORY_CONTROLLER` paces the memory system from its own `io_freq_scale` in
`source/ChampSim/ramulator2_dram_controller.cc`.

## Regenerating

You need a Ramulator 2.1 checkout, for the Python DSL in its `python/` directory. The
generator looks for `../ramulator2/python`; set `RAMULATOR2_PYTHON` to use another
checkout. Run it from the `ChampSim-Ramulator/` directory:

```sh
python3 configs/r2/generate_configs.py                                               # default location
RAMULATOR2_PYTHON=/path/to/ramulator2/python python3 configs/r2/generate_configs.py  # another checkout
```

It rewrites all eight files and prints one line per file. Re-run it only after you
change a preset or a component choice here, or after you take a newer Ramulator 2.1
revision. With nothing changed locally, a re-run must leave the files byte-identical:

```sh
git diff --exit-code -- configs/r2/*.yaml
```

## Choosing other components

The names below are the ones you write in `generate_configs.py`, which are the Python
DSL class names. The `impl` string in the generated YAML is usually the same word, but
not always: `FRFCFSRowHit` becomes `FRFCFS-RowHit` in the YAML and in the C++
registration. Grep for the YAML spelling when you look for the implementation.

| Component | Name in the generator | Implementation directory |
|---|---|---|
| Scheduler | `FRFCFS`, `FRFCFSRowHit` | `source/Ramulator2/controller/scheduler/impl/` |
| Row policy | `Open`, `ClosedCAP` | `source/Ramulator2/controller/rowpolicy/impl/` |
| Refresh manager | `AllBank`, `PerBank`, `NoRefresh`, `HBM34PerBankRefresh` | `source/Ramulator2/controller/refresh/impl/` |
| Address mapper | `RoBaRaCoCh`, `ChRaBaRoCo`, `MOP4CLXOR`, `RITAddrMapper`, `PassThroughAddrMapper` | `source/Ramulator2/controller/addr_mapper/impl/` |
| Channel mapper | `CacheLineInterleave`, `Gem5PortInterleave`, `PassThroughChannelMapper` | `source/Ramulator2/memory_system/channel_mapper/impl/` |

`RITAddrMapper` registers itself in its header,
`include/Ramulator2/controller/addr_mapper/impl/rit_addr_mapper.h`, not in its `.cpp`.

The controller is specific to the standard. The eight configurations above use
`GenericDDR`, `HBM12`, `HBM34` and `LPDDR5`. `source/Ramulator2/controller/impl/` also
registers `BlockHammer`, `GDDR7`, `LPDDR6` and `PRAC`, which no configuration here
uses.

## Adding a standard

1. Add one entry to the `CONFIGS` dictionary in `generate_configs.py`. Give
   `standard`, `org_preset`, `timing_preset` and `controller`. Add `overrides` to force
   part of the organisation (the DDR and LPDDR entries set `rank=1`), and
   `refresh_manager` if `AllBank` is wrong for the part. The preset names must exist in
   the Ramulator 2.1 checkout you generate from.
2. Re-run the generator.
3. Run the simulator once with the new file, and read the capacity and the data rate
   from the startup banner.
4. Add a row to the table above. Take the transaction size from the standard's
   implementation in `source/Ramulator2/dram/impl/`.

## Comparability with Ramulator 2.0

Two differences matter when you compare results with the earlier Ramulator 2.0 fork.

**HBM3 and GDDR6 model much faster parts.** Upstream deleted the `HBM3_2Gbps` timing
preset and the `GDDR6_2000_*` speed bins, leaving only `HBM3_6400Mbps` and
`GDDR6_14000_1250mV_quad`. These two configurations are **not** comparable with earlier
runs.

**Every 32 B standard now issues two transactions per cache line.** Ramulator 2.1
rejects a request larger than the DRAM transaction size, so
`MEMORY_CONTROLLER::send_line()` in `source/ChampSim/ramulator2_dram_controller.cc`
splits a 64 B line into `ceil(BLOCK_SIZE / tx_bytes)` transactions and answers ChampSim
on the last completion. HBM, HBM2, HBM3, GDDR6 and LPDDR5 therefore report about twice
the DRAM occupancy that 2.0 reported. That is a correction: 2.0 modelled a 64 B line as
a single 32 B transaction, and so understated how long those devices were busy. DDR3,
DDR4 and DDR5 move a line in one transaction and reproduce the 2.0 numbers exactly.
