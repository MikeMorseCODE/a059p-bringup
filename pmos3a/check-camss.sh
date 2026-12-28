#!/bin/bash
# Offline port of the disabled Milos CAMSS resource node onto the 7.2 RAM DT.
set -eu
p=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
rev=9a87e74770713cc3b4115f1fd027e5e930d0f7e0
src=$work/milos.dtsi
if [ "$#" -eq 1 ]; then
    cp "$1" "$src"
else
    curl -fsSL "https://raw.githubusercontent.com/milos-mainline/linux/$rev/arch/arm64/boot/dts/qcom/milos.dtsi" -o "$src"
fi
echo "e6e7509e30239337644ff44ae0943b530801d0342057ccd79ff7ba3808e229be  $src" | sha256sum -c - >&2
{
    head -n 1 "$src"
    cat <<'DTS'
/dts-v1/;
/plugin/;
#include <dt-bindings/clock/qcom,milos-camcc.h>
#include <dt-bindings/interconnect/qcom,icc.h>
#include <dt-bindings/interconnect/qcom,milos-rpmh.h>
#include <dt-bindings/interrupt-controller/arm-gic.h>
&{/soc@0} {
    #address-cells = <2>;
    #size-cells = <2>;
DTS
    sed -n '/camss: camss@ac13000 {/,/^\t\t};$/p' "$src"
    echo '};'
} > "$work/3a-camss.dtso"
tree=$(bash "$p/check-dt.sh" "$work/3a-camss.dtso")
node=$(fdtget "$tree" /__symbols__ camss)
test "$(fdtget "$tree" "$node" status)" = disabled
test "$(fdtget "$tree" "$node" compatible)" = qcom,milos-camss
python3 - "$tree" "$node" <<'PY'
import subprocess, sys
def get(prop, fmt="s"):
    return subprocess.check_output(["fdtget", "-t", fmt, *sys.argv[1:], prop], text=True).split()
names = get("reg-names")
cells = [int(c, 16) for c in get("reg", "x")]
if len(cells) != len(names) * 4 or len(get("interrupts", "x")) != 4 * len(get("interrupt-names")):
    raise SystemExit("bad resource table")
base = dict(zip(names, cells[1::4]))
for i in range(3):
    delta = base[f"vfe{i}"] - base[f"csid{i}"]
    if delta != 0x1800:
        raise SystemExit("TFE layout mismatch")
    print(f"CSID{i} {base[f'csid{i}']:#x} -> VFE{i} {base[f'vfe{i}']:#x}")
for i in range(4):
    if f"csiphy{i}" not in base:
        raise SystemExit("missing CSI PHY")
print("CAMSS resources linked. Sensor ports remain unconnected.")
PY
