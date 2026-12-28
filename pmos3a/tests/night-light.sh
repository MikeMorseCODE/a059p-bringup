#!/bin/sh
# Exercise the patched 7.2 C function. No kernel builds or display access.
set -eu
p=$(cd "$(dirname "$0")/.." && pwd)
f=drivers/gpu/drm/msm/disp/dpu1/dpu_crtc.c
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/$(dirname "$f")"
cp "${1:?pass a pristine milos-7.2.y source root}/$f" "$tmp/$f"
cd "$tmp"
git apply "$p"/kernel/0002-*.patch
{
cat <<'C'
#include <assert.h>
#include <string.h>
#include <stdint.h>
#define PGC_TBL_LEN 512
typedef uint32_t u32;
static int asteroids;
static int of_machine_is_compatible(const char *id) {
    return asteroids && !strcmp(id, "nothing,asteroids");
}
struct drm_color_lut { uint16_t red, green, blue, reserved; };
struct blob { void *data; };
struct drm_crtc_state { struct blob *gamma_lut; };
struct dpu_hw_gc_lut { uint64_t flags; u32 c0[512], c1[512], c2[512]; };
static u32 drm_color_lut_extract(uint16_t x, int bits) {
    assert(bits == 10);
    return x >> 6;
}
C
sed -n '/^static void _dpu_crtc_get_gc_lut(/,/^}/p' "$f"
cat <<'C'
int main(void) {
    struct drm_color_lut in[1024];
    struct blob blob = {in};
    struct drm_crtc_state state = {&blob};
    for (int i = 0; i < 1024; i++)
        in[i] = (struct drm_color_lut){i << 6, (i/2) << 6, (i/4) << 6, 0};
    for (asteroids = 0; asteroids <= 1; asteroids++) {
        struct dpu_hw_gc_lut out = {.flags = 1};
        _dpu_crtc_get_gc_lut(&state, &out);
        assert(!out.flags);
        for (u32 i = 0; i < 512; i++) {
            u32 r = 2*i | ((2*i+1) << 16);
            u32 g = i | (i << 16);
            u32 b = i/2 | ((i/2) << 16);
            assert(out.c0[i] == (asteroids ? r : g));
            assert(out.c1[i] == (asteroids ? g : b));
            assert(out.c2[i] == (asteroids ? b : r));
        }
    }
}
C
} > test.c
cc -Wall -Werror test.c -o test
./test
echo 'Night light: 1024 entries for RGB and GBR passed'
