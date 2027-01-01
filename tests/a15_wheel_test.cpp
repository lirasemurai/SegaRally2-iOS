#include "../src/video/r3d_dust.h"
#include <cassert>
#include <cstdio>

int main() {
    R3DVertex q[4]{};
    q[0].flags = R3D_TEXTURED | R3D_FIXED_SHADE | R3D_TEX_ALPHA;
    q[2].uv[1] = q[3].uv[1] = 1.f;
    assert(r3d_wheel_effect(123, q, 4));
    assert(r3d_wheel_effect(123, q, 3));
    assert(!r3d_wheel_effect(0x100000, q, 4));
    q[2].uv[1] = .45f;
    assert(!r3d_wheel_effect(123, q, 4));
    q[2].uv[1] = q[3].uv[1] = 0.f;
    assert(!r3d_wheel_effect(123, q, 4));
    q[2].uv[1] = q[3].uv[1] = 1.f;
    q[0].flags |= R3D_SPECULAR;
    assert(!r3d_wheel_effect(123, q, 4));
    q[0].flags = R3D_TEXTURED | R3D_LUMINOUS | R3D_ALPHA_TEST;
    assert(r3d_wheel_effect(0x7143f7, q, 4));
    assert(!r3d_wheel_effect(0x7143f7, q, 3));
    assert(!r3d_wheel_effect(0x714550, q, 4));
    q[0].flags |= R3D_TEX_ALPHA;
    assert(!r3d_wheel_effect(0x7143f7, q, 4));
    puts("A15 wheel effect selection passed");
}
