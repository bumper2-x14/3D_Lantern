#include "gui.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"
#include "modeling/MD_ModelShape.h"
#include "assets/color_texture.h"
#include "assets/checker_texture.h"
#include "assets/image_texture.h"
#include "assets/perlin_texture.h"
#include "interpreter/interpreter.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <vector>
#include <glad/glad.h>

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kRadToDeg = 180.f / kPi;
constexpr float kDegToRad = kPi / 180.f;

const ImVec4 kAccent       = ImVec4(0.96f, 0.62f, 0.20f, 1.00f); // lantern amber
const ImVec4 kAccentHover  = ImVec4(1.00f, 0.72f, 0.34f, 1.00f);
const ImVec4 kAccentActive = ImVec4(0.85f, 0.52f, 0.12f, 1.00f);
const ImVec4 kDanger       = ImVec4(0.75f, 0.25f, 0.22f, 1.00f);
const ImVec4 kDangerHover  = ImVec4(0.88f, 0.34f, 0.30f, 1.00f);

void applyTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();

    s.WindowRounding    = 0.f;
    s.ChildRounding     = 4.f;
    s.FrameRounding     = 4.f;
    s.PopupRounding     = 6.f;
    s.GrabRounding      = 4.f;
    s.TabRounding       = 4.f;
    s.ScrollbarRounding = 6.f;
    s.WindowBorderSize  = 1.f;
    s.FrameBorderSize   = 0.f;
    s.ItemSpacing       = ImVec2(8.f, 6.f);
    s.ItemInnerSpacing  = ImVec2(6.f, 4.f);
    s.FramePadding      = ImVec2(8.f, 4.f);
    s.WindowPadding     = ImVec2(10.f, 8.f);

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]         = ImVec4(0.11f, 0.12f, 0.14f, 1.00f);
    c[ImGuiCol_PopupBg]          = ImVec4(0.13f, 0.14f, 0.17f, 0.98f);
    c[ImGuiCol_Border]           = ImVec4(0.22f, 0.24f, 0.28f, 1.00f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.17f, 0.18f, 0.21f, 1.00f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.22f, 0.24f, 0.28f, 1.00f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.26f, 0.28f, 0.33f, 1.00f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.09f, 0.10f, 0.12f, 1.00f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.09f, 0.10f, 0.12f, 1.00f);
    c[ImGuiCol_Button]           = ImVec4(0.21f, 0.23f, 0.28f, 1.00f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.28f, 0.31f, 0.37f, 1.00f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.34f, 0.37f, 0.44f, 1.00f);
    c[ImGuiCol_Header]           = ImVec4(0.96f, 0.62f, 0.20f, 0.30f);
    c[ImGuiCol_HeaderHovered]    = ImVec4(0.96f, 0.62f, 0.20f, 0.50f);
    c[ImGuiCol_HeaderActive]     = ImVec4(0.96f, 0.62f, 0.20f, 0.70f);
    c[ImGuiCol_Tab]              = ImVec4(0.15f, 0.16f, 0.19f, 1.00f);
    c[ImGuiCol_TabHovered]       = ImVec4(0.96f, 0.62f, 0.20f, 0.60f);
    c[ImGuiCol_TabActive]        = ImVec4(0.96f, 0.62f, 0.20f, 0.45f);
    c[ImGuiCol_CheckMark]        = kAccent;
    c[ImGuiCol_SliderGrab]       = kAccent;
    c[ImGuiCol_SliderGrabActive] = kAccentHover;
    c[ImGuiCol_PlotHistogram]    = kAccent;
    c[ImGuiCol_Separator]        = ImVec4(0.22f, 0.24f, 0.28f, 1.00f);
    c[ImGuiCol_TextDisabled]     = ImVec4(0.50f, 0.52f, 0.57f, 1.00f);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.55f);
}

/// Accent-coloured section title followed by a thin rule.
void sectionHeader(const char* text) {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, kAccent);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    ImGui::Separator();
}

bool accentButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button,        kAccent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kAccentHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  kAccentActive);
    ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(0.08f, 0.08f, 0.08f, 1.f));
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return pressed;
}

bool dangerButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button,        kDanger);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kDangerHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  kDanger);
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return pressed;
}

float buttonWidth(const char* label) {
    return ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2.f;
}

/// Makes a user-typed name safe for the .lnt format: letters, digits and '_' only,
/// and never one of the language's reserved words.
std::string sanitizeName(const std::string& in, const std::string& fallback) {
    std::string out;
    for (char ch : in) {
        unsigned char u = (unsigned char)ch;
        out += (std::isalnum(u) || ch == '_') ? ch : '_';
    }
    if (out.empty()) out = fallback;
    if (std::isdigit((unsigned char)out[0])) out = "_" + out;

    static const char* reserved[] = {
        "sphere", "box", "cone", "torus", "cylinder", "quad", "plane", "disk", "mesh",
        "object", "name", "type", "light", "camera", "material", "texture", "file"
    };
    std::string lower = out;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    for (const char* r : reserved)
        if (lower == r) { out += "_obj"; break; }
    return out;
}

