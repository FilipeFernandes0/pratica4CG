#ifndef TRAIL_HPP
#define TRAIL_HPP

#include <vector>
#include <cstddef>

struct Point3D {
    float x, y, z;
};

class Parametric1DSpline {
private:
    std::vector<float> t_vec, val_vec, a, b, c, d;
    size_t n = 0;

public:
    void Build(const std::vector<float>& t_params, const std::vector<float>& values);
    float Evaluate(float t_val) const;
};

class NaturalCubicSpline3D {
private:
    Parametric1DSpline splineX, splineY, splineZ;
    float maxT = 0.0f;

public:
    void BuildSpline(const std::vector<Point3D>& points);
    Point3D Evaluate(float t_val) const;
    float GetMaxT() const;
};

#endif