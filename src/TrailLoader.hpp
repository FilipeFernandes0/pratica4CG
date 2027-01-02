#ifndef TRAIL_LOADER_HPP
#define TRAIL_LOADER_HPP

#include <GL/glew.h>

#include "GroundCover.hpp"
#include "Terrain.h"
#include "Trail.hpp"
#include "Vegetation.hpp"

// Prepara tudo o que depende da pista escolhida (1 ou 2).
// Pode ser chamada a meio do jogo para trocar de pista.
void loadTrail(int choice, Terrain& terrain, GLuint normalsProgram,
               NaturalCubicSpline3D& terrainSpline, Vegetation& vegetation,
               GroundCover& groundCover, GLuint groundCoverProgram,
               bool& groundCoverLoaded, GLuint trailVBO, int& linePoints);

#endif
