#include "TrailLoader.hpp"

#include <cstdio>
#include <vector>

#include "Knots.hpp"
#include "TrailRibbon.hpp"

// Alturas do terreno antes de qualquer pista o aplanar
static std::vector<float> originalHeights;

static void restoreTerrain(Terrain& terrain) {
    if (originalHeights.empty()) {
        // Primeira vez: guarda as alturas sem as alterar
        terrain.editHeights([](float, float, float y) {
            originalHeights.push_back(y);
            return y;
        });
        return;
    }
    size_t i = 0;
    terrain.editHeights([&i](float, float, float) {
        return originalHeights[i++];
    });
}

void loadTrail(int choice, Terrain& terrain, GLuint normalsProgram,
               NaturalCubicSpline3D& terrainSpline, Vegetation& vegetation,
               GroundCover& groundCover, GLuint groundCoverProgram,
               bool& groundCoverLoaded, GLuint trailVBO, int& linePoints) {
    const std::vector<Point3D> knots = GetKnots(choice);

    // 1. Terreno: repor, aplanar debaixo da pista e recalcular as normais
    restoreTerrain(terrain);
    flattenTerrainUnderTrail(knots, terrain);
    if (!terrain.calculateNormals(normalsProgram)) {
        std::fprintf(stderr, "Falha ao calcular as normais do terreno\n");
    }

    // 2. Amostrar a spline e usar a altura do terreno
    NaturalCubicSpline3D originalSpline;
    originalSpline.BuildSpline(knots);

    std::vector<Point3D> curvePoints;
    const float margin = 0.02f;
    const float originalMaxT = originalSpline.GetMaxT();
    const int samples = 2000;
    for (int i = 0; i <= samples; ++i) {
        const float t = (static_cast<float>(i) / samples) * originalMaxT;
        Point3D point = originalSpline.Evaluate(t);
        point.y = terrain.getHeight(point.x, point.z) + margin;
        curvePoints.push_back(point);
    }

    // 3. Suavizar as alturas (sempre sobre a mesma distancia)
    const int smoothRadius = static_cast<int>(samples * 0.3f / originalMaxT);
    const std::vector<Point3D> original = curvePoints;
    const int count = static_cast<int>(curvePoints.size());
    for (int i = 0; i < count; ++i) {
        float sum = 0.0f;
        int used = 0;
        for (int j = i - smoothRadius; j <= i + smoothRadius; ++j) {
            if (j >= 0 && j < count) {
                sum += original[j].y;
                ++used;
            }
        }
        curvePoints[i].y = sum / used;
    }
    terrainSpline = NaturalCubicSpline3D();
    terrainSpline.BuildSpline(curvePoints);

    // 4. Fita de terra, arvores e vegetacao rasteira
    static bool ribbonCreated = false;
    if (ribbonCreated) {
        cleanupTrailRibbon();
    }
    initTrailRibbon(terrainSpline, terrain);
    ribbonCreated = true;

    if (!vegetation.load(terrain, terrainSpline)) {
        std::fprintf(stderr, "Falha ao criar a vegetacao do terreno\n");
    }
    groundCoverLoaded =
        groundCoverProgram != 0 && groundCover.load(terrain, terrainSpline);
    if (!groundCoverLoaded) {
        std::fprintf(stderr, "Falha ao carregar a vegetacao rasteira\n");
    }

    // 5. Linha verde da vista panoramica
    glBindBuffer(GL_ARRAY_BUFFER, trailVBO);
    glBufferData(GL_ARRAY_BUFFER, curvePoints.size() * sizeof(Point3D),
                 curvePoints.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    linePoints = static_cast<int>(curvePoints.size());
}
