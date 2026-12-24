# Choices for the rainbow shimmer (1 sweep, 2 edge, 3 oil slick, 4 sparkle, 5 rings): patches a COPY of the game in $SP/op/shim/sepia. Not used by the game.
import os; p=os.environ['SP']+'/op/shim/sepia/src/look.inc'; s=open(p).read()
a="static NOINL void cuttle("; assert s.count(a)==1
s=s.replace(a,'''#include <stdlib.h>
static uint16_t rainbow(float h) { h *= 2 * PI; return RGB((int)(150 + 105 * cosf(h)), (int)(150 + 105 * cosf(h - 2.09f)), (int)(150 + 105 * cosf(h + 2.09f))); }
/* w how, t 0..1 through the shimmer, al along the body (+ is the head), ac across it, rim: on the edge */
static NOINL uint16_t shimmer(uint16_t c, int w, float t, float al, float ac, int rim, int px, int py) {
    float env = clampf(sinf(t * PI) * 1.7f, 0, 1), k = 0, h = 0;
    if (w == 1) { float p = 19 - 38 * t, e = (al - p + 0.18f * ac * ac * 0.3f) / 7.5f; if (e > -1 && e < 1) { k = 25 * (1 - e * e); h = e * 0.55f + 0.5f; } }
    else if (w == 2) { h = atan2f(ac, al) / (2 * PI) + t * 1.6f; k = rim ? 29 * env : 0; }
    else if (w == 3) { h = al * 0.045f + 0.16f * sinf(ac * 0.55f + t * 5) + 0.10f * sinf(al * 0.6f - t * 4) + t * 1.3f; k = 17 * env; }
    else if (w == 4) { float p = 17 - 34 * t, e = fabsf(al - p) / 9; int q = hash2(px, py) & 255; if (e < 1 && (q & 3) < 2) { k = 31 * (1 - e * e); h = q / 255.0f; } }
    else if (w == 5) { float r = sqrtf((al - 7) * (al - 7) + ac * ac), e = r - t * 27; h = r / 9 - t * 1.2f; if (e < 0) k = 24 * env * clampf(-e / 2, 0, 1) * (0.55f + 0.45f * cosf(r * 1.5f - t * 22)); }
    int l = (((c >> 11) * 2 + ((c >> 5) & 63) * 2 + (c & 31)) * 32) / 220; uint16_t rb = rainbow(h); rb = l < 16 ? mul(rb, 18 + l, 18 + l, 18 + l) : lift(rb, (l - 14) / 3); return k > 0 ? mix(c, rb, (int)k) : c;
}
'''+a)
a="        int q = LIGHT(px, py); if (q > 3) c = lift(c, q >> 1); *d = mode"; assert s.count(a)==1
s=s.replace(a,'''        if (i <= 15) { static int w = -1; if (w < 0) w = getenv("SHIM") ? atoi(getenv("SHIM")) : 0; float t = fmodf(s_time, 2.6f) / 1.3f; if (w && t < 1 && mode != Q_SHADE) { float dx = (x + 0.5f) * inv, dy = (y + 0.5f) * inv, sa = sinf(ang), ca = cosf(ang); int rim = (!u || !s[v * 24 + u - 1]) || (u > 22 || !s[v * 24 + u + 1]) || (!v || !s[v * 24 + u - 24]) || (v > 22 || !s[v * 24 + u + 24]); c = shimmer(c, w, t, dx * sa - dy * ca, dx * ca + dy * sa, rim, u, v); } }
'''+a); open(p,'w').write(s)
