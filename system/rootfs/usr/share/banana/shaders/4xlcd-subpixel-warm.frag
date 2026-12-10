// GammaOS 4xLCD Subpixel Warm, unchanged constants.
// Warm paper tint first (red 100%, green 96%, blue 80%), then the LCD mask:
// at 4 panel pixels per DS pixel, RGB stripes plus a dark column and a dark last row.
// The sample is taken at the DS texel center so BananaOS's linear texture matches
// GammaOS's nearest fetch. highp: mediump on this GPU quantises coordinates.
// No #version: SuperDrastic compiles user shaders as ESSL 1.00.

#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif

varying vec2 v_texcoord;
uniform sampler2D u_texture;
uniform vec2 u_texture_size;
uniform vec2 u_output_size;

const vec2 DS_SIZE = vec2(256.0, 192.0);

void main()
{
    vec2 ds = v_texcoord * DS_SIZE;
    // Panel pixels per DS pixel. RG DS Plus is 1024/256 = 4, so the RGB stripes run.
    float cell = max(floor(min(u_output_size.x / DS_SIZE.x, u_output_size.y / DS_SIZE.y) + 0.5), 1.0);
    vec2 q = floor(fract(ds) * cell);

    vec2 uv = (floor(v_texcoord * u_texture_size) + 0.5) / u_texture_size;
    vec3 c = SWIZ(texture2D(u_texture, uv)).rgb;

    c *= vec3(1.00, 0.96, 0.80);

    vec3 m;
    if (cell >= 4.0) {
        if (q.x < 1.0)      m = vec3(1.00, 0.72, 0.72);
        else if (q.x < 2.0) m = vec3(0.72, 1.00, 0.72);
        else if (q.x < 3.0) m = vec3(0.72, 0.72, 1.00);
        else                m = vec3(0.45);
        if (q.y >= cell - 1.0) m *= 0.55;
    } else {
        m = (cell > 1.0 && (q.x >= cell - 1.0 || q.y >= cell - 1.0)) ? vec3(0.75) : vec3(1.0);
    }
    gl_FragColor = vec4(min(c * m * 1.08, vec3(1.0)), 1.0);
}