bool nameTaken(MD_Scene& scene, const std::string& name, const MD_Object* except = nullptr) {
    for (const MD_Object* o : scene.objects)
        if (o != except && o->name == name) return true;
    return false;
}

/// Creates (and registers) a flat-colour material with a unique registry key.
MD_Material* makeColorMaterial(ModelingResources& modeling, const std::string& base,
                               const Vec3f& color, MD_Material::MatType type, float shininess) {
    std::string key = base;
    for (int n = 2; modeling.hasMaterial(key); ++n) key = base + "_" + std::to_string(n);
    return modeling.addMaterial(key, new MD_Material(key, color, type, shininess));
}

int countMaterialUsers(MD_Scene& scene, const MD_Material* mat) {
    int n = 0;
    for (const MD_Object* o : scene.objects) if (o->getMaterial() == mat) n++;
    return n;
}

void selectObject(MD_Scene& scene, int index) {
    scene.selected_obj_index = index;
    scene.selected_light_index = -1;
    scene.selected_is_light = false;
    scene.show_selected = true;
}

} // namespace

GUI::GUI(SDL_Window* window, SDL_GLContext gl_context,
                int _width, int _height, int _panel_bottom,
                int _panel_top, int _panel_left, int _panel_right)
    : window(window), gl_context(gl_context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.FontGlobalScale = 1.3f;
    io.IniFilename = nullptr; // panels are fixed, no need to persist window state
    applyTheme();

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330");

    width = _width;
    height = _height;
    panel_bottom = _panel_bottom;
    panel_top = _panel_top;
    panel_left = _panel_left;
    panel_right = _panel_right;
}

