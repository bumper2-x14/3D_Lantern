#ifndef GUI_H
#define GUI_H

#include <glad/glad.h>
#include <SDL2/SDL.h>
#include "imgui.h"
#include "controller.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "modeling/MD_Camera.h"
#include "modeling/MD_Scene.h"
#include "assets/shared_resources.h"
#include "modeling/modeling_resources.h"
#include "ray_tracer/RT_Renderer.h"
#include "interpreter/scene_serializer.h"

class GUI {
public:
    GUI(SDL_Window* window, SDL_GLContext gl_context, int height,
                int width, int panel_bottom, int panel_top,
                int panel_left, int panel_right);
    ~GUI();

    void begin();   // start ImGui frame
    void render();  // render ImGui

    void resize(int w, int h, int pb, int pt, int pl, int pr);

    void processEvent(const SDL_Event& e);

    void drawPanels(MD_Scene& scene, int width, int height, int panel_top,int panel_bottom,
                        int panel_left, int panel_right);

    void drawPanelTop(MD_Scene& scene, MD_Camera& camera,
                       SharedResources& shared, ModelingResources& modeling);

    void drawPanelBottom(MD_Scene& scene, MD_Camera& camera);

    void drawPanelRight(MD_Scene& scene, ModelingResources& modeling, SharedResources& shared);

    void drawPanelLeft(MD_Scene& scene, ModelingResources& modeling, SharedResources& shared);

    void setSelectedTool(CtrlMode mode) { selected_tool = mode; }
    CtrlMode getSelectedTool() const { return selected_tool; }

    /// @brief True while a background render is running.
    bool isRendering() const { return job && !job->finished.load(); }

private:
    /// @brief State of one background render. The worker thread owns the Interpreter
    ///        (and therefore the renderer); the UI only touches the atomics.
    struct RenderJob {
        std::thread worker;
        std::atomic<bool> finished {false};
        std::atomic<bool> cancel {false};
        std::mutex mtx;                  ///< guards `renderer`
        RT_Renderer* renderer = nullptr; ///< valid only while set; cleared (under mtx) before it is destroyed
        std::string output;
        std::string error;      ///< written by the worker before `finished`
        bool saved = false;     ///< written by the worker before `finished`
    };

    void startRender(const std::string& lnt);
    void cancelRender();
    void reapRender();

    SDL_Window* window = nullptr;
    SDL_GLContext gl_context = nullptr;
    int width = 0;
    int height = 0;
    int panel_top = 0;
    int panel_bottom = 0;
    int panel_right = 0;
    int panel_left = 0;

    CtrlMode selected_tool = CtrlMode::CAMERA;

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    SerializerSettings render_settings;
    char render_output[256] = "render.ppm";
    char scene_output[256] = "scene.lnt";
    bool render_threaded = true;

    std::unique_ptr<RenderJob> job;
    std::string status_message;   ///< last render/save result shown in the status bar
    float status_message_time = 0.f;
};

#endif
