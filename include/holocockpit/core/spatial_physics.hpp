#pragma once

#include <cmath>
#include <array>
#include <algorithm>

namespace holocockpit::core {

struct alignas(16) Vec3 {
    double x{0.0}, y{0.0}, z{0.0}, pad{0.0};

    constexpr Vec3() = default;
    constexpr Vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_), pad(0.0) {}

    constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }

    constexpr double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    constexpr Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    double norm() const { return std::sqrt(x * x + y * y + z * z); }
    Vec3 normalized() const {
        double n = norm();
        return (n > 1e-12) ? Vec3{x / n, y / n, z / n} : Vec3{0.0, 0.0, 0.0};
    }
};

struct Quaternion {
    double w{1.0}, x{0.0}, y{0.0}, z{0.0};

    static Quaternion fromAxisAngle(const Vec3& axis, double angle_rad) {
        Vec3 u = axis.normalized();
        double half = angle_rad * 0.5;
        double s = std::sin(half);
        return {std::cos(half), u.x * s, u.y * s, u.z * s};
    }

    Quaternion operator*(const Quaternion& q) const {
        return {
            w*q.w - x*q.x - y*q.y - z*q.z,
            w*q.x + x*q.w + y*q.z - z*q.y,
            w*q.y - x*q.z + y*q.w + z*q.x,
            w*q.z + x*q.y - y*q.x + z*q.w
        };
    }

    Quaternion normalized() const {
        double n = std::sqrt(w*w + x*x + y*y + z*z);
        return (n > 1e-12) ? Quaternion{w/n, x/n, y/n, z/n} : Quaternion{1.0, 0.0, 0.0, 0.0};
    }

    Vec3 rotate(const Vec3& v) const {
        Vec3 qv(x, y, z);
        Vec3 t = qv.cross(v) * 2.0;
        return v + (t * w) + qv.cross(t);
    }
};

class SpringDamper3D {
public:
    Vec3 position{0.0, 0.0, 0.0};
    Vec3 velocity{0.0, 0.0, 0.0};
    double stiffness{180.0};
    double damping{26.8};

    void step(const Vec3& target, double dt) {
        Vec3 displacement = position - target;
        Vec3 spring_force = displacement * (-stiffness);
        Vec3 damping_force = velocity * (-damping);
        Vec3 accel = spring_force + damping_force;

        velocity = velocity + accel * dt;
        position = position + velocity * dt;
    }
};

} // namespace holocockpit::core
