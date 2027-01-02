#include "Hud.hpp"

#include <cmath>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

void initHud(GLFWwindow* window) {
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;      // nao criar o imgui.ini
    ImGui::GetIO().FontGlobalScale = 1.6f;     // letra maior
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 430");
}

void drawHud(float speedKmh, float speedRatio, float slopePercent) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Canto superior esquerdo, sem titulo e sem aceitar o rato
    ImGui::SetNextWindowPos(ImVec2(15.0f, 15.0f));
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGui::Begin("hud", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                 ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::Text("Velocidade  %2.0f km/h", speedKmh);
    ImGui::ProgressBar(speedRatio, ImVec2(240.0f, 8.0f), "");

    const char* direction = "plano";
    if (slopePercent > 1.0f) {
        direction = "a subir";
    } else if (slopePercent < -1.0f) {
        direction = "a descer";
    }
    ImGui::Text("Inclinacao  %2.0f%%  %s", std::fabs(slopePercent), direction);

    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void cleanupHud() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}
