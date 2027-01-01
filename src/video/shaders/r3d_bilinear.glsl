// Real3D texture RAM sampling shared by the world and wheel shaders.
vec4 fetch_wrapped(ivec2 base, ivec2 c, uint fmt);
vec4 fetch(ivec2 base, ivec2 size, ivec2 c, uint fmt) {
    return fetch_wrapped(base, ivec2(wrap(c.x, size.x, (flags & MIRROR_U) != 0u), wrap(c.y, size.y, (flags & MIRROR_V) != 0u)), fmt);
}
// c: already wrapped into the texture rectangle
ivec2 ram_address(ivec2 base, ivec2 c) {
    return ivec2((base.x + c.x) & 2047, (base.y & 1024) | ((base.y + c.y) & 1023));
}
vec4 decode_sample(uint word, uint fmt) {
    vec4 t = decode(word, fmt);
    // Polygons without texture alpha show every texel, including the ones
    // marked transparent: their colour must survive the premultiplied filter
    if ((flags & (TEX_ALPHA | ALPHA_TEST)) == 0u) t.a = 1.0;
    return t;
}
vec4 fetch_wrapped(ivec2 base, ivec2 c, uint fmt) {
    return decode_sample(texelFetch(texture_ram, ram_address(base, c), 0).r, fmt);
}

#ifdef SR2_GATHER_RAM
// Like the macOS and Android ports, gather one 2x2 block. Check adjacency
// *after* mapping to RAM: crossing a 1024-row page wraps within that page.
// Mirrored blocks reverse the sample order, never the filter weights.
uvec4 ram_block(ivec2 lo, ivec2 hi) {
    ivec2 delta = hi - lo;
    if (all(equal(abs(delta), ivec2(1)))) {
        vec2 center = vec2(max(lo, hi)) * (1.0 / 2048.0);
        uvec4 words = textureGather(texture_ram, center, 0).wzxy;
        if (delta.x < 0) words = words.yxwz;
        if (delta.y < 0) words = words.zwxy;
        return words;
    }
    // Repeated or non-adjacent addresses (clamps, seams and tiny mips).
    return uvec4(texelFetch(texture_ram, lo, 0).r,
                 texelFetch(texture_ram, ivec2(hi.x, lo.y), 0).r,
                 texelFetch(texture_ram, ivec2(lo.x, hi.y), 0).r,
                 texelFetch(texture_ram, hi, 0).r);
}
#endif

// Mip level positions inside a texture page (spec 6.4)
// (0, 1024, 1536, ... 2047 across and 0, 512, 768, ... 1023 down: worked out
// rather than looked up in a constant table, which Apple's GPUs read wrongly
// when indexed by a variable; iOS port)
int mip_x(int level) { return 2048 - (2048 >> level); }
int mip_y(int level) { return 1024 - (1024 >> level); }

// Bilinear sample of one mip level; st in level-0 texels. Premultiplied
// result: the colour of transparent texels (often sky blue in the texture
// data) must not bleed into the edges of foliage.
vec4 bilinear(ivec2 base, ivec2 size, vec2 st, int level, uint fmt) {
    level = clamp(level, 0, 10);
    ivec2 b = ivec2(mip_x(level) + (base.x >> level), (base.y & 1024) | (mip_y(level) + ((base.y & 1023) >> level)));
    ivec2 s = max(size >> level, ivec2(1));
    vec2 p = st / float(1 << level) - 0.5;
    ivec2 i0 = ivec2(floor(p));
    vec2 f = p - vec2(i0);
    ivec2 i1 = i0 + 1;
    // Axes without wrap smoothing (and all of an alpha-tested texture) repeat
    // without blending across the edge: both taps stay in the repetition the
    // sample falls in (spec 6.6)
    bool alpha_test = (flags & ALPHA_TEST) != 0u;
    ivec2 first = ivec2(floor((p + 0.5) / vec2(s))) * s;
    // (axis by axis, without indexing a vector by a variable: iOS port)
    if (alpha_test || (flags & SMOOTH_U) == 0u) {
        i0.x = clamp(i0.x, first.x, first.x + s.x - 1);
        i1.x = clamp(i1.x, first.x, first.x + s.x - 1);
    }
    if (alpha_test || (flags & SMOOTH_V) == 0u) {
        i0.y = clamp(i0.y, first.y, first.y + s.y - 1);
        i1.y = clamp(i1.y, first.y, first.y + s.y - 1);
    }
    // Each coordinate wrapped once, not once per tap (the Lost World port)
    bool mu = (flags & MIRROR_U) != 0u, mv = (flags & MIRROR_V) != 0u;
    int x0 = wrap(i0.x, s.x, mu), x1 = wrap(i1.x, s.x, mu);
    int y0 = wrap(i0.y, s.y, mv), y1 = wrap(i1.y, s.y, mv);
#ifdef SR2_GATHER_RAM
    uvec4 words = ram_block(ram_address(b, ivec2(x0, y0)), ram_address(b, ivec2(x1, y1)));
    vec4 a = decode_sample(words.x, fmt);
    vec4 bb = decode_sample(words.y, fmt);
    vec4 c = decode_sample(words.z, fmt);
    vec4 d = decode_sample(words.w, fmt);
#else
    vec4 a = fetch_wrapped(b, ivec2(x0, y0), fmt);
    vec4 bb = fetch_wrapped(b, ivec2(x1, y0), fmt);
    vec4 c = fetch_wrapped(b, ivec2(x0, y1), fmt);
    vec4 d = fetch_wrapped(b, ivec2(x1, y1), fmt);
#endif
    a.rgb *= a.a;
    bb.rgb *= bb.a;
    c.rgb *= c.a;
    d.rgb *= d.a;
    return mix(mix(a, bb, f.x), mix(c, d, f.x), f.y);
}
