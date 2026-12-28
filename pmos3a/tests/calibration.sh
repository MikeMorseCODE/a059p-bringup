#!/bin/sh
# Run the exact validator in the kernel patch against synthetic APM parameter lists.
set -eu
p=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
{
cat <<'C'
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
typedef uint8_t u8;
struct apm_module_param_data {
    uint32_t module_instance_id, param_id, param_size, error_code;
} __attribute__((packed));
#define ALIGN(x,n) (((x) + (n) - 1) & ~((size_t)(n) - 1))
C
sed -n '/^+static bool audioreach_valid_params/,/^+}/s/^+//p' "$p"/kernel/0003-*.patch
cat <<'C'
int main(void) {
    uint32_t data[] = {0,1,4,0,1,0, 0,2,8,0,1,2};
    const u8 *p = (const u8 *)data;
    assert(audioreach_valid_params(p, sizeof(data)));
    assert(audioreach_valid_params(p, 24));
    assert(!audioreach_valid_params(p, 0));
    assert(!audioreach_valid_params(p, 20));
    assert(!audioreach_valid_params(p, 25));
    assert(!audioreach_valid_params(p, 47));
    data[8] = UINT32_MAX;
    assert(!audioreach_valid_params(p, sizeof(data)));
    data[8] = 0;
    assert(!audioreach_valid_params(p, sizeof(data)));
    data[3] = 1;
    assert(!audioreach_valid_params(p, 24));
}
C
} > "$tmp/test.c"
cc -Wall -Werror "$tmp/test.c" -o "$tmp/test"
"$tmp/test"
echo 'calibration validator passed'
