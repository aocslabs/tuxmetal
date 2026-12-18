// SPDX-License-Identifier: MIT
// rEFInd-style chooser shown before the login manager. Any display/input failure exits 0 so Linux still boots.
// uke-bootmenu | --preview FILE.png | --self-test
#include <cairo/cairo.h>
#include <drm/drm_fourcc.h>
#include <linux/input.h>
#include <xf86drm.h>
#include <xf86drmMode.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cassert>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace fs = std::filesystem;

enum Choice { LINUX, ANDROID, POWEROFF };
constexpr int COUNT = 3;
static const char *const names[COUNT] = {"Linux", "Android", "Matikan"};
static const char *const state_file = "/var/lib/uke-bootmenu/last";

struct Menu {
    int sel = LINUX, left = 10, done = -1;   // left < 0: countdown cancelled by user input
    void move(int d) { left = -1; sel = (sel + d + COUNT) % COUNT; }
    void key(int code) {
        if (code == KEY_VOLUMEUP || code == KEY_LEFT || code == KEY_UP) move(-1);
        else if (code == KEY_VOLUMEDOWN || code == KEY_RIGHT || code == KEY_DOWN) move(1);
        else if (code == KEY_POWER || code == KEY_ENTER) done = sel;
    }
    void tick() { if (left > 0 && --left == 0) done = sel; }
    void tap(int item) { if (item >= 0 && item < COUNT) { sel = item; done = item; } }
};

struct Box { double x, y, w, h; };
static Box box(int i, double W, double H) {
    const double s = std::min(W, H) * .26, gap = s * .22;
    return {(W - COUNT * s - (COUNT - 1) * gap) / 2 + i * (s + gap), H / 2 - s / 2, s, s};
}
static int hit(double x, double y, double W, double H) {
    for (int i = 0; i < COUNT; ++i) {
        const auto b = box(i, W, H);
        if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i;
    }
    return -1;
}

