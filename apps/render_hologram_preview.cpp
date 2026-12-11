#include "holocockpit/hologram/volumetric_hologram.hpp"
#include <fstream>
#include <vector>
#include <iostream>
#include <algorithm>
#include <cmath>

using namespace holocockpit::core;
using namespace holocockpit::hologram;

struct RGB { uint8_t r{0}, g{0}, b{0}; };

class VolumetricRenderer {
public:
    int W, H;
    std::vector<double> r_buf, g_buf, b_buf; // Yuksek dinamik aralikli (HDR) isik tamponu

    VolumetricRenderer(int w, int h) : W(w), H(h), r_buf(w*h, 5.0), g_buf(w*h, 9.0), b_buf(w*h, 16.0) {}

    void addLight(int x, int y, double r, double g, double b, double weight = 1.0) {
        if (x >= 0 && x < W && y >= 0 && y < H) {
            size_t idx = y * W + x;
            r_buf[idx] += r * weight;
            g_buf[idx] += g * weight;
            b_buf[idx] += b * weight;
        }
    }

    // Yumusak optik parlama (Bloom) ile isik noktasi cizer
    void drawGlowPoint(double cx, double cy, double radius, double r, double g, double b, double intensity = 1.0) {
        int rad = static_cast<int>(std::ceil(radius * 2.5));
        int ix = static_cast<int>(std::round(cx));
        int iy = static_cast<int>(std::round(cy));
        for (int dy = -rad; dy <= rad; ++dy) {
            for (int dx = -rad; dx <= rad; ++dx) {
                double d2 = (dx*dx + dy*dy) / (radius * radius);
                if (d2 <= 6.25) {
                    double falloff = std::exp(-d2 * 1.4) * intensity;
                    addLight(ix + dx, iy + dy, r, g, b, falloff);
                }
            }
        }
    }

    // Lazer isini cizgisi (Anti-aliased volumetric line)
    void drawHoloLine(double x0, double y0, double x1, double y1, double r, double g, double b, double intensity = 0.65, double thickness = 1.3) {
        double dist = std::hypot(x1 - x0, y1 - y0);
        int steps = std::max(1, static_cast<int>(dist * 1.2));
        for (int i = 0; i <= steps; ++i) {
            double t = static_cast<double>(i) / steps;
            drawGlowPoint(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, thickness, r, g, b, intensity);
        }
    }

    bool savePNG(const std::string& png_path) const {
        std::vector<RGB> out_img(W * H);
        for (int i = 0; i < W * H; ++i) {
            // ACES Filmic Tone Mapping (Gercek lazer parlakligi icin)
            auto tonemap = [](double v) -> uint8_t {
                v = std::max(0.0, v / 255.0);
                double mapped = (v * (2.51 * v + 0.03)) / (v * (2.43 * v + 0.59) + 0.14);
                return static_cast<uint8_t>(std::clamp(mapped * 255.0, 0.0, 255.0));
            };
            out_img[i] = {tonemap(r_buf[i]), tonemap(g_buf[i]), tonemap(b_buf[i])};
        }
        std::ofstream out("temp_holo.ppm", std::ios::binary);
        out << "P6\n" << W << " " << H << "\n255\n";
        out.write(reinterpret_cast<const char*>(out_img.data()), out_img.size() * 3);
        out.close();
        std::string cmd = "sips -s format png temp_holo.ppm --out " + png_path + " >/dev/null 2>&1 && rm -f temp_holo.ppm";
        return std::system(cmd.c_str()) == 0;
    }
};

