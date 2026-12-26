"""fate: Shadow Lantern's game menu and its settings panel. Its only job is looks; what's inside comes from fate.conf.

  fate                     open FATE (the settings panel)
  fate menu                open the main menu: FATE, NEEDLE, SLUMBER
  fate slumber             open the menu at SLUMBER
  fate TAB [/ PAGE]        open FATE at a tab or page, like: fate WEAVE / Sound
  fate check               list every mistake in fate.conf
  fate keys                list every shortcut
  fate get ROW             print a row's value  (ROW: its name, or TAB / PAGE / ROW)
  fate set ROW VALUE       change a row, like: fate set Brightness 40
  fate --daemon            run FATE (the session starts it once; it stays, so it opens at once)
  fate --shot FILE.png [--size 1280x720] [--do "key e; wait 1; shot b.png"]   draw without a screen (tests)

Keys in the menu:  ↑↓ move   Enter choose   Esc back
Keys in FATE:      Q E tabs   ↑↓ move   → or Enter open a page   ←→ pick   Enter apply   Esc back
Based on the old Golem's realm (realm/realm.py) and Control Panel (panel/panel.py): the same sand, lamp,
diamond, moon and dust.
"""
import math, os, queue, shutil, socket, subprocess, sys, threading, time
from concurrent.futures import ThreadPoolExecutor
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fateconf as fc

SOCK = os.path.join(os.environ.get("XDG_RUNTIME_DIR") or f"/tmp/fate-{os.getuid()}", "fate.sock")
MENU = [("FATE", "fate"), ("NEEDLE", "needle"), ("SLUMBER", "slumber")]
if os.path.exists("/etc/shadow-lantern/live"):
    MENU.append(("INSTALL", "install"))
SLUMBER = [("SLEEP", "systemctl suspend"), ("RESTART", "systemctl reboot"),
           ("SWITCH OFF", "systemctl poweroff"), ("BACK", "back")]
RUNE_CHARS = set(chr(c) for c in range(32, 127)) | set("©°±×÷–—‘’“”…·•")   # what Golem Runes carries (runes.py)
NEGATIVE = {"void": "#f4f4f1", "shade": "#dadad6", "mist": "#707070", "text": "#202020", "pale": "#000000"}

# ------------------------------------------------------------------ the sand (from the old Golem's realm)
VERT = """
#version 330
in vec3 a_from; in vec3 a_to; in vec2 a_more;           // a_more: seed, layer (0 words, 1 picture, 2 page, 3 dust)
uniform float t_now, fly, slow, ink, erase, size, aspect, drift_amt, shine_amt, sand_alpha, dust_alpha;
uniform vec2 lamp; uniform float lamp_on, pulse;
uniform vec2 line_at, line_out;
out float v_amt; out float v_lit;
float rnd(float k) { return fract(sin(a_more.x * 91.7 + k * 47.3) * 43758.55); }
float ease(float x) { return x * x * (3.0 - 2.0 * x); }
void main() {
    float wait = rnd(1.0) * 0.35;
    float e = ease(clamp((fly - wait) / (1.0 - wait), 0.0, 1.0));
    vec2 p = mix(a_from.xy, a_to.xy, e);
    float bright = mix(a_from.z, a_to.z, e);
    vec2 out_dir = normalize(a_from.xy - vec2(0.5) + vec2(rnd(2.0) - 0.5, rnd(3.0) - 0.5) * 0.4 + 1e-4);
    p += out_dir * sin(3.14159 * e) * (0.02 + 0.10 * rnd(4.0)) * slow;
    p = vec2(0.5) + (p - vec2(0.5)) * (1.0 + 0.004 * sin(t_now * 0.7));
    vec2 q = vec2(p.x * aspect, p.y);
    float along = dot(q - line_at, vec2(-line_out.y, line_out.x));
    float waver = 0.08 * sin(along * 5.0 + t_now * 0.15) + 0.04 * sin(along * 13.0 - t_now * 0.1) + (rnd(5.0) - 0.5) * 0.25;
    float away = a_more.y > 1.5 ? 0.0 : a_more.y > 0.5 ? smoothstep(0.0, 0.6, dot(q - line_at, line_out) + waver)
               : (0.45 + 0.25 * rnd(13.0)) * step(0.35, rnd(10.0));
    away *= drift_amt;
    if (a_more.y < 0.5) p.y += 0.003 * sin(p.x * 38.0 - t_now * 1.6);
    float alive = 1.0;
    if (away > 0.0) {
        float life = 4.0 + 5.0 * rnd(6.0);
        float ph = fract(t_now / life + rnd(7.0));
        float stay = mix(0.9, 0.1, away);
        float gone = max(0.0, (ph - stay) / (1.0 - stay));
        vec2 swirl = vec2(sin(p.y * 9.0 + t_now + a_more.x), cos(p.x * 7.0 - t_now * 0.8 + a_more.x));
        p += (vec2(line_out.x / aspect, line_out.y) + 0.3 * swirl * vec2(1.0 / aspect, 1.0)) * 0.9 * away * gone * sqrt(gone) * (0.5 + rnd(8.0));
        alive = smoothstep(0.0, 0.06, ph) * (1.0 - smoothstep(0.35, 1.0, gone));
    }
    float a = sand_alpha;
    if (a_more.y > 2.5) {
        vec2 v = vec2(0.010 + 0.012 * rnd(14.0), -0.016 - 0.02 * rnd(15.0));
        p = fract(a_to.xy + v * t_now + 0.01 * vec2(sin(t_now * 0.7 + a_more.x * 9.0), cos(t_now * 0.5 + a_more.x * 7.0)));
        alive = smoothstep(0.0, 0.08, p.y) * smoothstep(1.0, 0.9, p.y);
        a = dust_alpha;
    }
    if (a_more.y < 0.5 && erase > 0.0) {
        float g = clamp(erase * 1.6 - rnd(11.0) * 0.6, 0.0, 1.0);
        p += vec2(0.35 / aspect, -0.12 + 0.24 * rnd(12.0)) * g * g;
        alive *= 1.0 - g;
    }
    vec2 d = vec2((p.x - lamp.x) * aspect, p.y - lamp.y);
    float r = length(d);
    float lit = lamp_on * shine_amt * exp(-r * r / 0.012) * 1.5;
    if (pulse < 1.0) {
        float ring = exp(-pow((r - pulse * 0.45) / 0.03, 2.0)) * (1.0 - pulse);
        lit += ring * 2.0;
        p += normalize(d + 1e-5) * vec2(1.0 / aspect, 1.0) * ring * 0.012;
    }
    if (a_more.y < 0.5) lit += 0.7 * shine_amt * exp(-pow((p.x - (fract(t_now / 7.0) * 1.2 - 0.1)) * aspect, 2.0) / 0.006);
    float twinkle = 0.95 + 0.4 * sin(t_now * (1.5 + 3.0 * rnd(16.0)) + a_more.x * 40.0);
    v_lit = lit;
    v_amt = bright * alive * a * twinkle;
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    gl_PointSize = size * (0.7 + 0.8 * rnd(9.0)) * (1.0 + 0.6 * min(lit, 1.0));
}
"""
FRAG = """
#version 330
in float v_amt; in float v_lit; uniform float ink; out vec4 color;
void main() {
    float r = length(gl_PointCoord * 2.0 - 1.0);
    float a = v_amt * smoothstep(1.0, 0.2, r);
    color = ink > 0.5 ? vec4(vec3(a * 0.6 / (1.0 + 3.0 * v_lit)), 1.0)
                      : vec4(vec3(0.95, 0.94, 0.91) * a * (0.6 + 0.9 * v_lit), 1.0);
}
"""
LAMP_V = """
#version 330
uniform vec2 lamp; uniform float size, beat;
void main() { gl_Position = vec4(lamp.x * 2.0 - 1.0, 1.0 - lamp.y * 2.0, 0.0, 1.0); gl_PointSize = size * (1.0 + 0.06 * beat); }
"""
LAMP_F = """
#version 330
uniform float ink, strength; out vec4 c;
void main() {
    float r = length(gl_PointCoord * 2.0 - 1.0);
    float g = (exp(-r * r * 9.0) * 0.9 + exp(-r * r * 60.0)) * strength;
    c = ink > 0.5 ? vec4(0.957, 0.957, 0.945, min(1.0, g)) : vec4(vec3(1.0, 0.98, 0.94) * g * 0.55, 1.0);
}
"""
QUAD_V = """
#version 330
in vec2 p; out vec2 uv;
void main() { uv = vec2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5); gl_Position = vec4(p, 0.0, 1.0); }
"""
QUAD_F = """
#version 330
in vec2 uv; uniform sampler2D tex; uniform float alpha, shine, aspect; uniform vec2 lamp; out vec4 c;
void main() {
    vec4 t = texture(tex, uv);
    vec2 d = vec2((uv.x - lamp.x) * aspect, uv.y - lamp.y);
    float lit = 1.0 + shine * 0.5 * exp(-dot(d, d) / 0.02);
    c = vec4(min(t.rgb * lit, vec3(1.0)), t.a * alpha);
}
"""
TINT_F = """
#version 330
uniform vec3 tint; out vec4 c;
void main() { c = vec4(tint, 1.0); }
"""
TINT_V = """
#version 330
in vec2 p; void main() { gl_Position = vec4(p, 0.0, 1.0); }
"""