GUI::~GUI() {
    // never leave a render thread running past the objects it was started from
    cancelRender();
    if (job && job->worker.joinable()) job->worker.join();
    job.reset();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void GUI::processEvent(const SDL_Event& e) {
    ImGui_ImplSDL2_ProcessEvent(&e);
}

void GUI::begin() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void GUI::render() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void GUI::resize(int w, int h, int pb, int pt, int pl, int pr) {
    width = w;
    height = h;
    panel_bottom = pb;
    panel_top = pt;
    panel_left = pl;
    panel_right = pr;
}

// ── background rendering ────────────────────────────────────────────────────

void GUI::startRender(const std::string& lnt) {
    if (isRendering()) return;
    reapRender();

    job = std::make_unique<RenderJob>();
    job->output = render_output;
    RenderJob* j = job.get();
    const bool threaded = render_threaded;

    // The worker owns the Interpreter/renderer for its whole lifetime; the scene was
    // already serialized to `lnt`, so the user can keep editing while it runs.
    j->worker = std::thread([j, lnt, threaded]() {
        try {
            Interpreter interp(lnt, true);
            RT_Renderer& rt = interp.makeRayTracer();
            {
                std::lock_guard<std::mutex> lock(j->mtx);
                j->renderer = &rt;
                if (j->cancel.load()) rt.requestCancel();
            }
            rt.render(threaded);
            const bool cancelled = rt.wasCancelled();
            if (!cancelled) {
                rt.writePPM(j->output);
                j->saved = true;
            }
            std::lock_guard<std::mutex> lock(j->mtx);
            j->renderer = nullptr; // before `interp` (and rt) are destroyed
        } catch (const std::exception& e) {
            j->error = e.what();
        } catch (...) {
            j->error = "unknown error";
        }
        j->finished.store(true);
    });
}

void GUI::cancelRender() {
    if (!job) return;
    job->cancel.store(true);
    std::lock_guard<std::mutex> lock(job->mtx);
    if (job->renderer) job->renderer->requestCancel();
}

void GUI::reapRender() {
    if (!job || !job->finished.load()) return;
    if (job->worker.joinable()) job->worker.join();

    if (!job->error.empty())
        status_message = "Render failed: " + job->error;
    else if (job->saved)
        status_message = "Render saved to " + job->output;
    else
        status_message = "Render cancelled";
    std::cout << status_message << '\n';
    status_message_time = (float)ImGui::GetTime();
    job.reset();
}

// ── top bar ─────────────────────────────────────────────────────────────────

void GUI::drawPanelTop(MD_Scene& scene, MD_Camera& camera,
                       SharedResources& shared, ModelingResources& modeling) {
    reapRender();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2((float)width, (float)panel_top));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 8));
    ImGui::Begin("TopBar", nullptr, flags | ImGuiWindowFlags_NoScrollbar);

    const float btn_h = std::max(24.f, (float)panel_top - 16.f);
    const float spacing = ImGui::GetStyle().ItemSpacing.x;

    // title
    ImGui::SetCursorPosY((panel_top - ImGui::GetTextLineHeight()) * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_Text, kAccent);
    ImGui::TextUnformatted("3D LANTERN");
    ImGui::PopStyleColor();
    ImGui::SameLine(0, 28.f);

    // tool buttons (highlight the active one)
    struct ToolBtn { const char* label; CtrlMode mode; };
    static const ToolBtn tools[] = {
        { "Camera [P]", CtrlMode::CAMERA    },
        { "Move [T]",   CtrlMode::TRANSLATE },
        { "Rotate [R]", CtrlMode::ROTATE    },
        { "Scale [S]",  CtrlMode::SCALE     },
    };
    const float btn_y = (panel_top - btn_h) * 0.5f;
    for (const ToolBtn& t : tools) {
        ImGui::SetCursorPosY(btn_y);
        const bool active = (selected_tool == t.mode);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button,        kAccent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kAccentHover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  kAccentActive);
            ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(0.08f, 0.08f, 0.08f, 1.f));
        }
        if (ImGui::Button(t.label, ImVec2(0, btn_h))) selected_tool = t.mode;
        if (active) ImGui::PopStyleColor(4);
        ImGui::SameLine();
    }

    // right-aligned group: [progress | Cancel]  or  [Render], then Save
    const bool rendering = isRendering();
    const float prog_w = 180.f;
    const float save_w = buttonWidth("Save Scene") + 12.f;
    const float render_w = rendering ? buttonWidth("Cancel") + 12.f
                                     : buttonWidth(">> Render") + 12.f;
    float group_w = save_w + render_w + spacing + (rendering ? prog_w + spacing : 0.f);
    float x = ImGui::GetWindowWidth() - group_w - ImGui::GetStyle().WindowPadding.x;
    ImGui::SetCursorPosX(std::max(x, ImGui::GetCursorPosX()));
    ImGui::SetCursorPosY(btn_y);

    if (rendering) {
        float frac = 0.f;
        {
            std::lock_guard<std::mutex> lock(job->mtx);
            if (job->renderer && job->renderer->totalPixels() > 0)
                frac = (float)job->renderer->pixelsDone() / (float)job->renderer->totalPixels();
        }
        char overlay[32];
        snprintf(overlay, sizeof(overlay), "Rendering %d%%", (int)(frac * 100.f));
        ImGui::ProgressBar(frac, ImVec2(prog_w, btn_h), overlay);
        ImGui::SameLine();
        ImGui::SetCursorPosY(btn_y);
        if (dangerButton("Cancel", ImVec2(render_w, btn_h))) cancelRender();
    } else {
        if (accentButton(">> Render", ImVec2(render_w, btn_h)))
            ImGui::OpenPopup("Render Settings");
    }
    ImGui::SameLine();
    ImGui::SetCursorPosY(btn_y);
    if (ImGui::Button("Save Scene", ImVec2(save_w, btn_h))) {
        SerializerSettings ss = render_settings;
        ss.aspectRatio = (double)render_settings.width / render_settings.height;
        std::string lnt = SceneSerializer::serialize(scene, camera, shared, modeling, ss);
        std::ofstream f(scene_output);
        if (f) {
            f << lnt;
            status_message = std::string("Scene saved to ") + scene_output;
        } else {
            status_message = std::string("Failed to save scene to ") + scene_output;
        }
        std::cout << status_message << '\n';
        status_message_time = (float)ImGui::GetTime();
    }

    // render settings popup
    ImGui::SetNextWindowSize(ImVec2(380, 0), ImGuiCond_Always);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Render Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        sectionHeader("Image");
        ImGui::DragInt("Width",   &render_settings.width,   1.f, 100, 4096);
        ImGui::DragInt("Height",  &render_settings.height,  1.f, 100, 4096);
        ImGui::DragInt("Samples", &render_settings.samples, 1.f, 1,   512);
        ImGui::DragInt("Depth",   &render_settings.depth,   1.f, 1,   64);

        float bg[3] = { render_settings.background.x,
                        render_settings.background.y,
                        render_settings.background.z };
        if (ImGui::ColorEdit3("Background", bg))
            render_settings.background = {bg[0], bg[1], bg[2]};

        sectionHeader("Output");
        ImGui::InputText("Scene path",  scene_output,  sizeof(scene_output));
        ImGui::InputText("Output path", render_output, sizeof(render_output));
        ImGui::Checkbox("Multithreaded", &render_threaded);
        ImGui::Spacing();

        const float half = (ImGui::GetContentRegionAvail().x - spacing) * 0.5f;
        if (accentButton("Render", ImVec2(half, 36))) {
            render_settings.aspectRatio = (double)render_settings.width / render_settings.height;
            startRender(SceneSerializer::serialize(scene, camera, shared, modeling, render_settings));
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(half, 36)))
            ImGui::CloseCurrentPopup();

        ImGui::EndPopup();
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

// ── status bar ──────────────────────────────────────────────────────────────