int main() {
    const int W = 1100, H = 820;
    VolumetricRenderer ren(W, H);

    // 1. Arka Planda Perspektif 3B Kokpit Izgarasi (Spatial Floor Grid)
    for (int i = -10; i <= 10; ++i) {
        double x0 = W * 0.5 + i * 35.0;
        double x1 = W * 0.5 + i * 95.0;
        ren.drawHoloLine(x0, H * 0.62, x1, H * 0.92, 0, 90, 140, 0.18, 1.0);
    }
    for (int j = 0; j <= 6; ++j) {
        double t = j / 6.0;
        double y = H * (0.62 + 0.30 * t * t);
        double half_w = 350.0 + 600.0 * t;
        ren.drawHoloLine(W * 0.5 - half_w, y, W * 0.5 + half_w, y, 0, 90, 140, 0.18, 1.0);
    }

    // 2. Konsol Projektor Tabani ve Yukari Yukselen Volümetrik Lazer Isik Konisi
    double base_x = W * 0.5, base_y = H * 0.78;
    for (int b = -45; b <= 45; ++b) {
        double top_x = W * 0.5 + b * 4.2;
        double top_y = H * 0.36;
        double alpha = (1.0 - std::abs(b) / 46.0) * 0.08;
        ren.drawHoloLine(base_x + b * 1.4, base_y, top_x, top_y, 0, 180, 255, alpha, 2.2);
    }
    // Konsol projeksiyon halkalari
    for (int a = 0; a < 360; a += 2) {
        double rad = a * M_PI / 180.0;
        ren.drawGlowPoint(base_x + std::cos(rad) * 110.0, base_y + std::sin(rad) * 26.0, 1.8, 0, 220, 255, 0.75);
        ren.drawGlowPoint(base_x + std::cos(rad) * 75.0,  base_y + std::sin(rad) * 17.0, 1.4, 255, 190, 40, 0.65);
    }

    // 3. Havada Suzulen 3B Geodezik Hologram Kuresi (Kesintisiz Lazer Cizgileri + Rota Vektoru)
    Quaternion rot = Quaternion::fromAxisAngle({1.0, 0.0, 0.0}, 0.34) * Quaternion::fromAxisAngle({0.0, 1.0, 0.0}, 0.45);
    auto project3D = [&](Vec3 p) -> std::pair<double, double> {
        Vec3 r = rot.rotate(p);
        double z_cam = r.z + 0.75;
        return {W * 0.5 + (r.x / z_cam) * 1550.0, H * 0.37 - (r.y / z_cam) * 1550.0};
    };

    const double R = 0.135;
    // Enlem halkalari
    for (int lat = -5; lat <= 5; ++lat) {
        double phi = (lat / 5.5) * (M_PI * 0.48);
        double rr = R * std::cos(phi);
        double yy = R * std::sin(phi);
        for (int s = 0; s < 48; ++s) {
            double t0 = (s / 48.0) * 2.0 * M_PI;
            double t1 = ((s + 1) / 48.0) * 2.0 * M_PI;
            auto p0 = project3D({rr * std::cos(t0), yy, rr * std::sin(t0)});
            auto p1 = project3D({rr * std::cos(t1), yy, rr * std::sin(t1)});
            ren.drawHoloLine(p0.first, p0.second, p1.first, p1.second, 0, 210, 255, 0.38, 1.1);
        }
    }
    // Boylam yaylari
    for (int lon = 0; lon < 12; ++lon) {
        double theta = (lon / 12.0) * M_PI;
        for (int s = 0; s < 48; ++s) {
            double a0 = (s / 48.0) * 2.0 * M_PI;
            double a1 = ((s + 1) / 48.0) * 2.0 * M_PI;
            auto p0 = project3D({R * std::sin(a0) * std::cos(theta), R * std::cos(a0), R * std::sin(a0) * std::sin(theta)});
            auto p1 = project3D({R * std::sin(a1) * std::cos(theta), R * std::cos(a1), R * std::sin(a1) * std::sin(theta)});
            ren.drawHoloLine(p0.first, p0.second, p1.first, p1.second, 0, 190, 255, 0.32, 1.0);
        }
    }

    // Kure uzerinde parlayan 3B Otonom Navigasyon Rotasi (Altin/Amber Lazer Yolu)
    for (int s = 0; s < 30; ++s) {
        double t0 = -0.6 + (s / 30.0) * 1.4;
        double t1 = -0.6 + ((s + 1) / 30.0) * 1.4;
        auto p0 = project3D({R * 1.02 * std::sin(t0), R * 1.02 * std::sin(t0 * 0.7), R * 1.02 * std::cos(t0)});
        auto p1 = project3D({R * 1.02 * std::sin(t1), R * 1.02 * std::sin(t1 * 0.7), R * 1.02 * std::cos(t1)});
        ren.drawHoloLine(p0.first, p0.second, p1.first, p1.second, 255, 200, 40, 0.95, 2.0);
    }

    // 4. Cift Katmanli Dis Telemetri & Radar Halkasi (Derece Centikli)
    for (int s = 0; s < 120; ++s) {
        double a0 = (s / 120.0) * 2.0 * M_PI;
        double a1 = ((s + 1) / 120.0) * 2.0 * M_PI;
        auto p0 = project3D({0.21 * std::cos(a0), 0.0, 0.21 * std::sin(a0)});
        auto p1 = project3D({0.21 * std::cos(a1), 0.0, 0.21 * std::sin(a1)});
        ren.drawHoloLine(p0.first, p0.second, p1.first, p1.second, 0, 255, 170, 0.65, 1.4);

        if (s % 5 == 0) {
            auto t_in  = project3D({0.195 * std::cos(a0), 0.0, 0.195 * std::sin(a0)});
            auto t_out = project3D({0.225 * std::cos(a0), 0.0, 0.225 * std::sin(a0)});
            ren.drawHoloLine(t_in.first, t_in.second, t_out.first, t_out.second, 255, 190, 30, 0.85, 1.5);
        }
    }

    // 5. Havada Suzulen 3 Dokunmatik Kontrol Paneli + Haptik Dokunma Dalgasi
    double btn_x[3] = {W * 0.33, W * 0.50, W * 0.67};
    double btn_y = H * 0.64;
    for (int i = 0; i < 3; ++i) {
        bool active = (i == 1); // Ortadaki 3D Radar butonuna dokunulmus!
        double cr = active ? 255 : 0;
        double cg = active ? 200 : 220;
        double cb = active ? 50  : 255;

        // Cift halkali 3B sanal buton
        for (int a = 0; a < 360; a += 3) {
            double rad = a * M_PI / 180.0;
            ren.drawGlowPoint(btn_x[i] + std::cos(rad) * 34.0, btn_y + std::sin(rad) * 14.0, 1.5, cr, cg, cb, 0.85);
            if (active) {
                // Ultrasonik haptik dokunma dalga halkasi (Ripple)
                ren.drawGlowPoint(btn_x[i] + std::cos(rad) * 52.0, btn_y + std::sin(rad) * 22.0, 1.2, 255, 220, 100, 0.55);
            }
        }
        ren.drawGlowPoint(btn_x[i], btn_y, active ? 7.0 : 5.0, cr, cg, cb, 1.0);
    }

    // 6. Sagdan Uzanan 3B El Iskeleti (Hand Skeleton) ve Isaret Parmagi Dokunusu
    std::vector<std::pair<double, double>> finger_joints = {
        {W * 0.82, H * 0.80}, // Bilek (Wrist)
        {W * 0.72, H * 0.73}, // Avuc ici (MCP)
        {W * 0.63, H * 0.68}, // Orta eklem (PIP)
        {W * 0.56, H * 0.655},// Uc eklem (DIP)
        {btn_x[1], btn_y}     // Isaret parmagi ucu -> Tam sanal butona dokunuyor!
    };
    for (size_t k = 0; k + 1 < finger_joints.size(); ++k) {
        ren.drawHoloLine(finger_joints[k].first, finger_joints[k].second,
                         finger_joints[k+1].first, finger_joints[k+1].second,
                         120, 240, 255, 0.85, 2.0);
        ren.drawGlowPoint(finger_joints[k].first, finger_joints[k].second, 4.5, 200, 250, 255, 0.95);
    }
    // Diger parmak iskelet hatlari (Estetik 3B el silueti)
    ren.drawHoloLine(W * 0.72, H * 0.73, W * 0.65, H * 0.76, 80, 200, 240, 0.45, 1.5);
    ren.drawHoloLine(W * 0.65, H * 0.76, W * 0.60, H * 0.78, 80, 200, 240, 0.45, 1.5);
    ren.drawHoloLine(W * 0.74, H * 0.75, W * 0.68, H * 0.80, 80, 200, 240, 0.35, 1.3);

    // Parmak ucu dokunma parlama patlamasi (Touch Contact Spark)
    ren.drawGlowPoint(btn_x[1], btn_y, 11.0, 255, 240, 180, 1.0);

    ren.savePNG("assets/hologram_preview.png");
    std::cout << "Yuksek cozunurluklu Volümetrik Kokpit Hologrami ve 3B El Dokunusu render edildi!\n";
    return 0;
}
