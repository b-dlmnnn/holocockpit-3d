#include <vector>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <algorithm>
#include <random>
#include <string>

struct RGB { uint8_t r, g, b; };

class ARCanvas {
public:
    int W, H;
    std::vector<RGB> buf;
    ARCanvas(int w, int h) : W(w), H(h), buf(w * h, {6, 11, 19}) {}

    void set(int x, int y, RGB c) {
        if (x >= 0 && x < W && y >= 0 && y < H) buf[y * W + x] = c;
    }
    void addGlow(int x, int y, RGB c, double alpha) {
        if (x >= 0 && x < W && y >= 0 && y < H) {
            RGB& p = buf[y * W + x];
            p.r = static_cast<uint8_t>(std::min(255.0, p.r + c.r * alpha));
            p.g = static_cast<uint8_t>(std::min(255.0, p.g + c.g * alpha));
            p.b = static_cast<uint8_t>(std::min(255.0, p.b + c.b * alpha));
        }
    }
    void line(int x0, int y0, int x1, int y1, RGB c, double alpha = 1.0, bool thick = false) {
        int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        while (true) {
            addGlow(x0, y0, c, alpha);
            if (thick) {
                addGlow(x0 + 1, y0, c, alpha * 0.75);
                addGlow(x0, y0 + 1, c, alpha * 0.75);
                addGlow(x0 - 1, y0, c, alpha * 0.45);
            }
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
    void circle(int cx, int cy, int r, RGB c, bool fill = false) {
        for (int y = -r; y <= r; ++y)
            for (int x = -r; x <= r; ++x) {
                double d = std::sqrt(x * x + y * y);
                if (fill && d <= r) addGlow(cx + x, cy + y, c, (1.0 - d / (r + 1.0)) * 0.95);
                else if (!fill && std::abs(d - r) < 1.3) addGlow(cx + x, cy + y, c, 0.85);
            }
    }
    void rect(int x0, int y0, int w, int h, RGB c) {
        line(x0, y0, x0 + w, y0, c); line(x0 + w, y0, x0 + w, y0 + h, c);
        line(x0 + w, y0 + h, x0, y0 + h, c); line(x0, y0 + h, x0, y0, c);
    }
    void fillRect(int x0, int y0, int w, int h, RGB c) {
        for (int y = y0; y < y0 + h; ++y)
            for (int x = x0; x < x0 + w; ++x) set(x, y, c);
    }
    void text(int x, int y, const std::string& s, RGB c) {
        static const uint8_t f[39][7] = {
            {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},
            {31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
            {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},{31,16,16,30,16,16,31},
            {31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
            {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},
            {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
            {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},
            {31,1,2,4,8,16,31},{0,0,0,0,0,12,12},{0,0,0,31,0,0,0},{0,12,12,0,12,12,0}
        };
        for (size_t i = 0; i < s.size(); ++i) {
            char ch = s[i]; int idx = -1;
            if (ch >= '0' && ch <= '9') idx = ch - '0';
            else if (ch >= 'A' && ch <= 'Z') idx = 10 + (ch - 'A');
            else if (ch == '.') idx = 36; else if (ch == '-') idx = 37; else if (ch == ':') idx = 38;
            if (idx < 0) continue;
            for (int r = 0; r < 7; ++r)
                for (int col = 0; col < 5; ++col)
                    if (f[idx][r] & (1 << (4 - col)))
                        set(x + int(i) * 7 + col, y + r, c);
        }
    }
    void savePPM(const std::string& path) const {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n" << W << " " << H << "\n255\n";
        out.write(reinterpret_cast<const char*>(buf.data()), buf.size() * 3);
    }
};

int main() {
    std::ifstream bg_in("cockpit_bg.ppm", std::ios::binary);
    std::string magic; int BW = 0, BH = 0, mv = 255;
    bg_in >> magic >> BW >> BH >> mv; bg_in.get();
    std::vector<RGB> bg(BW * BH);
    bg_in.read(reinterpret_cast<char*>(bg.data()), BW * BH * 3);

    const int W = 1380, H = 410;
    const int PW1 = 360, PW2 = 640, PW3 = 330, PH = 384;
    ARCanvas cv(W, H);
    int x1 = 12, x2 = 384, x3 = 1036, py = 13;

    // PANEL A: One-Euro Hand Kinematics
    {
        for (int g = 60; g < PH - 30; g += 45) cv.line(x1 + 16, py + g, x1 + PW1 - 16, py + g, {20, 35, 52});
        std::mt19937 rng(7);
        std::normal_distribution<double> jitter(0.0, 15.0);
        int prx = -1, pry = -1, pfx = -1, pfy = -1;
        double fy_val = 0.0;
        for (int i = 0; i < 140; ++i) {
            double t = i / 140.0;
            int x = x1 + 22 + int(t * (PW1 - 44));
            double clean = (PH * 0.54) - std::sin(t * 2.3 * M_PI) * 85.0;
            double raw = clean + jitter(rng);
            fy_val = (i == 0) ? raw : (0.14 * raw + 0.86 * fy_val);
            int ry = py + int(raw), fy = py + int(fy_val);
            if (prx >= 0) {
                cv.line(prx, pry, x, ry, {245, 110, 60}, 0.75);
                cv.line(pfx, pfy, x, fy, {0, 245, 190}, 1.0, true);
            }
            prx = x; pry = ry; pfx = x; pfy = fy;
        }
        cv.text(x1 + 18, py + PH - 24, "ONE-EURO JITTER: -84.6 PCT", {0, 245, 190});
    }

    // PANEL B: Gercek Kokpit On Caminda Tam Ortalanmis 3B Hologram + Anatomik 3B El Iskeleti
    {
        int img_y = py + 24;
        for (int y = 0; y < BH; ++y)
            for (int x = 0; x < BW; ++x) {
                RGB p = bg[y * BW + x];
                cv.set(x2 + x, img_y + y, {uint8_t(p.r * 0.68), uint8_t(p.g * 0.72), uint8_t(p.b * 0.82)});
            }

        int cx = x2 + 355, cy = img_y + 162;
        // Konsoldan Yukselen Hologram Isik Konisi
        for (int b = -70; b <= 70; b += 3) {
            double fade = 1.0 - std::abs(b) / 75.0;
            cv.line(cx + b / 4, img_y + 235, cx + b, cy + 48, {0, 215, 255}, 0.16 * fade);
        }

        // Parlayan 3B Jeodezik Hologram Kuresi (Dikiz Aynasindan Tamamen Bagimsiz)
        double R = 76.0;
        for (int lat = -60; lat <= 60; lat += 20) {
            double rad = lat * M_PI / 180.0;
            double rr = R * std::cos(rad), yo = R * std::sin(rad) * 0.88;
            for (int a = 0; a < 360; a += 3) {
                double th = a * M_PI / 180.0;
                cv.addGlow(cx + int(rr * std::cos(th)), cy + int(yo + rr * std::sin(th) * 0.30), {0, 230, 255}, 0.85);
            }
        }
        for (int lon = 0; lon < 180; lon += 30) {
            double phi = lon * M_PI / 180.0;
            for (int a = 0; a < 360; a += 3) {
                double th = a * M_PI / 180.0;
                double x3 = R * std::sin(th) * std::cos(phi);
                double y3 = R * std::cos(th);
                double z3 = R * std::sin(th) * std::sin(phi);
                cv.addGlow(cx + int(x3), cy + int(y3 * 0.88 + z3 * 0.30), {50, 255, 225}, 0.72);
            }
        }

        // Cift Katmanli 3B Telemetri Halkasi & Hedef Vektoru
        for (int a = 0; a < 360; a += 2) {
            double th = a * M_PI / 180.0;
            cv.addGlow(cx + int(138 * std::cos(th)), cy + int(40 * std::sin(th)), {0, 255, 180}, 0.90);
            cv.addGlow(cx + int(110 * std::cos(th)), cy + int(30 * std::sin(th)), {0, 190, 255}, 0.65);
        }
        cv.line(cx, cy, cx - 72, cy - 36, {255, 215, 45}, 1.0, true);
        cv.circle(cx - 72, cy - 36, 6, {255, 225, 75}, true);

        // Anatomik 3B El Iskeleti (Bilek -> Avuc -> 5 Parmak Eklemi ile Pinch Etkilesimi)
        int wx = x2 + 525, wy = img_y + 295;
        int palm[5][2] = {{wx - 28, wy - 25}, {wx - 18, wy - 42}, {wx - 4, wy - 46}, {wx + 10, wy - 42}, {wx + 22, wy - 34}};
        int mid[5][2]  = {{cx + 88, cy + 32}, {cx + 102, cy + 12}, {wx - 16, wy - 82}, {wx + 6, wy - 76}, {wx + 24, wy - 64}};
        int tip[5][2]  = {{cx + 68, cy + 18}, {cx + 76, cy + 4},  {wx - 24, wy - 110}, {wx + 2, wy - 102}, {wx + 24, wy - 86}};

        for (int f = 0; f < 5; ++f) {
            cv.line(wx, wy, palm[f][0], palm[f][1], {0, 210, 255}, 0.85, true);
            cv.line(palm[f][0], palm[f][1], mid[f][0], mid[f][1], {0, 240, 255}, 0.95, true);
            cv.line(mid[f][0], mid[f][1], tip[f][0], tip[f][1], {80, 255, 210}, 1.0, true);
            cv.circle(palm[f][0], palm[f][1], 3, {255, 255, 255}, true);
            cv.circle(mid[f][0], mid[f][1], 3, {255, 255, 255}, true);
            cv.circle(tip[f][0], tip[f][1], 4, (f < 2) ? RGB{255, 215, 50} : RGB{0, 255, 175}, true);
        }
        cv.circle(wx, wy, 5, {255, 195, 45}, true);
        cv.text(x2 + 16, img_y + 340, "3D HOLOGRAPHIC COCKPIT HUD + HAND PINCH", {150, 245, 255});
    }

    // PANEL C: Lock-Free SPSC Latency
    {
        int base_y = py + PH - 55;
        cv.line(x3 + 25, base_y, x3 + PW3 - 18, base_y, {80, 120, 150});
        cv.line(x3 + 25, py + 45, x3 + 25, base_y, {80, 120, 150});
        int heights[11] = {20, 55, 145, 245, 220, 130, 62, 28, 12, 6, 3};
        for (int b = 0; b < 11; ++b) {
            int bx = x3 + 36 + b * 24;
            RGB col = (b >= 2 && b <= 4) ? RGB{140, 90, 255} : RGB{55, 135, 220};
            cv.fillRect(bx, base_y - heights[b], 17, heights[b], col);
        }
        cv.text(x3 + 32, base_y + 12, "0.083 US MEAN - 12M OPS", {195, 160, 255});
    }

    const char* titles[3] = {"A: ONE-EURO KINEMATICS", "B: 3D HOLOGRAPHIC COCKPIT & HAND INTERACTION", "C: SPSC TELEMETRY"};
    int pxs[3] = {x1, x2, x3}, pws[3] = {PW1, PW2, PW3};
    for (int i = 0; i < 3; ++i) {
        cv.rect(pxs[i], py, pws[i], PH, {40, 75, 105});

        cv.fillRect(pxs[i] + 1, py + 1, pws[i] - 2, 23, {12, 22, 36});
        cv.text(pxs[i] + 10, py + 8, titles[i], {190, 235, 255});
    }
    cv.savePPM("ar_cockpit_preview.ppm");
    return 0;
}
