"""Compare the A15 and scalar Real3D texture paths on an EGL host with moderngl."""
from pathlib import Path
from random import Random
import moderngl as gl

shaders = Path(__file__).resolve().parents[1] / 'src/video/shaders'
ctx = gl.create_standalone_context(require=430, backend='egl')
ram = ctx.texture((2048, 2048), 1, Random(42).randbytes(2048 * 2048 * 2), dtype='u2')
ram.filter = gl.NEAREST, gl.NEAREST
ram.repeat_x = ram.repeat_y = False
ram.use(0)
size = (80, 64)
output = ctx.framebuffer([ctx.texture(size, 4, dtype='f4')])
output.use()
vertex = """#version 430
void main() {
    gl_Position = vec4(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1., 0., 1.);
}
"""
fragment = """
uniform usampler2D texture_ram;
uniform uint flags, fmt;
uniform int level;
uniform ivec2 base;
out vec4 result;
""" + (shaders / 'r3d_texture.glsl').read_text() + (shaders / 'r3d_bilinear.glsl').read_text() + """
void main() {
    // Negative repeats, texel centers, both sides of texture and RAM page seams.
    vec2 st = (gl_FragCoord.xy - 40.5) * vec2(1.25, 2.75) * float(1 << level);
    result = bilinear(base, ivec2(64, 32), st, level, fmt);
}
"""
paths = []
for define in ('', '#define SR2_GATHER_RAM\n'):
    program = ctx.program(vertex_shader=vertex, fragment_shader='#version 430\n' + define + fragment)
    paths.append((program, ctx.vertex_array(program, [])))
count = 0
for fmt in range(12):
    for flags in (1, 3, 513, 517, 521, 525, 529, 545, 561, 573, 575):
        for level in (0, 1, 4, 5, 6, 10):
            for base in ((0, 0), (2039, 1007), (2025, 2040)):
                samples = []
                for program, vao in paths:
                    program['fmt'].value = fmt
                    program['flags'].value = flags
                    program['base'].value = base
                    program['level'].value = level
                    vao.render(vertices=3)
                    samples.append(output.read(components=4, dtype='f4'))
                if samples[0] != samples[1]:
                    raise AssertionError((fmt, flags, level, base))
                count += size[0] * size[1]
print(ctx.info['GL_RENDERER'], count, 'identical RGBA pixels')