def hilbert(x, y, n):
    d = np.zeros_like(x)
    s = n // 2
    while s > 0:
        rx = (x & s) > 0
        ry = (y & s) > 0
        d += s * s * ((3 * rx) ^ ry)
        flip = ~ry
        x, y = np.where(flip & rx, s - 1 - x, x), np.where(flip & rx, s - 1 - y, y)
        x, y = np.where(flip, y, x), np.where(flip, x, y)
        s //= 2
    return d


def homes(img, n, rng):
    """n grains for a picture: brighter places get more. Sorted along a curve so two pictures pair up nicely."""
    h, w = img.shape
    wt = img.ravel() ** 1.2
    if n <= 0 or wt.sum() <= 0:
        return np.zeros((max(n, 0), 3), "f4")
    pick = rng.choice(img.size, size=n, p=wt / wt.sum())
    py, px = np.divmod(pick, w)
    big = 1 << int(np.ceil(np.log2(max(w, h))))
    order = np.argsort(hilbert(px.astype(np.int64), py.astype(np.int64), big))
    pick, px, py = pick[order], px[order], py[order]
    return np.stack([(px + rng.random(n)) / w, (py + rng.random(n)) / h, img.ravel()[pick]], 1).astype("f4")


def hexrgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def find_font(name):
    if os.path.isfile(os.path.expanduser(name)):
        return os.path.expanduser(name)
    if name == "Golem Runes" and os.environ.get("GOLEM_RUNES") and os.path.isfile(os.environ["GOLEM_RUNES"]):
        return os.environ["GOLEM_RUNES"]
    try:
        out = subprocess.run(["fc-match", "-f", "%{file}", name], capture_output=True, text=True, timeout=3).stdout
        if out and os.path.isfile(out):
            return out
    except (OSError, subprocess.TimeoutExpired):
        pass
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
        if os.path.isfile(p):
            return p
    return None


def on_battery():
    try:
        for b in os.listdir("/sys/class/power_supply"):
            if b.startswith("BAT") and open(f"/sys/class/power_supply/{b}/status").read().strip() == "Discharging":
                return True
    except OSError:
        pass
    return False


# ------------------------------------------------------------------ one row's live state
class Live:
    def __init__(self, row):
        self.row, self.value, self.pick, self.msg, self.err = row, None, None, None, False
        self.reading, self.touched, self.next_read, self.buf, self.msg_keep = False, False, 0.0, None, False

    def options(self):
        return self.row.choices

    def shown_index(self):
        opts = self.options()
        if self.pick in opts:
            return opts.index(self.pick)
        return None


