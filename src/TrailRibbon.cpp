#include "TrailRibbon.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include <glm/gtc/type_ptr.hpp>
#include "shader.hpp"
#include <common/model.hpp>   // TextureFromFile

static GLuint ribbonVAO = 0, ribbonVBO = 0, ribbonEBO = 0;
static GLuint ribbonProgram = 0, ribbonTexture = 0;
static GLint ribbonMvpLoc = -1;
static GLsizei ribbonIndexCount = 0;

struct RibbonVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;        // x: de um lado ao outro (0 a 1), y: ao longo da pista
};

void flattenTerrainUnderTrail(const std::vector<Point3D>& knots, Terrain& terrain) {
    const float flatRadius = 0.27f;    // ate aqui fica plano
    const float blendRadius = 0.35f;   // depois volta aos poucos ao original
    const float step = 0.03f;          // distancia entre amostras do trilho
    const int window = 40;             // amostras para cada lado na media

    NaturalCubicSpline3D spline;
    spline.BuildSpline(knots);
    const float maxT = spline.GetMaxT();

    // 1. Altura do trilho ao longo do percurso, suavizada
    std::vector<Point3D> path;
    for (float t = 0.0f; t <= maxT; t += step) {
        Point3D p = spline.Evaluate(t);
        p.y = terrain.getHeight(p.x, p.z);
        path.push_back(p);
    }
    const std::vector<Point3D> raw = path;
    const int count = static_cast<int>(path.size());
    for (int i = 0; i < count; ++i) {
        float sum = 0.0f;
        int used = 0;
        for (int j = std::max(i - window, 0); j <= std::min(i + window, count - 1); ++j) {
            sum += raw[j].y;
            ++used;
        }
        path[i].y = sum / used;
    }

    // 2. Cada vertice perto do trilho aproxima-se da media das alturas do trilho
    terrain.editHeights([&path, flatRadius, blendRadius](float x, float z, float y) {
        const float reach = flatRadius + blendRadius;
        float best = reach;     // distancia ao ponto mais proximo
        float sum = 0.0f;       // media das alturas, com mais peso para os perto
        float weight = 0.0f;
        for (const Point3D& p : path) {
            const float dx = x - p.x;
            const float dz = z - p.z;
            if (std::abs(dx) > reach || std::abs(dz) > reach) continue;
            const float d = std::sqrt(dx * dx + dz * dz);
            if (d >= reach) continue;
            float w = 1.0f - d / reach;
            w = w * w * w * w;
            sum += w * p.y;
            weight += w;
            best = std::min(best, d);
        }
        if (best >= flatRadius + blendRadius) {
            return y;   // longe do trilho: fica igual
        }
        float k = (best - flatRadius) / blendRadius;
        k = std::max(0.0f, std::min(1.0f, k));
        k = k * k * (3.0f - 2.0f * k);
        const float height = sum / weight;
        return height + k * (y - height);
    });
}



void initTrailRibbon(const NaturalCubicSpline3D& spline, const Terrain& terrain) {
    const float halfWidth = 0.045f;   // metade da largura da pista
    const float margin =  -0.010f;      // quase encostada ao chao
    const int samples = 8000;         // pontos ao longo do percurso
    const int across = 8;             // divisoes na largura, para acompanhar o relevo
    const float e = 0.05f;            // passo para calcular as normais

    std::vector<RibbonVertex> vertices;
    std::vector<unsigned int> indices;
    const float maxT = spline.GetMaxT();
    float travelled = 0.0f;
    glm::vec2 previous(0.0f);

    for (int i = 0; i <= samples; ++i) {
        const float t = maxT * i / samples;
        Point3D p = spline.Evaluate(t);

        // Tangente: diferenca entre dois pontos proximos da spline
        Point3D a = spline.Evaluate(glm::max(t - 0.10f, 0.0f));
        Point3D b = spline.Evaluate(glm::min(t + 0.10f, maxT));
        glm::vec2 tangent = glm::normalize(glm::vec2(b.x - a.x, b.z - a.z));
        glm::vec2 side(-tangent.y, tangent.x);   // perpendicular, no chao

        glm::vec2 centre(p.x, p.z);
        if (i > 0) travelled += glm::length(centre - previous);
        previous = centre;

        for (int j = 0; j <= across; ++j) {
            const float u = static_cast<float>(j) / across;
            glm::vec2 q = centre + side * ((u - 0.5f) * 2.0f * halfWidth);

            RibbonVertex v;
             
            v.position = glm::vec3(q.x, p.y + margin, q.y); 
            v.normal = glm::normalize(glm::vec3(
                terrain.getHeight(q.x - e, q.y) - terrain.getHeight(q.x + e, q.y),
                2.0f * e,
                terrain.getHeight(q.x, q.y - e) - terrain.getHeight(q.x, q.y + e)));
            v.uv = glm::vec2(u, travelled / (2.0f * halfWidth));
            vertices.push_back(v);
        }
    }

    // Dois triangulos por cada quadrado da fita
    for (int i = 0; i < samples; ++i) {
        for (int j = 0; j < across; ++j) {
            const unsigned int k = i * (across + 1) + j;
            const unsigned int n = k + across + 1;
            indices.insert(indices.end(), { k, n, k + 1, k + 1, n, n + 1 });
        }
    }
    ribbonIndexCount = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &ribbonVAO);
    glGenBuffers(1, &ribbonVBO);
    glGenBuffers(1, &ribbonEBO);
    glBindVertexArray(ribbonVAO);
    glBindBuffer(GL_ARRAY_BUFFER, ribbonVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(RibbonVertex),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ribbonEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RibbonVertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(RibbonVertex),
                          (void*)sizeof(glm::vec3));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(RibbonVertex),
                          (void*)(2 * sizeof(glm::vec3)));
    glBindVertexArray(0);

    ribbonProgram = LoadShaders("shaders/ribbon.vert", "shaders/ribbon.frag");
    ribbonMvpLoc = glGetUniformLocation(ribbonProgram, "uMVP");
    ribbonTexture = TextureFromFile("trailBicicleta.jpg", "assets/textures");
    glUseProgram(ribbonProgram);
    glUniform1i(glGetUniformLocation(ribbonProgram, "uTrail"), 0);
}

void drawTrailRibbon(const glm::mat4& viewProjection,
                     const glm::vec3& cameraPosition,
                     const FogSettings& fog) {
    glUseProgram(ribbonProgram);
    applyFogParameters(ribbonProgram, fog);
    glUniform3fv(glGetUniformLocation(ribbonProgram, "uCameraPosition"),
                 1, glm::value_ptr(cameraPosition));
    glUniformMatrix4fv(ribbonMvpLoc, 1, GL_FALSE, glm::value_ptr(viewProjection));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ribbonTexture);

    // Bordas transparentes, para a pista se misturar com o chao
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Puxa a pista um pouco para a frente, para nao piscar com o terreno
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    glDepthMask(GL_FALSE);

    glBindVertexArray(ribbonVAO);
    glDrawElements(GL_TRIANGLES, ribbonIndexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_BLEND);
}

void cleanupTrailRibbon() {
    glDeleteBuffers(1, &ribbonVBO);
    glDeleteBuffers(1, &ribbonEBO);
    glDeleteVertexArrays(1, &ribbonVAO);
    glDeleteTextures(1, &ribbonTexture);
    glDeleteProgram(ribbonProgram);
}