void GUI::drawPanelBottom(MD_Scene& scene, MD_Camera& camera){
    ImGui::SetNextWindowPos(ImVec2(0, (float)(height - panel_bottom)));
    ImGui::SetNextWindowSize(ImVec2((float)width, (float)panel_bottom));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 4));
    ImGui::Begin("Status", nullptr, flags | ImGuiWindowFlags_NoScrollbar);

    ImGui::SetCursorPosY((panel_bottom - ImGui::GetTextLineHeight()) * 0.5f);

    if (MD_Object* selected = scene.getSelectedObject()) {
        const Vec3f p = selected->trs.translation;
        ImGui::Text("%s  (%.2f, %.2f, %.2f)", selected->name.c_str(), p.x, p.y, p.z);
    } else if (MD_PointLight* l = scene.getSelectedLight()) {
        const Vec3f p = l->getPosition();
        ImGui::Text("Light  (%.2f, %.2f, %.2f)", p.x, p.y, p.z);
    } else {
        ImGui::TextDisabled("Nothing selected");
    }

    const Vec3f camPos = camera.getPosition();
    ImGui::SameLine(0, 24.f);
    ImGui::TextDisabled("Camera (%.1f, %.1f, %.1f)", camPos.x, camPos.y, camPos.z);

    // transient message (render / save results), shown for a few seconds
    if (!status_message.empty() && ImGui::GetTime() - status_message_time < 8.0) {
        ImGui::SameLine(0, 24.f);
        ImGui::PushStyleColor(ImGuiCol_Text, kAccent);
        ImGui::TextUnformatted(status_message.c_str());
        ImGui::PopStyleColor();
    }

    // key hints on the right
    const char* hint = "Right-click: pick   |   Arrows/Space/Alt: move camera";
    const float hw = ImGui::CalcTextSize(hint).x;
    if (ImGui::GetWindowWidth() - hw - 24.f > ImGui::GetCursorPosX() + 40.f) {
        ImGui::SameLine(ImGui::GetWindowWidth() - hw - 12.f);
        ImGui::TextDisabled("%s", hint);
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

// ── left panel: add things ──────────────────────────────────────────────────

void GUI::drawPanelLeft(MD_Scene& scene, ModelingResources& modeling, SharedResources& shared){
    ImGui::SetNextWindowPos(ImVec2(0, (float)panel_top));
    ImGui::SetNextWindowSize(ImVec2((float)panel_left, (float)(height - panel_top - panel_bottom)));
    ImGui::Begin("Add", nullptr, flags);

    enum ShapeChoice { NONE = -1, SPHERE, CYLINDER, CONE, TORUS, QUAD, DISK, BOX };
    static int selectedShape = NONE;
    static float pos[3] = {0.f, 1.f, 0.f};
    static float rot[3] = {0.f, 0.f, 0.f};   // degrees (converted on creation)
    static float scale[3] = {1.f, 1.f, 1.f};
    static float color[3] = {0.5f, 0.5f, 0.5f};
    static bool use_color = false;

    sectionHeader("Shapes");
    struct ShapeBtn { const char* label; ShapeChoice id; };
    static const ShapeBtn shapes[] = {
        { "Box", BOX }, { "Sphere", SPHERE }, { "Cone", CONE }, { "Torus", TORUS },
        { "Cylinder", CYLINDER }, { "Plane", QUAD }, { "Disk", DISK },
    };
    const float col_w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    int idx = 0;
    for (const ShapeBtn& s : shapes) {
        if (idx % 2 == 1) ImGui::SameLine();
        char label[32];
        snprintf(label, sizeof(label), "+ %s", s.label);
        if (ImGui::Button(label, ImVec2(col_w, 32))) {
            selectedShape = s.id;
            ImGui::OpenPopup("Create Shape");
        }
        idx++;
    }

    sectionHeader("Meshes");
    if (ImGui::Button("+ Load OBJ mesh", ImVec2(-1, 32))) ImGui::OpenPopup("Load Mesh");

    sectionHeader("Lights");
    if (ImGui::Button("+ Point light", ImVec2(-1, 32))) ImGui::OpenPopup("Create Light");

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();

    // ── Create Shape popup ──
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Create Shape", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const char* shapeName = selectedShape == BOX ? "Box"
                            : selectedShape == SPHERE ? "Sphere"
                            : selectedShape == CYLINDER ? "Cylinder"
                            : selectedShape == CONE ? "Cone"
                            : selectedShape == TORUS ? "Torus"
                            : selectedShape == QUAD ? "Plane"
                            : selectedShape == DISK ? "Disk" : "Shape";

        ImGui::TextColored(kAccent, "Create %s", shapeName);
        ImGui::Separator();

        static char obj_name[64] = "";
        ImGui::InputTextWithHint("Name", shapeName, obj_name, sizeof(obj_name));
        ImGui::DragFloat3("Position", pos, 0.1f);
        ImGui::DragFloat3("Rotation (deg)", rot, 0.5f, -360.f, 360.f, "%.1f");
        ImGui::DragFloat3("Scale", scale, 0.05f, 0.01f, 100.f);
        ImGui::Checkbox("Custom colour", &use_color);
        if (use_color) ImGui::ColorEdit3("Color", color);

        ImGui::Spacing();
        if (accentButton("Create", ImVec2(120, 0))) {
            const std::string name = sanitizeName(obj_name, shapeName);

            TRSDataf trs{
                {pos[0],   pos[1],   pos[2]},                                        // translation
                {scale[0], scale[1], scale[2]},                                      // scale
                {rot[0] * kDegToRad, rot[1] * kDegToRad, rot[2] * kDegToRad}         // rotation (radians)
            };

            MD_Material* mat = scene.default_material;
            if (use_color)
                mat = makeColorMaterial(modeling, name + "_mat",
                                        Vec3f(color[0], color[1], color[2]),
                                        MD_Material::MatType::DIFFUSE, 32.f);

            MD_Object* created = nullptr;
            if (selectedShape == SPHERE)   created = scene.createObject(name, &scene.default_sphere, trs, mat);
            else if (selectedShape == BOX) created = scene.createObject(name, &scene.default_box, trs, mat);
            else if (selectedShape == CYLINDER) created = scene.createObject(name, &scene.default_cylinder, trs, mat);
            else if (selectedShape == CONE) created = scene.createObject(name, &scene.default_cone, trs, mat);
            else if (selectedShape == TORUS) created = scene.createObject(name, &scene.default_torus, trs, mat);
            else if (selectedShape == QUAD) created = scene.createObject(name, &scene.default_quad, trs, mat);
            else if (selectedShape == DISK) created = scene.createObject(name, &scene.default_disk, trs, mat);

            if (created) selectObject(scene, (int)scene.objects.size() - 1);

            obj_name[0] = '\0';
            pos[0] = 0.f; pos[1] = 1.f; pos[2] = 0.f;
            rot[0] = rot[1] = rot[2] = 0.f;
            scale[0] = scale[1] = scale[2] = 1.f;
            use_color = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            obj_name[0] = '\0';
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // ── Create Light popup ──
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Create Light", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        static float lpos[3]   = {0.f, 3.f, 0.f};
        static float lcolor[3] = {1.f, 1.f, 1.f};
        static float intensity = 1.f;

        ImGui::TextColored(kAccent, "Create Point Light");
        ImGui::Separator();
        ImGui::DragFloat3("Position",  lpos,   0.1f);
        ImGui::ColorEdit3("Color",     lcolor);
        ImGui::DragFloat ("Intensity", &intensity, 0.05f, 0.f, 20.f);

        ImGui::Spacing();
        if (accentButton("Create", ImVec2(120, 0))) {
            scene.createPointLight(
                Vec3f(lpos[0], lpos[1], lpos[2]),
                Color(lcolor[0], lcolor[1], lcolor[2]),
                intensity);
            scene.setSelectedPointLight((int)scene.point_lights.size() - 1);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    // ── Load Mesh popup ──
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Load Mesh", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        static char mesh_name[64] = "";
        static char mesh_path[256] = "";
        static float mpos[3]    = {0.f, 0.f, 0.f};
        static float mscale[3]  = {1.0f, 1.0f, 1.0f};
        static float mrotate[3] = {0.0f, 0.0f, 0.0f};   // degrees
        static float mcolor[3]  = {0.5f, 0.5f, 0.5f};
        static bool  muse_color = false;

        ImGui::TextColored(kAccent, "Load OBJ Mesh");
        ImGui::Separator();
        ImGui::InputTextWithHint("Name", "Mesh", mesh_name, sizeof(mesh_name));
        ImGui::InputText("Path", mesh_path, sizeof(mesh_path));
        ImGui::DragFloat3("Position", mpos, 0.1f);
        ImGui::DragFloat3("Rotation (deg)", mrotate, 0.5f, -360.f, 360.f, "%.1f");
        ImGui::DragFloat3("Scale", mscale, 0.05f, 0.01f, 100.f);
        ImGui::Checkbox("Custom colour", &muse_color);
        if (muse_color) ImGui::ColorEdit3("Color", mcolor);

        ImGui::Spacing();
        if (accentButton("Load", ImVec2(120, 0))) {
            if (mesh_path[0] != '\0') {
                const std::string name = sanitizeName(mesh_name, "Mesh");

                // use this popup's own transform (it used to read the Create Shape values)
                TRSDataf mtrs{
                    {mpos[0],   mpos[1],   mpos[2]},
                    {mscale[0], mscale[1], mscale[2]},
                    {mrotate[0] * kDegToRad, mrotate[1] * kDegToRad, mrotate[2] * kDegToRad}
                };

                Model* model = shared.loadModel(name, mesh_path);
                if (model) {
                    MD_ModelShape* shape = modeling.addModelShape(name, model);
                    MD_Material* mat = scene.default_material;
                    if (muse_color)
                        mat = makeColorMaterial(modeling, name + "_mat",
                                                Vec3f(mcolor[0], mcolor[1], mcolor[2]),
                                                MD_Material::MatType::DIFFUSE, 32.f);
                    scene.createObject(name, shape, mtrs, mat);
                    selectObject(scene, (int)scene.objects.size() - 1);
                } else {
                    status_message = std::string("Failed to load OBJ: ") + mesh_path;
                    status_message_time = (float)ImGui::GetTime();
                    std::cerr << status_message << '\n';
                }
            }
            mesh_name[0] = '\0';
            mesh_path[0] = '\0';
            muse_color = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            mesh_name[0] = '\0';
            mesh_path[0] = '\0';
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::End();
}

// ── right panel: outliner, properties, asset factory ───────────────────────

void GUI::drawPanelRight(MD_Scene& scene, ModelingResources& modeling, SharedResources& shared){
    ImGui::SetNextWindowPos(ImVec2((float)(width - panel_right), (float)panel_top));
    ImGui::SetNextWindowSize(ImVec2((float)panel_right, (float)(height - panel_top - panel_bottom)));
    ImGui::Begin("Inspector", nullptr, flags);

    // ── outliner ──
    sectionHeader("Scene");
    if (ImGui::BeginTabBar("WORLD")) {
        if (ImGui::BeginTabItem("Objects")) {
            if (ImGui::BeginListBox("##objects_list", ImVec2(-1, 170))) {
                for (int i = 0; i < (int)scene.objects.size(); ++i) {
                    MD_Object* obj = scene.objects[i];
                    char label[128];
                    snprintf(label, sizeof(label), "%s##object_%d", obj->name.c_str(), i);

                    const bool is_selected = !scene.selected_is_light && scene.selected_obj_index == i;
                    if (ImGui::Selectable(label, is_selected) && obj->selectable)
                        scene.setSelectedObject(i);
                    if (is_selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndListBox();
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Lights")) {
            if (ImGui::BeginListBox("##lights_list", ImVec2(-1, 170))) {
                for (int i = 0; i < (int)scene.point_lights.size(); ++i) {
                    char label[64];
                    snprintf(label, sizeof(label), "Light %d##light_%d", i, i);

                    const bool is_selected = scene.selected_is_light && scene.selected_light_index == i;
                    if (ImGui::Selectable(label, is_selected))
                        scene.setSelectedPointLight(i);
                    if (is_selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndListBox();
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    // ── properties ──
    sectionHeader("Properties");

    if (!scene.selected_is_light && scene.selected_obj_index >= 0 && scene.getSelectedObject()) {
        MD_Object* obj = scene.getSelectedObject();

        // rename (applied on Enter / focus loss; kept unique and .lnt-safe)
        static char name_buf[64];
        static bool name_editing = false;
        if (!name_editing) snprintf(name_buf, sizeof(name_buf), "%s", obj->name.c_str());
        ImGui::SetNextItemWidth(-1);
        const bool entered = ImGui::InputText("##rename", name_buf, sizeof(name_buf),
                                              ImGuiInputTextFlags_EnterReturnsTrue);
        name_editing = ImGui::IsItemActive();
        if (entered || ImGui::IsItemDeactivatedAfterEdit()) {
            const std::string wanted = sanitizeName(name_buf, obj->name);
            if (wanted != obj->name) {
                if (nameTaken(scene, wanted, obj)) {
                    status_message = "Name '" + wanted + "' is already used";
                    status_message_time = (float)ImGui::GetTime();
                } else {
                    obj->name = wanted;
                }
            }
            name_editing = false;
        }

        const float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (ImGui::Button("Duplicate", ImVec2(half, 0))) {
            MD_Object* copy = scene.createObject(obj->name + "_copy", obj->getShape(),
                                                 obj->trs, obj->getMaterial());
            if (copy) {
                copy->trs.translation.x += 0.5f; // nudge so the copy is visible
                selectObject(scene, (int)scene.objects.size() - 1);
            }
            obj = scene.getSelectedObject();
        }
        ImGui::SameLine();
        if (obj && dangerButton("Delete", ImVec2(-1, 0))) {
            scene.removeObject(scene.selected_obj_index);
            scene.deselect();
            obj = nullptr;
        }

        if (obj) {
            // ── transform ──
            sectionHeader("Transform");
            float p[3] = { obj->trs.translation.x, obj->trs.translation.y, obj->trs.translation.z };
            if (ImGui::DragFloat3("Position", p, 0.05f, 0.f, 0.f, "%.2f"))
                obj->trs.translation = Vec3f(p[0], p[1], p[2]);

            float r[3] = { obj->trs.rotation.x * kRadToDeg,
                           obj->trs.rotation.y * kRadToDeg,
                           obj->trs.rotation.z * kRadToDeg };
            if (ImGui::DragFloat3("Rotation", r, 0.5f, 0.f, 0.f, "%.1f deg"))
                obj->trs.rotation = Vec3f(r[0] * kDegToRad, r[1] * kDegToRad, r[2] * kDegToRad);

            static bool uniform = false;
            float s[3] = { obj->trs.scale.x, obj->trs.scale.y, obj->trs.scale.z };
            if (ImGui::DragFloat3("Scale", s, 0.02f, 0.01f, 100.f, "%.2f")) {
                if (uniform) {
                    // the component that moved drives the other two
                    const float old[3] = { obj->trs.scale.x, obj->trs.scale.y, obj->trs.scale.z };
                    int k = 0;
                    for (int c = 0; c < 3; ++c) if (s[c] != old[c]) k = c;
                    s[0] = s[1] = s[2] = s[k];
                }
                obj->trs.scale = Vec3f(s[0], s[1], s[2]);
            }
            ImGui::Checkbox("Uniform scale", &uniform);
            ImGui::SameLine();
            if (ImGui::Button("Reset transform")) {
                obj->trs.rotation = Vec3f(0.f, 0.f, 0.f);
                obj->trs.scale = Vec3f(1.f, 1.f, 1.f);
            }

            // ── material ──
            sectionHeader("Material");
            MD_Material* cur = obj->getMaterial();
            const std::string cur_name = modeling.findMaterialName(cur);

            std::vector<std::pair<std::string, MD_Material*>> mats(
                modeling.getMaterials().begin(), modeling.getMaterials().end());
            std::sort(mats.begin(), mats.end(),
                      [](const auto& a, const auto& b) { return a.first < b.first; });

            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##mat_combo", cur_name.empty() ? "none" : cur_name.c_str())) {
                for (auto& [mname, mptr] : mats) {
                    const bool sel = (mptr == cur);
                    if (ImGui::Selectable(mname.c_str(), sel)) obj->setMaterial(mptr);
                    if (sel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            cur = obj->getMaterial();
            if (cur) {
                const int users = countMaterialUsers(scene, cur);
                if (cur->getType() == MD_Material::MatType::TEXTURE) {
                    ImGui::TextDisabled("Textured material");
                } else {
                    float col[3] = { cur->getColor().r, cur->getColor().g, cur->getColor().b };
                    if (ImGui::ColorEdit3("Colour", col))
                        cur->setColor(Color(col[0], col[1], col[2]));
                    if (cur->getType() == MD_Material::MatType::SPECULAR) {
                        float sh = cur->getShininess();
                        if (ImGui::DragFloat("Shininess", &sh, 0.5f, 1.f, 256.f))
                            cur->setShininess(sh);
                    }
                    if (users > 1) {
                        ImGui::TextDisabled("Shared by %d objects", users);
                        if (ImGui::Button("Give this object its own material", ImVec2(-1, 0))) {
                            obj->setMaterial(makeColorMaterial(
                                modeling, obj->name + "_mat",
                                Vec3f(cur->getColor().r, cur->getColor().g, cur->getColor().b),
                                cur->getType(), cur->getShininess()));
                        }
                    }
                }
            }
        }
    } else if (scene.selected_is_light && scene.getSelectedLight()) {
        MD_PointLight* light = scene.getSelectedLight();
        ImGui::TextColored(kAccent, "Light %d", scene.selected_light_index);

        Vec3f pos = light->getPosition();
        float p[3] = {pos.x, pos.y, pos.z};
        if (ImGui::DragFloat3("Position", p, 0.05f, 0.f, 0.f, "%.2f"))
            light->setPosition(Vec3f(p[0], p[1], p[2]));

        float lc[3] = { light->getColor().r, light->getColor().g, light->getColor().b };
        if (ImGui::ColorEdit3("Colour", lc))
            light->setColor(Vec3f(lc[0], lc[1], lc[2]));

        float intensity = light->getIntensity();
        if (ImGui::DragFloat("Intensity", &intensity, 0.05f, 0.f, 20.f))
            light->setIntensity(intensity);

        ImGui::Spacing();
        if (dangerButton("Delete light", ImVec2(-1, 0))) {
            scene.removePointLight(scene.selected_light_index);
            scene.deselect();
        }
    } else {
        ImGui::TextDisabled("Nothing selected.\nPick something in the list or right-click it in the viewport.");
    }

    // ── asset factory ──
    sectionHeader("Assets");
    if (ImGui::BeginTabBar("Factory")) {

        // texture tab
        if (ImGui::BeginTabItem("Texture")) {
            static char tex_name[64] = "";
            static int tex_type = 0; // 0=Color, 1=Checker, 2=Image, 3=Noise, 4=Turbulence, 5=Marble, 6=Wood, 7=Warped
            static float tex_color[3]  = {1.f, 1.f, 1.f};
            static float tex_color2[3] = {0.f, 0.f, 0.f};
            static float tex_scale     = 1.f;
            static char  tex_path[256] = "";

            const char* tex_types[] = { "Color", "Checker", "Image", "Noise", "Turbulence", "Marble", "Wood", "Warped" };
            ImGui::InputTextWithHint("Name##tex", tex_types[tex_type], tex_name, sizeof(tex_name));
            ImGui::Combo("Type", &tex_type, tex_types, IM_ARRAYSIZE(tex_types));

            switch (tex_type) {
                case 0:
                    ImGui::ColorEdit3("Color##tc", tex_color);
                    break;
                case 1:
                    ImGui::ColorEdit3("Color A", tex_color);
                    ImGui::ColorEdit3("Color B", tex_color2);
                    ImGui::DragFloat("Scale##tc", &tex_scale, 0.05f, 0.01f, 100.f);
                    break;
                case 2:
                    ImGui::InputText("Path##tex", tex_path, sizeof(tex_path));
                    break;
                default:
                    ImGui::DragFloat("Scale##tc", &tex_scale, 0.05f, 0.01f, 100.f);
                    break;
            }

            if (accentButton("Create Texture", ImVec2(-1, 30))) {
                std::string name = sanitizeName(tex_name, tex_types[tex_type]);
                for (int n = 2; shared.hasTexture(name); ++n)
                    name = sanitizeName(tex_name, tex_types[tex_type]) + "_" + std::to_string(n);
                switch (tex_type) {
                    case 0: shared.addTexture(name, new ColorTexture(Vec3f(tex_color[0], tex_color[1], tex_color[2]))); break;
                    case 1: shared.addTexture(name, new CheckerTexture(Vec3f(tex_color[0], tex_color[1], tex_color[2]),
                                                                        Vec3f(tex_color2[0], tex_color2[1], tex_color2[2]), tex_scale)); break;
                    case 2: if (tex_path[0]) shared.addTexture(name, new ImageTexture(tex_path)); break;
                    case 3: shared.addTexture(name, new PerlinTexture(PerlinClassType::NOISE, tex_scale)); break;
                    case 4: shared.addTexture(name, new PerlinTexture(PerlinClassType::TURBULENCE, tex_scale)); break;
                    case 5: shared.addTexture(name, new PerlinTexture(PerlinClassType::MARBLE, tex_scale)); break;
                    case 6: shared.addTexture(name, new PerlinTexture(PerlinClassType::WOOD, tex_scale)); break;
                    case 7: shared.addTexture(name, new PerlinTexture(PerlinClassType::WARPED, tex_scale)); break;
                }
                tex_name[0] = '\0';
                tex_path[0] = '\0';
                tex_scale   = 1.f;
            }

            ImGui::Spacing();
            ImGui::TextDisabled("Loaded textures");
            for (auto& [name, tex] : shared.getTextures())
                ImGui::BulletText("%s", name.c_str());

            ImGui::EndTabItem();
        }

        // material tab
        if (ImGui::BeginTabItem("Material")) {
            static char mat_name[64]    = "";
            static int  mat_type        = 0; // 0=Diffuse, 1=Specular, 2=Ambient, 3=Texture
            static float mat_color[3]   = {0.5f, 0.5f, 0.5f};
            static float mat_shininess  = 32.f;
            static int  mat_tex_idx     = 0;

            const char* mat_types[] = { "Diffuse", "Specular", "Ambient", "Texture" };
            ImGui::InputTextWithHint("Name##mat", "Material", mat_name, sizeof(mat_name));
            ImGui::Combo("Type##mat", &mat_type, mat_types, IM_ARRAYSIZE(mat_types));

            // sorted texture names for the dropdown
            std::vector<std::string> tex_names;
            for (auto& [tname, t] : shared.getTextures()) tex_names.push_back(tname);
            std::sort(tex_names.begin(), tex_names.end());
            if (mat_tex_idx >= (int)tex_names.size()) mat_tex_idx = 0;

            switch (mat_type) {
                case 0:
                case 2:
                    ImGui::ColorEdit3("Color##mat", mat_color);
                    break;
                case 1:
                    ImGui::ColorEdit3("Color##mat", mat_color);
                    ImGui::DragFloat("Shininess", &mat_shininess, 0.5f, 1.f, 256.f);
                    break;
                case 3:
                    if (tex_names.empty()) {
                        ImGui::TextDisabled("Create a texture first (Texture tab)");
                    } else if (ImGui::BeginCombo("Texture##mat", tex_names[mat_tex_idx].c_str())) {
                        for (int i = 0; i < (int)tex_names.size(); ++i) {
                            if (ImGui::Selectable(tex_names[i].c_str(), i == mat_tex_idx)) mat_tex_idx = i;
                        }
                        ImGui::EndCombo();
                    }
                    break;
            }

            if (accentButton("Create Material", ImVec2(-1, 30))) {
                const std::string base = sanitizeName(mat_name, "Material");
                MD_Material* created = nullptr;
                const Vec3f col(mat_color[0], mat_color[1], mat_color[2]);
                switch (mat_type) {
                    case 0: created = makeColorMaterial(modeling, base, col, MD_Material::MatType::DIFFUSE, 32.f); break;
                    case 1: created = makeColorMaterial(modeling, base, col, MD_Material::MatType::SPECULAR, mat_shininess); break;
                    case 2: created = makeColorMaterial(modeling, base, col, MD_Material::MatType::AMBIENT, 32.f); break;
                    case 3:
                        if (!tex_names.empty()) {
                            if (Texture* tex = shared.getTexture(tex_names[mat_tex_idx])) {
                                std::string key = base;
                                for (int n = 2; modeling.hasMaterial(key); ++n) key = base + "_" + std::to_string(n);
                                created = modeling.addMaterial(key, new MD_Material(key, tex));
                            }
                        }
                        break;
                }
                // apply straight away if something is selected, since that is almost always the intent
                if (created && !scene.selected_is_light) {
                    if (MD_Object* o = scene.getSelectedObject()) o->setMaterial(created);
                }
                mat_name[0] = '\0';
            }

            ImGui::Spacing();
            ImGui::TextDisabled("Materials");
            for (auto& [name, mat] : modeling.getMaterials())
                ImGui::BulletText("%s", name.c_str());

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}