# ------------------------------------------------------------------ the program
class Fate:
    def __init__(self, W, H, headless=False):
        import moderngl
        self.mgl, self.W, self.H, self.headless = moderngl, W, H, headless
        self.path = fc.default_path()
        self.rng = np.random.default_rng()
        self.pool = ThreadPoolExecutor(4)
        self.events = queue.Queue()
        self.t_sim = 0.0
        self.t0 = self.now()
        self.conf, self.mtimes = None, {}
        self.load_conf()
        if headless:
            self.ctx = moderngl.create_standalone_context(backend="egl")
            self.fbo = self.ctx.simple_framebuffer((W, H))
            self.fbo.use()
        else:
            self.ctx = moderngl.create_context()
            self.fbo = self.ctx.screen
        self.ctx.enable(moderngl.PROGRAM_POINT_SIZE | moderngl.BLEND)
        self.prog = self.ctx.program(vertex_shader=VERT, fragment_shader=FRAG)
        self.lamp_prog = self.ctx.program(vertex_shader=LAMP_V, fragment_shader=LAMP_F)
        self.lamp_vao = self.ctx.vertex_array(self.lamp_prog, [])
        self.quad = self.ctx.program(vertex_shader=QUAD_V, fragment_shader=QUAD_F)
        self.tint = self.ctx.program(vertex_shader=TINT_V, fragment_shader=TINT_F)
        qb = self.ctx.buffer(np.array([-1, -1, 1, -1, -1, 1, 1, 1], "f4").tobytes())
        self.quad_vao = self.ctx.vertex_array(self.quad, [(qb, "2f", "p")])
        self.tint_vao = self.ctx.vertex_array(self.tint, [(qb, "2f", "p")])
        self.crisp_tex = self.ctx.texture((W, H), 4)
        self.N_WORDS, self.N_PIC, self.N_DUST = 16000, 12000, 4000
        self.N = self.N_WORDS + self.N_PIC + self.N_DUST
        self.vbo = self.ctx.buffer(reserve=self.N * 8 * 4)
        self.vao = self.ctx.vertex_array(self.prog, [(self.vbo, "3f 3f 2f", "a_from", "a_to", "a_more")])
        self.seeds = self.rng.random(self.N).astype("f4")
        self.dust = np.c_[self.rng.random((self.N_DUST, 2)), 0.25 + 0.45 * self.rng.random(self.N_DUST)].astype("f4")
        self.apply_look()
        # where we are
        self.mode = "menu"             # menu | fate
        self.items, self.sel = MENU, 0
        self.tab, self.page, self.row, self.focus = 0, 0, 0, "pages"   # focus: pages | rows
        self.lives = {}
        self.cur, self.layer = None, None
        self.fly_t0, self.fly_len, self.slow = -99.0, 1.0, 1.0
        self.sand_goal, self.sand_alpha, self.crisp_alpha, self.crisp_goal = 1.0, 0.0, 0.0, 0.0
        self.erase, self.erase_goal, self.idle = 0.0, 0.0, False
        self.last_key = self.now()
        self.lamp, self.lamp_goal, self.pulse_t0 = [0.1, 0.4], [0.1, 0.4], -99.0
        self.after = None
        self.visible = True
        self.dirty = True
        self.footer_msg = None
        self.show_menu(waking=True)

    # --- time, config, look ---
    def now(self):
        return self.t_sim if self.headless else time.monotonic()

    def load_conf(self):
        if not os.path.exists(self.path):
            os.makedirs(os.path.dirname(self.path), exist_ok=True)
            starter = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fate.conf")
            for p in (starter, "/etc/shadow-lantern/fate.conf"):
                if os.path.exists(p):
                    shutil.copy(p, self.path)
                    break
        self.conf = fc.load(self.path)
        if shutil.which("shadow-keys") and not self.headless:
            subprocess.Popen(["shadow-keys"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        self.mtimes = {f: os.path.getmtime(f) for f in self.conf.files if os.path.exists(f)}
        self.build_tabs()

    def changed(self):
        try:
            if not os.path.exists(self.path):
                return False
            return any(os.path.getmtime(f) != m for f, m in self.mtimes.items()) or not self.mtimes
        except OSError:
            return True

    def build_tabs(self):
        tabs = list(self.conf.tabs)
        mimic = fc.Tab("MIMIC", "built in")
        pages = [("Face and colour", ["face", "night_light", "red_alert", "void", "shade", "mist", "text", "pale"]),
                 ("Animations", ["animations", "drift", "dust", "transitions", "transition_speed", "smoothness", "waking", "idle"]),
                 ("Cursor", ["lamp", "lamp_size", "lamp_glow", "lamp_speed", "ring", "shine", "diamond"]),
                 ("Text", ["font", "font_size"]),
                 ("Start picture", ["picture"]),
                 ("Sounds", ["sounds", "sound_volume"])]
        info = {k: (label, help_) for k, _, label, help_ in fc.LOOK}
        for name, keys in pages:
            p = fc.Page(name, "built in")
            p.about = "FATE's own look. Saved in fate.conf under `look`."
            for k in keys:
                label, help_ = info[k]
                r = fc.Row("text" if k in fc.FREE_LOOK else "choice", label, "built in")
                r.look_key, r.help, r.choices = k, help_, fc.look_choices(k)
                p.rows.append(r)
            mimic.pages.append(p)
        at = next((i + 1 for i, t in enumerate(tabs) if t.name.upper() == "WEAVE"), len(tabs))
        tabs.insert(at, mimic)
        if self.conf.errors:
            e = fc.Tab("MISTAKES", "built in")
            p = fc.Page("In fate.conf", "built in")
            p.about = "Fix these in fate.conf (Super+Return opens the Needle). Everything else still works."
            for where, msg in self.conf.errors:
                r = fc.Row("show", where, where)
                r.help, r.error = msg, True
                p.rows.append(r)
            e.pages.append(p)
            tabs.append(e)
        self.tabs = tabs

    def apply_look(self):
        L = self.conf.look
        self.ink = L["face"] == "negative"
        self.theme = {k: hexrgb(NEGATIVE[k] if self.ink else L[k]) for k in ("void", "shade", "mist", "text", "pale")}
        anim = L["animations"]
        if anim == "auto":
            anim = "light" if on_battery() else "high"
        self.anim = anim
        self.sandy = anim != "ultra-light"
        self.drift_amt = {"off": 0.0, "gentle": 0.6, "strong": 1.2}[L["drift"]] * (1.0 if anim == "high" else 0.0)
        self.n_dust = {"off": 0, "sparse": 1200, "normal": 2500, "dense": 4000}[L["dust"]] if self.sandy else 0
        if anim == "light":
            self.n_dust //= 2
        self.trans = L["transitions"] == "on" and self.sandy
        self.trans_len = {"slow": 0.8, "normal": 0.45, "fast": 0.25}[L["transition_speed"]]
        self.lamp_on = L["lamp"] == "on"
        self.lamp_size = {"small": 0.10, "normal": 0.16, "big": 0.24}[L["lamp_size"]]
        self.lamp_glow = {"soft": 0.6, "normal": 1.0, "bright": 1.6}[L["lamp_glow"]]
        self.lamp_speed = {"slow": 0.07, "normal": 0.15, "fast": 0.35}[L["lamp_speed"]]
        self.shine = 1.0 if L["shine"] == "on" else 0.0
        self.fps = int(L["smoothness"])
        self.night = {"off": None, "warm": (1.0, 0.88, 0.72), "warmer": (1.0, 0.78, 0.55)}[L["night_light"]]
        self.red = (150, 20, 20) if L["red_alert"] == "dark-red" else self.theme["pale"]
        scale = {"small": 0.85, "normal": 1.0, "big": 1.2, "huge": 1.45}[L["font_size"]]
        path = find_font(L["font"]) or find_font("DejaVu Sans")
        from PIL import ImageFont
        def font(px):
            return ImageFont.truetype(path, max(8, int(px))) if path else ImageFont.load_default()
        base = max(11, min(22, self.H // 52)) * scale * self.H / 1080 * 1.6
        self.f, self.fs, self.ft = font(base), font(base * 0.8), font(base * 1.15)
        # Golem Runes carries letters, numbers and a few signs; anything else (arrows, ◆, ✓, ▮) is drawn
        # with a font that has it, so nothing ever goes missing.
        self.runes_only = "rune" in (path or "").lower()
        fb = find_font("DejaVu Sans")
        self.fallback = {}
        for f in (self.f, self.fs, self.ft):
            self.fallback[id(f)] = ImageFont.truetype(fb, f.size) if fb and self.runes_only else f
        self.fmenu = font(self.H * 0.065 * scale)
        self.fmenu_half = font(self.H / 2 * 0.065 * scale)
        self.LH = int(base * 2.1)
        self.scene = homes(self.picture(), self.N_PIC, self.rng) if self.sandy else np.zeros((self.N_PIC, 3), "f4")
        self.dirty = True

    def picture(self):
        """The picture on the right: your own, or the moon (from the old Golem)."""
        from PIL import Image
        w, h = self.W // 2, self.H // 2
        box_w, box_h = int(w * 0.42), int(h * 0.8)
        a = np.zeros((h, w), "f4")
        pic = None
        p = self.conf.look["picture"]
        if p != "moon":
            try:
                im = Image.open(os.path.expanduser(p)).convert("L")
                im.thumbnail((box_w, box_h))
                pic = np.asarray(im, "f4") / 255.0
            except OSError:
                pic = None
        if pic is None:
            s = min(box_w, box_h)
            y, x = np.mgrid[-1:1:s * 1j, -1:1:s * 1j]
            r = np.hypot(x, y) / 0.8
            z = np.sqrt(np.clip(1 - r * r, 0, 1))
            pic = np.where(r < 1, 0.05 + 0.95 * np.clip(-0.5 * x + 0.4 * y + 0.7 * z, 0, 1) ** 0.8, 0.0).astype("f4")
        ph, pw = pic.shape
        top, left = (h - ph) // 2, int(w * 0.53) + (box_w - pw) // 2
        a[top:top + ph, left:left + pw] = pic
        return a

    # --- the menu as sand ---
    def menu_layout(self):
        return (0.30, 0.11) if len(self.items) <= 5 else (0.24, 0.10)

    def menu_box(self, i):
        y0, step = self.menu_layout()
        return 0.09, y0 + i * step, 0.5, y0 + i * step + step * 0.6

    def menu_homes(self):
        from PIL import Image, ImageDraw
        w, h = self.W // 2, self.H // 2
        y0, step = self.menu_layout()
        x = int(w * 0.09)
        f = self.fmenu_half
        parts = []
        for i, (name, _) in enumerate(self.items):
            im = Image.new("L", (w, h), 0)
            ImageDraw.Draw(im).text((x, int(h * y0) + i * int(h * step)), name, font=f, fill=255)
            parts.append((np.asarray(im, "f4") / 255.0, 1.0 if i == self.sel else 0.55))
        if self.conf.look["diamond"] == "on":
            im = Image.new("L", (w, h), 0)
            c = int(h * y0) + self.sel * int(h * step) + f.size * 0.55
            r, m = f.size * 0.22, x - f.size * 0.7
            ImageDraw.Draw(im).polygon([(m, c - r), (m + r, c), (m, c + r), (m - r, c)], fill=255)
            parts.append((np.asarray(im, "f4") / 255.0, 1.0))
        n = self.N_WORDS if self.anim == "high" else self.N_WORDS // 2
        mark = n // 14 if self.conf.look["diamond"] == "on" else 0
        words = parts[:len(self.items)]
        mass = np.array([img.sum() for img, _ in words]) + 1e-6
        sizes = list((mass / mass.sum() * (n - mark)).astype(int))
        if mark:
            sizes.append(mark)
        out = []
        for (img, glow), k in zip(parts, sizes):
            hh = homes(img, k, self.rng)
            hh[:, 2] *= glow
            out.append(hh)
        got = np.vstack(out) if out else np.zeros((0, 3), "f4")
        pad = np.zeros((self.N_WORDS - len(got), 3), "f4")
        pad[:, :2] = got[:len(pad), :2] if len(got) >= len(pad) and len(got) else 0.5
        return np.vstack([got, pad])

    def scattered(self, n, wide=1.6):
        p = self.rng.random((n, 3)).astype("f4")
        p[:, :2] = (p[:, :2] - 0.5) * wide + 0.5
        p[:, 2] = 0
        return p

    def load(self, frm, to, length, slow=1.0, layer0=0.0):
        """Picture to picture: every grain flies from where it is to its new home."""
        dust = self.dust.copy()
        dust[self.n_dust:, 2] = 0
        frm, to = np.vstack([frm, dust]), np.vstack([to, dust])
        layer = np.r_[np.full(self.N_WORDS, layer0, "f4"), np.full(self.N_PIC, 1.0 if layer0 == 0 else 2.0, "f4"),
                      np.full(self.N_DUST, 3, "f4")]
        self.vbo.write(np.hstack([frm, to, np.stack([self.seeds, layer], 1)]).astype("f4").tobytes())
        self.cur = to[:self.N_WORDS + self.N_PIC]
        self.fly_t0, self.fly_len, self.slow = self.now(), max(0.01, length), slow

    def where_now(self):
        if self.cur is None:
            return np.vstack([self.scattered(self.N_WORDS), self.scattered(self.N_PIC)])
        return self.cur

    def show_menu(self, waking=False, items=None, sel=0):
        self.mode, self.items, self.sel = "menu", items or MENU, sel
        self.erase_goal, self.idle = 0.0, False
        self.crisp_goal = 0.0 if self.sandy else 1.0
        if self.sandy:
            gather = waking and self.conf.look["waking"] == "gather"
            frm = np.vstack([self.scattered(self.N_WORDS, 1.0), self.scattered(self.N_PIC, 1.0)]) if gather else self.where_now()
            if waking and not gather:
                frm = np.vstack([self.menu_homes(), self.scene])
            self.load(frm, np.vstack([self.menu_homes(), self.scene]), 2.6 if gather else self.trans_len * 2, layer0=0.0)
            self.sand_goal = 1.0
        self.dirty = True

    def menu_move(self, sel):
        self.sel = sel % len(self.items)
        if self.sandy:
            self.load(self.where_now(), np.vstack([self.menu_homes(), self.scene]), 0.45, slow=0.25)
        self.dirty = True
        self.sound("move")

    def menu_choose(self):
        name, act = self.items[self.sel]
        self.pulse_t0 = self.now()
        self.sound("choose")
        if act == "slumber":
            self.show_menu(items=SLUMBER)
        elif act == "back":
            self.show_menu(sel=2)
        elif act == "fate":
            self.open_fate()
        elif act == "needle":
            self.leave("needle")
        elif act == "install":
            self.leave("shadow-install-window")
        else:
            self.leave(act)

    def leave(self, then=None):
        if self.sandy:
            self.load(self.where_now(), np.vstack([self.scattered(self.N_WORDS, 2.2), self.scattered(self.N_PIC, 2.2)]), 0.35)
        self.crisp_goal = 0.0
        self.after = ("hide", then)

    # --- FATE: the settings panel ---
    def open_fate(self, tab=None, page=None):
        self.mode = "fate"
        if tab is not None:
            self.tab, self.page, self.focus, self.row = tab, page or 0, "rows" if page is not None else "pages", 0
        self.page_change(first=True)

    def page_change(self, first=False):
        """The old page melts into sand and gathers into the new one; then the sharp page shows."""
        self.refresh_page()
        new = self.draw_panel()
        if self.trans:
            from PIL import Image
            small = np.asarray(Image.fromarray(new).convert("L").resize((self.W // 2, self.H // 2)), "f4") / 255.0
            if self.ink:
                small = 1.0 - small
            to = homes(small, self.N_WORDS + self.N_PIC, self.rng)
            frm = self.where_now() if not first else self.where_now()
            if not first and getattr(self, "panel_homes", None) is not None:
                frm = self.panel_homes
            self.panel_homes = to
            self.load(frm, to, self.trans_len * (1.6 if first else 1.0), slow=0.4, layer0=2.0)
            self.sand_alpha, self.sand_goal, self.crisp_alpha, self.crisp_goal = 1.0, 0.0, 0.0, 1.0
            self.crisp_wait = self.fly_t0 + self.fly_len * 0.85
        else:
            self.sand_goal, self.crisp_goal, self.crisp_wait = 0.0, 1.0, 0
        self.dirty = True

    def cur_tab(self):
        return self.tabs[self.tab % len(self.tabs)]

    def cur_page(self):
        t = self.cur_tab()
        return t.pages[self.page % len(t.pages)] if t.pages else None

    def live(self, r):
        lv = self.lives.get(id(r))
        if lv is None:
            lv = self.lives[id(r)] = Live(r)
        return lv

    def refresh_page(self):
        p = self.cur_page()
        for r in (p.rows if p else []):
            self.read(r)

    def read(self, r):
        lv = self.live(r)
        if getattr(r, "look_key", None):
            lv.value = self.conf.look[r.look_key]
            if not lv.touched:
                lv.pick = lv.value
            return
        if not r.read or lv.reading:
            return
        lv.reading = True
        self.pool.submit(self._read, r, lv)

    def _read(self, r, lv):
        ok, out = run(r.read, r.admin, 8)
        self.events.put(("value", r, lv, ok, out))

    def got_value(self, r, lv, ok, out):
        lv.reading = False
        lv.next_read = self.now() + r.every if r.every else 0
        if not ok:
            lv.value, lv.msg, lv.err = None, out or "the read command failed", True
            self.dirty = True
            return
        text = out.strip().split("\n")[0] if r.kind != "show" else " ".join(out.split())
        if r.kind == "toggle":
            v = "on" if fc.is_on(text) else "off"
            if r.choices and r.choices != ["on", "off"]:
                v = text if text in r.choices else v
        elif r.kind == "slider":
            v = fc.number(text)
        elif r.kind == "choice":
            v = next((c for c in r.choices if c.lower() == text.lower()), None)
            if v is None and fc.number(text) is not None and all(fc.number(c) is not None for c in r.choices):
                n = fc.number(text)
                v = min(r.choices, key=lambda c: abs(fc.number(c) - n))
            v = v if v is not None else text
        else:
            v = text
        lv.value = v
        if not lv.touched:
            lv.pick = v
        if lv.err and not lv.msg_keep:
            lv.msg, lv.err = None, False
        self.dirty = True

    def apply(self, r):
        lv = self.live(r)
        self.pulse_t0 = self.now()
        self.sound("choose")
        if getattr(r, "look_key", None):
            try:
                fc.set_look_value(fc.Conf(), r.look_key, str(lv.pick))
                fc.write_look(self.path, r.look_key, lv.pick)
                lv.msg, lv.err = f"✓ {r.label}: {lv.pick}", False
            except (ValueError, OSError) as e:
                lv.msg, lv.err = str(e), True
            lv.touched = False
            self.dirty = True
            return
        if r.kind == "link":
            self.go_link(r.to)
            return
        cmd = r.run if r.kind == "action" else fc.fill(r.set, self.value_out(r, lv), r.secret)
        lv.msg, lv.err = "…", False
        self.pool.submit(self._apply, r, lv, cmd, str(self.value_out(r, lv)))
        self.dirty = True

    def value_out(self, r, lv):
        v = lv.pick
        if r.kind == "slider" and v is not None:
            v = int(v) if float(v).is_integer() else round(v, 3)
        return v

    def _apply(self, r, lv, cmd, value):
        ok, out = run(cmd, r.admin, 60, value)
        self.events.put(("applied", r, lv, ok, out))

    def applied(self, r, lv, ok, out):
        lv.touched = False
        if ok:
            last = out.strip().split("\n")[-1] if out.strip() else ""
            lv.msg, lv.err = "✓ " + (last or (r.label if r.kind == "action" else f"{r.label}: {self.value_out(r, lv)}")), False
        else:
            lv.msg, lv.err = out or "it didn't work", True
        lv.msg_keep = True
        self.read(r)
        self.dirty = True

    def go_link(self, to):
        parts = [x.strip() for x in (to or "").split("/")]
        for ti, t in enumerate(self.tabs):
            if t.name.lower() == parts[0].lower():
                pi = next((i for i, p in enumerate(t.pages) if len(parts) > 1 and p.name.lower() == parts[1].lower()), 0)
                self.tab, self.page, self.focus, self.row = ti, pi, "rows", 0
                self.page_change()
                return

    # --- drawing the sharp panel (the old Golem's Control Panel layout) ---
    def draw_panel(self):
        from PIL import Image, ImageDraw
        T, W, H = self.theme, self.W, self.H
        im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)

        def text(x, y, s, col, f=None, anchor="lm"):
            f = f or self.f
            if self.runes_only and any(c not in RUNE_CHARS for c in s):
                f = self.fallback.get(id(f), f)
            d.text((x, y), s, fill=col + (255,), font=f, anchor=anchor)
            return d.textbbox((x, y), s, font=f, anchor=anchor)

        M = int(W * 0.06)
        text(M, int(H * 0.06), "SHADOW LANTERN", T["mist"], self.fs)
        x = M
        for ti, t in enumerate(self.tabs):
            on = ti == self.tab % len(self.tabs)
            col = T["pale"] if on else T["mist"]
            if getattr(t, "where", "") == "built in" and t.name == "MISTAKES":
                col = self.red
            bx = text(x, int(H * 0.11), t.name, col, self.ft)
            if on:
                d.line([(bx[0], bx[3] + 6), (bx[2], bx[3] + 6)], fill=T["pale"] + (255,), width=2)
            x = bx[2] + int(self.LH * 1.1)
        text(W - M, int(H * 0.11), "Q ‹    › E", T["mist"], self.fs, "rm")
        y0 = int(H * 0.2)
        LX, RX, VX = M, M + int(W * 0.2), M + int(W * 0.5)
        tab = self.cur_tab()
        vis = max(3, int(H * 0.6) // self.LH)
        self.layout = {"y0": y0, "LX": LX, "RX": RX, "VX": VX, "LH": self.LH, "M": M}
        ptop = max(0, self.page - vis + 1)
        for pi, p in enumerate(tab.pages[ptop:ptop + vis]):
            idx = ptop + pi
            on = idx == self.page
            y = y0 + pi * self.LH
            if on and self.focus == "pages":
                d.rectangle([LX - 10, y - self.LH // 2 + 2, RX - 30, y + self.LH // 2 - 2], fill=T["shade"] + (255,))
            text(LX + (22 if on else 0), y, p.name, T["pale"] if on else T["mist"])
            if on and self.conf.look["diamond"] == "on":
                text(LX, y, "◆", T["pale"], self.fs)
        page = self.cur_page()
        help_ = None
        if page:
            rows = page.rows
            if self.row >= len(rows):
                self.row = max(0, len(rows) - 1)
            top = max(0, self.row - vis + 1)
            for ri, r in enumerate(rows[top:top + vis]):
                idx = top + ri
                y = y0 + ri * self.LH
                on = idx == self.row and self.focus == "rows"
                if on:
                    d.rectangle([RX - 14, y - self.LH // 2 + 2, W - M + 10, y + self.LH // 2 - 2], fill=T["shade"] + (255,))
                    text(RX - 4, y, "›", T["pale"])
                lv = self.live(r)
                err = getattr(r, "error", False)
                lc = self.red if err else T["pale"] if on else (T["mist"] if r.kind == "show" else T["text"])
                text(RX + 14, y, r.label[:48], lc)
                self.draw_value(d, text, r, lv, VX, y, W - M, on)
                if on:
                    help_ = (lv.msg, lv.err) if lv.msg else (r.help, err)
            if len(rows) > vis:
                text(W - M, y0 + vis * self.LH, f"{self.row + 1} / {len(rows)}", T["mist"], self.fs, "rm")
            if not rows:
                text(RX + 14, y0, "This page has no rows yet: add them in fate.conf.", T["mist"])
            if help_ is None or not help_[0]:
                help_ = (page.about, False)
        if help_ and help_[0]:
            text(M, int(H * 0.86), help_[0][:150], self.red if help_[1] else T["mist"], self.fs)
        foot = self.footer_msg or ("Q E tabs    ↑↓ move    → open    Esc menu" if self.focus == "pages" else
                                   "Q E tabs    ↑↓ move    ←→ pick    Enter apply    Esc back")
        text(M, int(H * 0.92), foot, T["pale"], self.fs)
        self.lamp_row = (LX - 2, y0 + (self.page - ptop) * self.LH) if self.focus == "pages" else \
                        (RX - 4, y0 + (self.row - max(0, self.row - vis + 1)) * self.LH)
        arr = np.asarray(im)
        return arr

    def draw_value(self, d, text, r, lv, x, y, right, on):
        T = self.theme
        if r.kind in ("action", "link"):
            text(x, y, "›" if r.kind == "link" else "", T["mist"])
            return
        if lv.buf is not None:
            text(x, y, ("•" * len(lv.buf) if r.secret else lv.buf) + "▏", T["pale"])
            return
        if r.secret:
            text(x, y, "••••••" if lv.value else "", T["mist"])
            return
        if r.kind in ("show", "text"):
            v = "…" if lv.value is None and lv.reading else ("" if lv.value is None else str(lv.value))
            text(x, y, v[:60], T["pale"] if on else (T["text"] if r.kind == "text" else T["mist"]))
            return
        if r.kind == "slider":
            lo, hi = r.lo, r.hi
            v = lv.pick if lv.pick is not None else lo
            w = int((right - x) * 0.55)
            f = (float(v) - lo) / (hi - lo)
            d.line([(x, y), (x + w, y)], fill=T["shade"] + (255,), width=3)
            d.line([(x, y), (x + int(w * f), y)], fill=(T["pale"] if on else T["text"]) + (255,), width=3)
            if lv.value is not None and lv.value != lv.pick:
                fa = (float(lv.value) - lo) / (hi - lo)
                d.line([(x + int(w * fa), y - 8), (x + int(w * fa), y + 8)], fill=T["mist"] + (255,), width=2)
            k = x + int(w * f)
            r_ = 7
            d.polygon([(k, y - r_), (k + r_, y), (k, y + r_), (k - r_, y)], fill=(T["pale"] if on else T["text"]) + (255,))
            text(x + w + 24, y, "…" if lv.pick is None else f"{self.value_out(r, lv)}", T["pale"] if on else T["text"])
            return
        opts = r.choices or ["on", "off"]
        marks = r.marks or ([("▮" * (i + 1)) for i in range(len(opts))] if r.style == "bars" else opts)
        pick = lv.pick
        gap = int(self.LH * 0.7)
        fm = self.fallback.get(id(self.f), self.f) if self.runes_only and any(c not in RUNE_CHARS for m in marks for c in m) else self.f
        sizes = [d.textbbox((0, 0), m, font=fm)[2] for m in marks]
        if x + sum(sizes) + gap * len(sizes) > right:      # too many to show: just the picked one, with arrows
            i = opts.index(pick) if pick in opts else None
            m = marks[i] if i is not None else (str(pick) if pick is not None else "…")
            text(x, y, f"‹  {m}  ›", T["pale"] if on else T["text"])
            return
        cx = x
        for i, (o, m) in enumerate(zip(opts, marks)):
            chosen = o == pick
            col = (T["pale"] if on else T["text"]) if chosen else T["mist"]
            bb = text(cx, y, m, col)
            if o == lv.value:
                d.line([(bb[0], bb[3] + 4), (bb[2], bb[3] + 4)], fill=T["mist"] + (255,), width=1)
            if chosen and on:
                d.line([(bb[0], bb[3] + 4), (bb[2], bb[3] + 4)], fill=T["pale"] + (255,), width=2)
            cx = bb[2] + gap

    def draw_menu_crisp(self):
        """Ultra-light: the menu as sharp letters, no sand."""
        from PIL import Image, ImageDraw
        T = self.theme
        im = Image.new("RGBA", (self.W, self.H), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        y0, step = self.menu_layout()
        x = int(self.W * 0.09)
        for i, (name, _) in enumerate(self.items):
            on = i == self.sel
            y = int(self.H * y0) + i * int(self.H * step)
            d.text((x, y), name, font=self.fmenu, fill=(T["pale"] if on else T["mist"]) + (255,))
            if on and self.conf.look["diamond"] == "on":
                c, r = y + self.fmenu.size * 0.55, self.fmenu.size * 0.22
                m = x - self.fmenu.size * 0.7
                d.polygon([(m, c - r), (m + r, c), (m, c + r), (m - r, c)], fill=T["pale"] + (255,))
        return np.asarray(im)

    # --- keys ---
    def key(self, name, char=None):
        self.last_key = self.now()
        if getattr(self, "alert", None):                    # a red alert: only its key, pressed enough times, ends it
            want = shadow_setting("alert_key", "space").lower()
            want = {"return": "enter"}.get(want, want)
            if name == want:
                self.alert[1] += 1
                if self.alert[1] >= int(shadow_setting("alert_presses", "3")):
                    self.alert = None
            self.dirty = True
            return
        if self.idle:
            self.erase_goal, self.idle = 0.0, False
            return
        self.footer_msg = None
        if self.mode == "menu":
            if name in ("up", "w", "k"):
                self.menu_move(self.sel - 1)
            elif name in ("down", "s", "j", "tab"):
                self.menu_move(self.sel + 1)
            elif name in ("enter", "space", "right"):
                self.menu_choose()
            elif name == "escape":
                if self.items is SLUMBER:
                    self.show_menu(sel=2)
                else:
                    self.leave()
            return
        # FATE
        page = self.cur_page()
        rows = page.rows if page else []
        r = rows[self.row] if self.focus == "rows" and rows else None
        lv = self.live(r) if r else None
        if lv and lv.buf is not None:                       # typing into a text row
            if name == "enter":
                lv.pick, lv.buf = lv.buf, None
                self.apply(r)
            elif name == "escape":
                lv.buf = None
            elif name == "backspace":
                lv.buf = lv.buf[:-1]
            elif char:
                lv.buf += char
            self.dirty = True
            return
        if name in ("q", "e"):
            self.tab = (self.tab + (1 if name == "e" else -1)) % len(self.tabs)
            self.page, self.row, self.focus = 0, 0, "pages"
            self.sound("move")
            self.page_change()
            return
        if self.focus == "pages":
            t = self.cur_tab()
            if name in ("up", "down") and t.pages:
                self.page = (self.page + (1 if name == "down" else -1)) % len(t.pages)
                self.row = 0
                self.sound("move")
                self.page_change()
            elif name in ("right", "enter") and page and rows:
                self.focus, self.row = "rows", 0
                self.sound("choose")
                self.dirty = True
            elif name == "escape":
                self.show_menu()
            return
        if name in ("up", "down") and rows:
            self.row = (self.row + (1 if name == "down" else -1)) % len(rows)
            self.sound("move")
            self.dirty = True
        elif name in ("left", "right") and r and r.kind in ("toggle", "choice", "slider"):
            step = 1 if name == "right" else -1
            if r.kind == "slider":
                base = lv.pick if lv.pick is not None else r.lo
                lv.pick = min(r.hi, max(r.lo, float(base) + step * r.step))
            else:
                opts = r.choices or ["on", "off"]
                i = opts.index(lv.pick) if lv.pick in opts else (0 if step > 0 else 1)
                lv.pick = opts[(i + step) % len(opts)] if lv.pick in opts else opts[0]
            lv.touched, lv.msg = True, None
            self.sound("move")
            self.dirty = True
        elif name == "enter" and r:
            if r.kind == "text":
                lv.buf = "" if lv.value is None or r.secret else str(lv.value)
                self.dirty = True
            elif r.kind == "show":
                self.read(r)
            elif r.kind == "toggle" and not lv.touched and lv.value in (r.choices or ["on", "off"]):
                opts = r.choices or ["on", "off"]
                lv.pick = opts[(opts.index(lv.value) + 1) % len(opts)]
                self.apply(r)
            else:
                self.apply(r)
        elif name in ("escape", "left") and not (r and r.kind in ("toggle", "choice", "slider") and name == "left"):
            self.focus = "pages"
            self.dirty = True

    def sound(self, kind):
        if self.conf.look["sounds"] != "on" or self.headless:
            return
        f = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sounds", kind + ".wav")
        player = shutil.which("pw-play") or shutil.which("paplay")
        if player and os.path.exists(f):
            vol = int(self.conf.look["sound_volume"]) / 100
            arg = ["--volume", str(vol)] if player.endswith("pw-play") else ["--volume", str(int(65536 * vol))]
            try:
                subprocess.Popen([player] + arg + [f], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            except OSError:
                pass

    # --- outside commands (socket) ---
    def command(self, cmd):
        w = cmd.split(None, 1)
        if not w:
            return
        if w[0] == "menu":
            self.show_menu()
        elif w[0] == "slumber":
            self.show_menu(items=SLUMBER)
        elif w[0] == "hide":
            self.leave()
        elif w[0] == "alert":
            self.alert = [w[1] if len(w) > 1 else "Red alert", 0]
            self.dirty = True
        elif w[0] == "fate":
            target = w[1] if len(w) > 1 else ""
            if target:
                self.go_link(target)
                self.mode = "fate"
            else:
                self.open_fate()
        self.visible_request = True

    # --- each frame ---
    def tick(self):
        now = self.now()
        while not self.events.empty():
            ev = self.events.get()
            if ev[0] == "value":
                self.got_value(*ev[1:])
            elif ev[0] == "applied":
                self.applied(*ev[1:])
            elif ev[0] == "cmd":
                self.command(ev[1])
        if self.changed():
            old_look = dict(self.conf.look)
            self.load_conf()
            self.tab %= len(self.tabs)
            if old_look != self.conf.look:
                self.apply_look()
                if self.mode == "menu":
                    self.show_menu(sel=self.sel, items=self.items)
            self.lives = {}
            if self.mode == "fate":
                self.page_change()
            self.footer_msg = "fate.conf changed: FATE redrew itself"
        if self.mode == "fate":
            p = self.cur_page()
            for r in (p.rows if p else []):
                lv = self.live(r)
                if r.every and lv.next_read and now >= lv.next_read and not lv.reading:
                    self.read(r)
        idle = self.conf.look["idle"]
        if idle != "never" and not self.idle and now - self.last_key > int(idle) * 60:
            if self.mode != "menu":
                self.show_menu()
            self.erase_goal, self.idle = 1.0, True
        fly = min(1.0, (now - self.fly_t0) / self.fly_len)
        if self.after and (fly >= 1 or not self.sandy):
            _, then = self.after
            self.after = None
            self.hidden(then)
            return False
        self.erase += (self.erase_goal - self.erase) * (0.012 if self.erase_goal else 0.05)
        if self.mode == "fate" and self.trans and now < getattr(self, "crisp_wait", 0):
            pass
        else:
            self.crisp_alpha += (self.crisp_goal - self.crisp_alpha) * 0.25
            self.sand_alpha += (self.sand_goal - self.sand_alpha) * 0.25
        if getattr(self, "alert", None):
            self.crisp_alpha = 1.0
        if self.mode == "menu":
            self.sand_alpha += (1.0 - self.sand_alpha) * 0.25
            x0, y0, x1, y1 = self.menu_box(self.sel)
            self.lamp_goal = [x0 - 0.035, (y0 + y1) / 2]
        else:
            lx, ly = getattr(self, "lamp_row", (0, 0))
            self.lamp_goal = [lx / self.W, ly / self.H]
        self.lamp = [a + (b - a) * self.lamp_speed for a, b in zip(self.lamp, self.lamp_goal)]
        return True

    def render(self):
        mgl, now = self.mgl, self.now()
        if self.dirty and getattr(self, "alert", None):
            from PIL import Image, ImageDraw
            im = Image.new("RGBA", (self.W, self.H), self.red + (255,))
            d = ImageDraw.Draw(im)
            d.text((self.W // 2, self.H // 2), self.alert[0], font=self.fmenu, fill=(255, 255, 255, 255), anchor="mm")
            left = int(shadow_setting("alert_presses", "3")) - self.alert[1]
            d.text((self.W // 2, int(self.H * 0.62)), f"press {shadow_setting('alert_key', 'space')} {left} more time(s)",
                   font=self.fs, fill=(255, 220, 220, 255), anchor="mm")
            self.crisp_tex.write(np.asarray(im).tobytes())
            self.dirty = False
            self.crisp_alpha = 1.0
        if self.dirty:
            if self.mode == "fate":
                arr = self.draw_panel()
            elif not self.sandy:
                arr = self.draw_menu_crisp()
            else:
                arr = np.zeros((self.H, self.W, 4), np.uint8)
            self.crisp_tex.write(arr.tobytes())
            self.dirty = False
        self.fbo.use()
        v = [c / 255 for c in self.theme["void"]]
        self.ctx.clear(*v)
        fw, fh = self.W, self.H
        ink = self.ink
        if self.sandy:
            self.ctx.blend_func = (mgl.ZERO, mgl.ONE_MINUS_SRC_COLOR) if ink else (mgl.ONE, mgl.ONE)
            u = {"t_now": now - self.t0, "fly": min(1.0, (now - self.fly_t0) / self.fly_len), "slow": self.slow,
                 "ink": float(ink), "erase": self.erase, "size": max(2.0, 3.0 * fh / 1080),
                 "aspect": fw / fh, "lamp": tuple(self.lamp),
                 "lamp_on": 0.0 if self.idle or not self.lamp_on else 1.0,
                 "pulse": min(1.0, (now - self.pulse_t0) / 0.6) if self.conf.look["ring"] == "on" else 1.0,
                 "line_at": (0.62 * fw / fh, 0.5), "line_out": (0.94, -0.34),
                 "drift_amt": self.drift_amt if self.mode == "menu" else 0.0, "shine_amt": self.shine,
                 "sand_alpha": self.sand_alpha, "dust_alpha": 0.6 if self.mode == "fate" else 1.0}
            for k, val in u.items():
                if k in self.prog:
                    self.prog[k].value = val
            self.vao.render(mgl.POINTS)
        if self.crisp_alpha > 0.01:
            self.ctx.blend_func = mgl.SRC_ALPHA, mgl.ONE_MINUS_SRC_ALPHA
            self.crisp_tex.use(0)
            q = self.quad
            q["alpha"].value, q["shine"].value = self.crisp_alpha, self.shine if self.lamp_on else 0.0
            q["aspect"].value, q["lamp"].value = fw / fh, tuple(self.lamp)
            self.quad_vao.render(mgl.TRIANGLE_STRIP)
        if self.lamp_on and not self.idle and self.sandy:
            lp = self.lamp_prog
            lp["lamp"].value, lp["size"].value = tuple(self.lamp), fh * self.lamp_size * (0.6 if self.mode == "fate" else 1.0)
            lp["beat"].value = math.sin((now - self.t0) * 2.2)
            lp["ink"].value = float(ink)
            pulse = max(0.0, 1 - (now - self.pulse_t0) / 0.5) if self.conf.look["ring"] == "on" else 0.0
            lp["strength"].value = self.lamp_glow * (0.6 if self.mode == "fate" else 1.0) * (1.0 + 1.5 * pulse)
            self.ctx.blend_func = (mgl.SRC_ALPHA, mgl.ONE_MINUS_SRC_ALPHA) if ink else (mgl.ONE, mgl.ONE)
            self.lamp_vao.render(mgl.POINTS, vertices=1)
        if self.night:
            self.ctx.blend_func = mgl.DST_COLOR, mgl.ZERO
            self.tint["tint"].value = self.night
            self.tint_vao.render(mgl.TRIANGLE_STRIP)

    def hidden(self, then):
        self.visible = False
        if then:
            try:
                subprocess.Popen(["sh", "-c", then], start_new_session=True)
            except OSError:
                pass

    def shot(self, path):
        from PIL import Image
        data = self.fbo.read(components=3)
        Image.frombytes("RGB", (self.W, self.H), data).transpose(Image.FLIP_TOP_BOTTOM).save(path)


def shadow_setting(key, default):
    try:
        for line in open(os.path.expanduser("~/.config/shadow/settings")):
            k, _, v = line.strip().partition("=")
            if k == key:
                return v or default
    except OSError:
        pass
    return default


def run(cmd, admin=False, timeout=30, value=None):
    """Run a row's command. Admin rows run as the system (no password on Shadow Lantern).
    The chosen value is also in $FATE_VALUE (secret rows use only that)."""
    env = dict(os.environ, FATE_VALUE="" if value is None else str(value))
    full = ["sudo", "-n", "--preserve-env=FATE_VALUE", "sh", "-c", cmd] if admin and os.geteuid() != 0 else ["sh", "-c", cmd]
    try:
        p = subprocess.run(full, capture_output=True, text=True, timeout=timeout, env=env)
    except subprocess.TimeoutExpired:
        return False, f"it took longer than {timeout} seconds, so it was stopped"
    except OSError as e:
        return False, str(e)
    if p.returncode != 0:
        err = (p.stderr.strip() or p.stdout.strip()).split("\n")[-1:] or [""]
        return False, err[0] or f"it failed (code {p.returncode})"
    return True, p.stdout


# ------------------------------------------------------------------ on a real screen
GLFW_KEYS = None


def window_main():
    import glfw
    if not glfw.init():
        raise SystemExit("fate: no screen")
    for k, v in ((glfw.CONTEXT_VERSION_MAJOR, 3), (glfw.CONTEXT_VERSION_MINOR, 3),
                 (glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE), (glfw.DECORATED, False)):
        glfw.window_hint(k, v)
    glfw.window_hint_string(glfw.X11_CLASS_NAME, "fate")
    glfw.window_hint_string(glfw.X11_INSTANCE_NAME, "fate")
    mode = glfw.get_video_mode(glfw.get_primary_monitor())
    W, H = mode.size.width, mode.size.height
    win = glfw.create_window(W, H, "fate", None, None)
    glfw.make_context_current(win)
    glfw.swap_interval(1)
    xw = xd = X = None
    try:                                   # float above everything like a game menu, and take the keyboard
        from Xlib import display as xdisplay, X
        xd = xdisplay.Display()
        xw = xd.create_resource_object("window", glfw.get_x11_window(win))
        xw.change_attributes(override_redirect=True)
        xd.sync()
        glfw.set_window_pos(win, 0, 0)
    except Exception:
        pass
    import ctypes
    try:
        x11 = ctypes.CDLL("libX11.so.6")
        x11.XGrabKeyboard.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_ulong]
        x11.XUngrabKeyboard.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        x11.XFlush.argtypes = [ctypes.c_void_p]
        gdpy, gwin = ctypes.c_void_p(glfw.get_x11_display()), glfw.get_x11_window(win)
    except Exception:
        x11 = None
    glfw.set_input_mode(win, glfw.CURSOR, glfw.CURSOR_HIDDEN)
    app = Fate(W, H)
    names = {glfw.KEY_UP: "up", glfw.KEY_DOWN: "down", glfw.KEY_LEFT: "left", glfw.KEY_RIGHT: "right",
             glfw.KEY_ENTER: "enter", glfw.KEY_KP_ENTER: "enter", glfw.KEY_ESCAPE: "escape", glfw.KEY_TAB: "tab",
             glfw.KEY_BACKSPACE: "backspace", glfw.KEY_SPACE: "space", glfw.KEY_PAGE_UP: "q", glfw.KEY_PAGE_DOWN: "e"}
    typing = {"on": False}

    def editing():
        p = app.cur_page() if app.mode == "fate" else None
        return bool(p and app.focus == "rows" and p.rows and app.live(p.rows[app.row]).buf is not None)

    def on_key(w, key, sc, action, mods):
        if action not in (glfw.PRESS, glfw.REPEAT):
            return
        if key in names:
            app.key(names[key])
        elif not editing():
            n = glfw.get_key_name(key, sc)
            if n:
                app.key(n.lower())

    def on_char(w, cp):
        if editing():
            app.key("char", chr(cp))
    glfw.set_key_callback(win, on_key)
    glfw.set_char_callback(win, on_char)

    def appear():
        glfw.show_window(win)
        if xw:
            xw.configure(stack_mode=X.Above)
            xw.set_input_focus(X.RevertToParent, X.CurrentTime)
            xd.flush()
        if x11:
            for _ in range(40):
                if x11.XGrabKeyboard(gdpy, gwin, 0, 1, 1, 0) == 0:
                    break
                time.sleep(0.05)
            x11.XFlush(gdpy)
        app.visible = True

    def disappear():
        if x11:
            x11.XUngrabKeyboard(gdpy, 0)
            x11.XFlush(gdpy)
        glfw.hide_window(win)

    threading.Thread(target=listen, args=(app, glfw), daemon=True).start()
    appear()
    shown = True
    while not glfw.window_should_close(win):
        t = time.monotonic()
        if getattr(app, "visible_request", False):
            app.visible_request = False
            if not shown:
                appear()
                shown = True
        if shown:
            if not app.tick():
                disappear()
                shown = False
                continue
            fw, fh = glfw.get_framebuffer_size(win)
            app.ctx.viewport = (0, 0, fw, fh)
            app.render()
            glfw.swap_buffers(win)
            glfw.poll_events()
            rest_ = 1 / app.fps - (time.monotonic() - t)
            if rest_ > 0:
                time.sleep(rest_)
        else:
            app.tick() if not app.events.empty() else None
            glfw.wait_events_timeout(0.3)


def listen(app, glfw):
    os.makedirs(os.path.dirname(SOCK), exist_ok=True)
    try:
        os.unlink(SOCK)
    except OSError:
        pass
    srv = socket.socket(socket.AF_UNIX)
    srv.bind(SOCK)
    os.chmod(SOCK, 0o600)
    srv.listen(4)
    while True:
        c, _ = srv.accept()
        try:
            cmd = c.recv(512).decode(errors="replace").strip()
        except OSError:
            cmd = ""
        c.close()
        if cmd:
            app.events.put(("cmd", cmd))
            app.visible_request = True
            glfw.post_empty_event()


def send(cmd):
    s = socket.socket(socket.AF_UNIX)
    s.settimeout(2)
    s.connect(SOCK)
    s.sendall(cmd.encode())
    s.close()


# ------------------------------------------------------------------ without a screen (tests and pictures)
def headless(argv):
    out = argv[argv.index("--shot") + 1]
    size = argv[argv.index("--size") + 1] if "--size" in argv else "1280x720"
    W, H = (int(x) for x in size.split("x"))
    steps = argv[argv.index("--do") + 1] if "--do" in argv else "wait 3"
    app = Fate(W, H, headless=True)
    shots = 0

    def advance(sec):
        for _ in range(max(1, int(sec * 30))):
            app.t_sim += 1 / 30
            time.sleep(0.002)
            app.tick()
        app.render()
    advance(0.05)
    for step in [s.strip() for s in steps.split(";") if s.strip()]:
        w = step.split(None, 1)
        if w[0] == "wait":
            time.sleep(0.05)
            advance(float(w[1]))
        elif w[0] == "key":
            for k in w[1].split():
                app.key(k)
                advance(0.05)
        elif w[0] == "type":
            for ch in w[1]:
                app.key("char", ch)
        elif w[0] == "settle":
            time.sleep(float(w[1]))
            advance(0.1)
        elif w[0] == "shot":
            app.render()
            app.shot(w[1])
            shots += 1
    app.render()
    app.shot(out)
    app.pool.shutdown(wait=False)


def find_row(conf, name):
    parts = [p.strip().lower() for p in name.split("/")]
    for t in conf.tabs:
        for p in t.pages:
            for r in p.rows:
                path = [t.name.lower(), p.name.lower(), r.label.lower()]
                if path[-len(parts):] == parts:
                    return r
    return None


def main():
    a = sys.argv[1:]
    if "--shot" in a:
        return headless(a)
    if a[:1] == ["--daemon"]:
        return window_main()
    cmd = a[0] if a else "fate"
    if cmd == "check":
        c = fc.load()
        print(fc.report(c))
        sys.exit(1 if c.errors else 0)
    if cmd == "keys":
        for combo, command, _ in fc.load().keys:
            print(f"{combo:<26} {command}")
        return
    if cmd in ("get", "set"):
        c = fc.load()
        if len(a) < (2 if cmd == "get" else 3):
            sys.exit(f"fate {cmd}: which row?  like: fate {cmd} Brightness" + (" 40" if cmd == "set" else ""))
        r = find_row(c, a[1])
        if r is None:
            sys.exit(f"fate: no row called {a[1]}")
        if cmd == "get":
            ok, out = run(r.read, r.admin, 8) if r.read else (False, "this row has no read command")
        else:
            ok, out = run(r.run if r.kind == "action" else fc.fill(r.set, a[2]), r.admin, 60)
        print(out.strip())
        sys.exit(0 if ok else 1)
    if cmd in ("-h", "--help", "help"):
        print(__doc__)
        return
    word = "fate " + " ".join(a[1:]) if cmd == "fate" else (cmd if cmd in ("menu", "slumber", "hide") else "fate " + " ".join(a))
    try:
        send(word.strip())
    except OSError:
        subprocess.Popen([sys.executable, os.path.abspath(__file__), "--daemon"], start_new_session=True)
        for _ in range(40):
            time.sleep(0.25)
            try:
                send(word.strip())
                return
            except OSError:
                pass
        sys.exit("fate: couldn't start")


if __name__ == "__main__":
    main()