static void text(cairo_t *c, const std::string &s, double cx, double y, double size, double alpha) {
    cairo_text_extents_t e;
    cairo_set_font_size(c, size);
    cairo_text_extents(c, s.c_str(), &e);
    cairo_set_source_rgba(c, .93, .95, .98, alpha);
    cairo_move_to(c, cx - e.width / 2 - e.x_bearing, y);
    cairo_show_text(c, s.c_str());
}
static void icon(cairo_t *c, int i, const Box &b) {
    const double cx = b.x + b.w / 2, cy = b.y + b.h / 2, r = b.w * .24;
    cairo_set_line_width(c, b.w * .045);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    if (i == LINUX) {            // terminal prompt
        cairo_set_source_rgb(c, .40, .78, 1);
        cairo_move_to(c, cx - r, cy - r * .8); cairo_line_to(c, cx - r * .1, cy); cairo_line_to(c, cx - r, cy + r * .8); cairo_stroke(c);
        cairo_move_to(c, cx + r * .15, cy + r * .8); cairo_line_to(c, cx + r, cy + r * .8); cairo_stroke(c);
    } else if (i == ANDROID) {   // robot head
        cairo_set_source_rgb(c, .24, .86, .52);
        cairo_arc(c, cx, cy + r * .6, r, M_PI, 2 * M_PI); cairo_close_path(c); cairo_fill(c);
        for (int s : {-1, 1}) { cairo_move_to(c, cx + s * r * .5, cy - r * .2); cairo_line_to(c, cx + s * r * .85, cy - r * .85); cairo_stroke(c); }
        cairo_set_source_rgb(c, .08, .10, .14);
        for (int s : {-1, 1}) { cairo_arc(c, cx + s * r * .42, cy + r * .15, r * .1, 0, 2 * M_PI); cairo_fill(c); }
    } else {                     // power
        cairo_set_source_rgb(c, 1, .45, .42);
        cairo_arc(c, cx, cy, r * .9, -M_PI / 3, 4 * M_PI / 3); cairo_stroke(c);
        cairo_move_to(c, cx, cy - r * 1.1); cairo_line_to(c, cx, cy - r * .1); cairo_stroke(c);
    }
}
static void draw(cairo_t *c, double W, double H, const Menu &m, const std::string &note) {
    const double u = std::min(W, H);
    cairo_set_source_rgb(c, .055, .065, .09);
    cairo_paint(c);
    cairo_select_font_face(c, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    for (int i = 0; i < COUNT; ++i) {
        const auto b = box(i, W, H);
        const double r = b.w * .14;
        cairo_new_path(c);
        cairo_arc(c, b.x + b.w - r, b.y + r, r, -M_PI / 2, 0); cairo_arc(c, b.x + b.w - r, b.y + b.h - r, r, 0, M_PI / 2);
        cairo_arc(c, b.x + r, b.y + b.h - r, r, M_PI / 2, M_PI); cairo_arc(c, b.x + r, b.y + r, r, M_PI, 3 * M_PI / 2);
        cairo_close_path(c);
        const double fill = i == m.sel ? .20 : .10;
        cairo_set_source_rgb(c, fill, fill + .02, fill + .06);
        cairo_fill_preserve(c);
        cairo_set_line_width(c, u * .004);
        cairo_set_source_rgba(c, .40, .78, 1, i == m.sel ? 1 : 0);
        cairo_stroke(c);
        icon(c, i, b);
        text(c, names[i], b.x + b.w / 2, b.y + b.h + u * .055, u * .034, i == m.sel ? 1 : .65);
    }
    std::string line = !note.empty() ? note
        : m.done == ANDROID ? "Memulai ulang ke Android..." : m.done == LINUX ? "Memulai Linux..." : m.done == POWEROFF ? "Mematikan..."
        : m.left > 0 ? std::string(names[m.sel]) + " dalam " + std::to_string(m.left) + " detik" : "";
    text(c, line, W / 2, H * .80, u * .028, .9);
    text(c, "Volume: pindah    Power: pilih    atau sentuh ikon", W / 2, H * .93, u * .022, .6);
}

static int self_test() {
    Menu m; m.key(KEY_VOLUMEDOWN); assert(m.sel == ANDROID && m.left == -1 && m.done == -1);
    m.tick(); assert(m.done == -1);                                    // countdown stays cancelled
    m.key(KEY_VOLUMEUP); m.key(KEY_VOLUMEUP); assert(m.sel == POWEROFF); // wraps
    m.key(KEY_POWER); assert(m.done == POWEROFF);
    Menu t; t.left = 2; t.tick(); assert(t.done == -1); t.tick(); assert(t.done == LINUX);
    for (auto [W, H] : {std::pair{3200., 2136.}, {2136., 3200.}}) {
        for (int i = 0; i < COUNT; ++i) {
            const auto b = box(i, W, H);
            assert(b.x >= 0 && b.x + b.w <= W && hit(b.x + b.w / 2, b.y + b.h / 2, W, H) == i);
        }
        assert(hit(1, 1, W, H) == -1);
    }
    puts("self-test ok");
    return 0;
}

struct Screen {
    int fd = -1; uint32_t crtc = 0, conn = 0, fb = 0; drmModeModeInfo mode{};
    cairo_surface_t *surface = nullptr; cairo_t *cr = nullptr; uint8_t *map = nullptr; uint32_t pitch = 0; double W = 0, H = 0;
    int rot = 0;                               // clockwise quarter turns, UKE_MENU_ROTATE
    bool open_card() {
        for (int i = 0; i < 4; ++i) {
            const int f = open(("/dev/dri/card" + std::to_string(i)).c_str(), O_RDWR | O_CLOEXEC);
            if (f < 0) continue;
            if (auto *r = drmModeGetResources(f)) {
                for (int k = 0; k < r->count_connectors; ++k) {
                    auto *c = drmModeGetConnector(f, r->connectors[k]);
                    if (c && c->connector_type == DRM_MODE_CONNECTOR_DSI && c->connection == DRM_MODE_CONNECTED && c->count_modes) {
                        mode = c->modes[0];
                        for (int n = 0; n < c->count_modes; ++n) if (c->modes[n].type & DRM_MODE_TYPE_PREFERRED) { mode = c->modes[n]; break; }
                        for (int e = 0; e < c->count_encoders && !crtc; ++e) if (auto *en = drmModeGetEncoder(f, c->encoders[e])) {
                            for (int q = 0; q < r->count_crtcs; ++q) if (en->possible_crtcs & (1u << q)) { crtc = en->crtc_id ? en->crtc_id : r->crtcs[q]; break; }
                            drmModeFreeEncoder(en);
                        }
                        conn = c->connector_id;
                    }
                    if (c) drmModeFreeConnector(c);
                }
                drmModeFreeResources(r);
            }
            if (conn && crtc) { fd = f; return true; }
            close(f);
        }
        return false;
    }
    bool init() {
        for (int t = 0; t < 60 && !open_card(); ++t) usleep(250000);
        if (fd < 0) { fputs("no connected internal panel\n", stderr); return false; }
        drmSetMaster(fd);
        drm_mode_create_dumb d{}; d.width = mode.hdisplay; d.height = mode.vdisplay; d.bpp = 32;
        if (drmIoctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &d)) return perror("dumb"), false;
        const uint32_t h[4] = {d.handle}, p[4] = {d.pitch}, o[4] = {};
        if (drmModeAddFB2(fd, d.width, d.height, DRM_FORMAT_XRGB8888, h, p, o, &fb, 0)) return perror("addfb"), false;
        drm_mode_map_dumb md{}; md.handle = d.handle;
        if (drmIoctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &md)) return perror("map"), false;
        map = static_cast<uint8_t *>(mmap(nullptr, d.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, md.offset));
        if (map == MAP_FAILED) return perror("mmap"), false;
        pitch = d.pitch;
        surface = cairo_image_surface_create(CAIRO_FORMAT_RGB24, d.width, d.height);
        cr = cairo_create(surface);
        rot = getenv("UKE_MENU_ROTATE") ? atoi(getenv("UKE_MENU_ROTATE")) & 3 : 0;
        W = rot & 1 ? d.height : d.width; H = rot & 1 ? d.width : d.height;
        if (rot == 1) cairo_translate(cr, d.width, 0);
        if (rot == 2) cairo_translate(cr, d.width, d.height);
        if (rot == 3) cairo_translate(cr, 0, d.height);
        cairo_rotate(cr, rot * M_PI / 2);
        return true;
    }
    bool show(const Menu &m, const std::string &note) {
        draw(cr, W, H, m, note);
        cairo_surface_flush(surface);
        const auto *src = cairo_image_surface_get_data(surface);
        const int stride = cairo_image_surface_get_stride(surface);
        for (int y = 0; y < mode.vdisplay; ++y) memcpy(map + size_t(y) * pitch, src + size_t(y) * stride, size_t(mode.hdisplay) * 4);
        // ponytail: full SetCrtc per redraw; redraws are rare (key press / once a second)
        if (drmModeSetCrtc(fd, crtc, fb, 0, 0, &conn, 1, &mode)) return perror("setcrtc"), false;
        return true;
    }
    void raw_to_ui(double nx, double ny, double &x, double &y) const {   // nx,ny: 0..1 in panel orientation
        switch (rot) {
            case 1: x = ny * W; y = (1 - nx) * H; break;
            case 2: x = (1 - nx) * W; y = (1 - ny) * H; break;
            case 3: x = (1 - ny) * W; y = nx * H; break;
            default: x = nx * W; y = ny * H;
        }
    }
};
struct Input { int fd; bool touch; input_absinfo ax{}, ay{}; double x = -1, y = -1; };

