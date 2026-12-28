#!/bin/sh
set -eu
p=$(cd "$(dirname "$0")/.." && pwd)
tree=$(bash "$p/check-dt.sh" "$p/3a-usb-otg.dtso")
base=$p/out/check/ram.dtb
usb=$(fdtget "$tree" /__symbols__ usb_1)
test "$(fdtget "$base" "$usb" dr_mode)" = peripheral
if fdtget "$base" "$usb" usb-role-switch >/dev/null 2>&1; then exit 1; fi
test "$(fdtget "$tree" "$usb" dr_mode)" = otg
fdtget "$tree" "$usb" usb-role-switch >/dev/null
test "$(fdtget "$tree" "$usb" role-switch-default-mode)" = peripheral
test "$(fdtget "$tree" "$usb" maximum-speed)" = high-speed
test "$(fdtget "$tree" "$usb" phy-names)" = usb2-phy
test "$(fdtget "$tree" /pmic-glink/connector@0 data-role)" = dual
hs=$(fdtget "$tree" /__symbols__ usb_1_dwc3_hs)
port=$(fdtget "$tree" /__symbols__ pmic_glink_hs_in)
test "$(fdtget "$tree" "$hs" remote-endpoint)" = "$(fdtget "$tree" "$port" phandle)"
test "$(fdtget "$tree" "$port" remote-endpoint)" = "$(fdtget "$tree" "$hs" phandle)"
echo "USB2 role switch linked, default gadget preserved: $tree"
