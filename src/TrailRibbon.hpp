#ifndef TRAIL_RIBBON_HPP
#define TRAIL_RIBBON_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "Trail.hpp"
#include "Terrain.h"
#include "Fog.hpp"

// Pista do trilho: uma fita de triangulos com textura, assente no terreno.
void initTrailRibbon(const NaturalCubicSpline3D& spline, const Terrain& terrain);
void drawTrailRibbon(const glm::mat4& viewProjection,
                     const glm::vec3& cameraPosition,
                     const FogSettings& fog);
void cleanupTrailRibbon();

void flattenTerrainUnderTrail(const std::vector<Point3D>& knots, Terrain& terrain);

#endif
