#!/usr/bin/env bash
# Start an official FreeBSD image in QEMU and run a FreeBSD package and its
# contract tests there. Needs curl, xz, qemu, genisoimage and network access;
# the arm64 image also needs qemu-efi-aarch64 and runs without KVM (slow).
#
#   bash tools/check_freebsd_vm.sh RELEASE x86_64|arm64|x86 PAYLOAD WORK
#
# PAYLOAD is a folder with package/ (the unpacked download), tests/ (the test
# programs) and fixtures/. x86 runs in a FreeBSD/i386 folder of the amd64
# system, with FreeBSD's own i386 packages.
set -euo pipefail

release=${1:?FreeBSD release, for example 14.5}
arch=${2:?x86_64, arm64 or x86}
payload=${3:?Folder with package, tests and fixtures}
work=${4:?Work folder}
mirror=https://download.freebsd.org/releases
mkdir -p "$work"

case "$arch" in
    arm64) folder=aarch64; image=FreeBSD-$release-RELEASE-arm64-aarch64-BASIC-CLOUDINIT-ufs.qcow2 ;;
    *) folder=amd64; image=FreeBSD-$release-RELEASE-amd64-BASIC-CLOUDINIT-ufs.qcow2 ;;
esac
url=$mirror/VM-IMAGES/$release-RELEASE/$folder/Latest
curl -fsSL --retry 3 "$url/CHECKSUM.SHA256" -o "$work/CHECKSUM.SHA256"
curl -fsSL --retry 3 "$url/$image.xz" -o "$work/$image.xz"
digest=$(sed -n "s/^SHA256 ($image.xz) = //p" "$work/CHECKSUM.SHA256")
printf '%s  %s\n' "${digest:?No published checksum for $image.xz}" "$work/$image.xz" | sha256sum --check
xz -df "$work/$image.xz"
qemu-img resize -q "$work/$image" 14G

tar -C "$payload" -cf "$work/payload.tar" .
truncate -s %1M "$work/payload.tar"
mkdir -p "$work/seed"
printf 'instance-id: ffseraph\nlocal-hostname: ffseraph\n' > "$work/seed/meta-data"
sed -e "s/@ARCH@/$arch/" -e "s/@RELEASE@/$release/" > "$work/seed/user-data" <<'GUEST'
#!/bin/sh
# Runs as root at the end of the first boot.
exec > /dev/ttyu0 2>&1
trap 'echo "FFSERAPH-CHECK exit $?"; sync; shutdown -p now' EXIT
set -eu
export ASSUME_ALWAYS_YES=yes IGNORE_OSVERSION=yes
uname -a
for i in $(jot 30); do host download.freebsd.org > /dev/null 2>&1 && break; sleep 2; done
root=
if [ @ARCH@ = x86 ]; then
    root=/i386
    site=https://download.freebsd.org/releases/i386/@RELEASE@-RELEASE
    mkdir -p $root
    fetch -q -o /tmp/MANIFEST "$site/MANIFEST"
    fetch -q -o /tmp/base.txz "$site/base.txz"
    test "$(sha256 -q /tmp/base.txz)" = "$(awk '$1 == "base.txz" { print $2 }' /tmp/MANIFEST)"
    tar -xf /tmp/base.txz -C $root
    cp /etc/resolv.conf $root/etc/
    mount -t devfs devfs $root/dev
fi
in_root() { if [ -n "$root" ]; then chroot $root /usr/bin/env UNAME_m=i386 UNAME_p=i386 "$@"; else "$@"; fi; }
in_root pkg bootstrap -y > /dev/null
in_root pkg install -qy sdl2 sdl2_ttf curl > /tmp/pkg.log 2>&1 || { tail -20 /tmp/pkg.log; exit 1; }
in_root pkg query '%n %v %q' sdl2 sdl2_ttf
mkdir -p $root/ffseraph
tar -xf /dev/vtbd1 -C $root/ffseraph
cat > $root/ffseraph/check.sh <<'CHECK'
set -eu
cd /ffseraph
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
file package/FFSeraphGame
ldd package/FFSeraphGame | tee ldd.txt
! grep -q 'not found' ldd.txt
package/FFSeraphGame --version
package/FFSeraphGame --device-check device-check
mkdir -p scratch
tests/seraph_file_replace_tests scratch
tests/seraph_native_save_golden_tests fixtures/native_save_golden_v1.ffsave
tests/seraph_scene_fast_forward_tests
tests/seraph_release_update_tests
tests/seraph_menu_pages_tests | tail -2
tests/seraph_lan_save_tests fixtures/native_save_golden_v1.ffsave || {
    ifconfig; netstat -rn4; netstat -s -p udp
    ifconfig vtnet0 -txcsum -rxcsum; sleep 3
    echo "Again without checksum offload:"
    tests/seraph_lan_save_tests fixtures/native_save_golden_v1.ffsave || true
    netstat -s -p udp
    exit 1
}
# The updater replaces the running program and keeps the old one.
mkdir -p update
cp tests/seraph_update_install_tests update/FFSeraphGame
(cd update && ./FFSeraphGame)
test "$(sha256 -q update/FFSeraphGame.previous)" = "$(sha256 -q tests/seraph_update_install_tests)"
# Without game data the start script says so and stops.
if package/FFSeraph.sh 2> message.txt; then exit 1; fi
grep -q 'no game data' message.txt
echo "FFSERAPH-CHECK passed on $(uname -r) @ARCH@"
CHECK
in_root sh /ffseraph/check.sh
GUEST
genisoimage -quiet -volid cidata -joliet -rock -o "$work/seed.iso" "$work/seed/user-data" "$work/seed/meta-data"

common=(-smp 4 -m 4096 -display none -monitor none -serial stdio -no-reboot
    -drive "file=$work/$image,if=virtio,format=qcow2"
    -drive "file=$work/payload.tar,if=virtio,format=raw,readonly=on"
    -drive "file=$work/seed.iso,if=virtio,format=raw,readonly=on"
    -netdev user,id=net -device virtio-net-pci,netdev=net)
if [[ "$arch" == arm64 ]]; then
    machine=(qemu-system-aarch64 -M virt -cpu cortex-a57 -accel tcg,thread=multi
        -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd)
else
    machine=(qemu-system-x86_64)
    if [[ -w /dev/kvm ]]; then machine+=(-accel kvm -cpu host); fi
fi
timeout "${CHECK_TIMEOUT:-2400}" "${machine[@]}" "${common[@]}" < /dev/null | tee "$work/console.log" || true
grep -q 'FFSERAPH-CHECK passed' "$work/console.log"
grep -q 'FFSERAPH-CHECK exit 0' "$work/console.log"
