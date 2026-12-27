#include "Trail.hpp"
#include <cmath>
#include <algorithm>
#include <iterator>

// --- Parametric1DSpline ---

void Parametric1DSpline::Build(const std::vector<float>& t_params, const std::vector<float>& values) {
    n = t_params.size();
    if (n < 2) return;

    t_vec = t_params;
    val_vec = values;
    a.resize(n);
    b.resize(n - 1);
    c.resize(n);
    d.resize(n - 1);

    for (size_t i = 0; i < n; ++i) {
        a[i] = val_vec[i];
    }

    std::vector<float> h(n - 1);
    for (size_t i = 0; i < n - 1; ++i) {
        h[i] = t_vec[i + 1] - t_vec[i];
    }

    std::vector<float> alpha(n - 1, 0.0f);
    for (size_t i = 1; i < n - 1; ++i) {
        alpha[i] = (3.0f / h[i]) * (a[i + 1] - a[i]) - (3.0f / h[i - 1]) * (a[i] - a[i - 1]);
    }

    std::vector<float> l(n, 1.0f), mu(n, 0.0f), z(n, 0.0f);
    for (size_t i = 1; i < n - 1; ++i) {
        l[i] = 2.0f * (t_vec[i + 1] - t_vec[i - 1]) - h[i - 1] * mu[i - 1];
        mu[i] = h[i] / l[i];
        z[i] = (alpha[i] - h[i - 1] * z[i - 1]) / l[i];
    }

    c[n - 1] = 0.0f;
    for (int i = static_cast<int>(n) - 2; i >= 0; --i) {
        c[i] = z[i] - mu[i] * c[i + 1];
        b[i] = (a[i + 1] - a[i]) / h[i] - h[i] * (c[i + 1] + 2.0f * c[i]) / 3.0f;
        d[i] = (c[i + 1] - c[i]) / (3.0f * h[i]);
    }
}

float Parametric1DSpline::Evaluate(float t_val) const {
    if (n < 2) return 0.0f;

    auto it = std::upper_bound(t_vec.begin(), t_vec.end(), t_val);
    size_t idx = (it == t_vec.begin()) ? 0 : std::distance(t_vec.begin(), it) - 1;
    if (idx >= n - 1) idx = n - 2;

    float dt = t_val - t_vec[idx];
    return a[idx] + b[idx] * dt + c[idx] * dt * dt + d[idx] * dt * dt * dt;
}

// --- NaturalCubicSpline3D ---

void NaturalCubicSpline3D::BuildSpline(const std::vector<Point3D>& points) {
    size_t n = points.size();
    if (n < 2) return;

    std::vector<float> t_params(n, 0.0f);
    std::vector<float> x_vals(n), y_vals(n), z_vals(n);

    x_vals[0] = points[0].x;
    y_vals[0] = points[0].y;
    z_vals[0] = points[0].z;

    for (size_t i = 1; i < n; ++i) {
        float dx = points[i].x - points[i - 1].x;
        float dy = points[i].y - points[i - 1].y;
        float dz = points[i].z - points[i - 1].z;
        t_params[i] = t_params[i - 1] + std::sqrt(dx * dx + dy * dy + dz * dz);
        x_vals[i] = points[i].x;
        y_vals[i] = points[i].y;
        z_vals[i] = points[i].z;
    }

    maxT = t_params.back();

    splineX.Build(t_params, x_vals);
    splineY.Build(t_params, y_vals);
    splineZ.Build(t_params, z_vals);
}

Point3D NaturalCubicSpline3D::Evaluate(float t_val) const {
    return { splineX.Evaluate(t_val), splineY.Evaluate(t_val), splineZ.Evaluate(t_val) };
}

float NaturalCubicSpline3D::GetMaxT() const {
    return maxT;
}