static std::vector<Input> inputs() {
    std::vector<Input> v;
    for (int i = 0; i < 32; ++i) {
        const int f = open(("/dev/input/event" + std::to_string(i)).c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (f < 0) continue;
        unsigned char k[KEY_MAX / 8 + 1] = {}, p[INPUT_PROP_MAX / 8 + 1] = {};
        ioctl(f, EVIOCGBIT(EV_KEY, sizeof k), k); ioctl(f, EVIOCGPROP(sizeof p), p);
        auto has = [](const unsigned char *b, int n) { return bool(b[n / 8] >> (n % 8) & 1); };
        Input in{f, false};
        in.touch = has(k, BTN_TOUCH) && has(p, INPUT_PROP_DIRECT) && !ioctl(f, EVIOCGABS(ABS_MT_POSITION_X), &in.ax) &&
                   !ioctl(f, EVIOCGABS(ABS_MT_POSITION_Y), &in.ay) && in.ax.maximum > in.ax.minimum && in.ay.maximum > in.ay.minimum;
        if (!in.touch && !has(k, KEY_VOLUMEUP) && !has(k, KEY_VOLUMEDOWN) && !has(k, KEY_POWER) && !has(k, KEY_ENTER)) { close(f); continue; }
        ioctl(f, EVIOCGRAB, 1);              // keeps logind from acting on the power key; released on close
        v.push_back(in);
    }
    return v;
}
static bool ok(const char *cmd) { return std::system(cmd) == 0; }

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--self-test")) return self_test();
    if (argc == 3 && !strcmp(argv[1], "--preview")) {
        auto *s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 3200, 2136); auto *c = cairo_create(s);
        draw(c, 3200, 2136, Menu{}, ""); return cairo_surface_write_to_png(s, argv[2]) != CAIRO_STATUS_SUCCESS;
    }
    Menu m; std::string note;
    { std::ifstream f(state_file); int last = -1; if (f >> last && (last == LINUX || last == ANDROID)) m.sel = last; }
    Screen s;
    if (!s.init() || !s.show(m, note)) return 0;
    auto in = inputs();
    if (in.empty()) m.left = 5;
    auto next = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    for (;;) {
        std::vector<pollfd> p; for (auto &i : in) p.push_back({i.fd, POLLIN, 0});
        const auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(next - std::chrono::steady_clock::now()).count();
        poll(p.data(), p.size(), int(std::max<long long>(0, wait)));
        bool dirty = false;
        for (auto &i : in) {
            input_event e;
            while (read(i.fd, &e, sizeof e) == sizeof e) {
                if (i.touch && e.type == EV_ABS && e.code == ABS_MT_POSITION_X) i.x = double(e.value - i.ax.minimum) / (i.ax.maximum - i.ax.minimum);
                else if (i.touch && e.type == EV_ABS && e.code == ABS_MT_POSITION_Y) i.y = double(e.value - i.ay.minimum) / (i.ay.maximum - i.ay.minimum);
                else if (e.type == EV_KEY && e.code == BTN_TOUCH && !e.value && i.x >= 0 && i.y >= 0) {  // act on release
                    double x, y; s.raw_to_ui(i.x, i.y, x, y); m.left = -1; m.tap(hit(x, y, s.W, s.H)); i.x = i.y = -1; dirty = true;
                } else if (e.type == EV_KEY && e.value == 1) { m.key(e.code); dirty = true; }
            }
        }
        if (std::chrono::steady_clock::now() >= next) { next += std::chrono::seconds(1); if (m.left > 0) { m.tick(); dirty = true; } }
        if (m.done < 0) { if (dirty && !s.show(m, note)) return 0; continue; }
        note.clear();
        s.show(m, note);
        if (m.done != POWEROFF) { std::error_code ec; fs::create_directories(fs::path(state_file).parent_path(), ec); std::ofstream(state_file) << m.done; }
        if (m.done == LINUX) return 0;
        if (m.done == POWEROFF ? ok("systemctl poweroff --no-block") : ok("/usr/local/sbin/uke-slot a && systemctl reboot --no-block")) { pause(); return 0; }
        note = "Gagal. Lihat: journalctl -u uke-bootmenu"; m.done = -1; m.left = -1; m.sel = LINUX;
        if (!s.show(m, note)) return 0;
    }
}
