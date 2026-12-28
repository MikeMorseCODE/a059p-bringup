# Memory map reconciliation

Status: **runtime map captured and the 30 MiB claim resolved.** See
[`evidence/memory-runtime-2026-12-27.txt`](evidence/memory-runtime-2026-12-27.txt)
for the raw copy.

## What was measured

The device is a 12 GB `ProEEA` SKU (`ro.boot.ddr_size=12288`, `ro.boot.pbid=Pro`).
Stock reports 12 GiB of physical RAM as 2 GiB below 4 GiB plus 10 GiB at
`0x880000000`, with approximately 600.08 MiB reserved inside those spans and
approximately 11.41 GiB in the recorded free-memory ranges.

The candidate map in `codex-audit-20261004` has the same 13 banks and differs in
exactly one place: it starts the third bank at `0x82320000` (1.5 MiB) instead of
the runtime `0x81f20000` (5.5 MiB). The 4 MiB difference is the ramoops region.
Both end at `0x824a0000`. There is **no 30 MiB difference**; that figure is stale.

## What the gaps are

The map is a filtered free-memory map, not a raw physical map. Every gap matches
a stock reserved-memory node or firmware carveout. A reserved carveout is not
lost RAM, and an absent bank does not mean the bank should be added back without
a matching reservation.

## The real problem: the static reserved list is incomplete

The mainline `sm7635.dtsi`/`milos.dtsi` reserved-memory list does not contain the
stock `oem_vm`, `trust_ui_vm`, `adsp_heap`, `qseecom`, secure CDSP, non-secure
display, debug kinfo, mem dump, or demura regions. A private `/memory` that
leaves those ranges free will let Linux allocate over firmware-owned memory.

So there are two coherent configurations, and they must not be mixed:

1. **Firmware FDT (recommended).** Let the bootloader supply `/memory` and all
   reservations; carry only board device nodes.
2. **Private DTB.** Use the runtime map verbatim *and* reproduce every stock
   reservation. Half a map with a short reserved list is worse than either.

## DTC duplicate unit-address warning

`/memory@80000000` and `/soc@0` both use `@80000000`; they are different nodes
under different parents, so the warning is cosmetic. Do not rename `/memory`
without checking the bootloader fixup and `chosen` references.

## Validation on a boot

At the debug shell, compare the kernel's view with the stock capture:

```sh
cat /proc/iomem | grep 'System RAM'
cat /proc/meminfo | grep MemTotal
```

Compare the System RAM ranges and reserved gaps with the stock capture.
Treat `MemTotal` as a separate kernel accounting value; do not use the
previously transcribed 58,505,560 kB figure, which is impossible for a 12 GiB
device and has been withdrawn pending recapture.
