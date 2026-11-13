#include "MD_Scene.h"

MD_Scene::MD_Scene() {
    	default_material = new MD_Material ("default_mat" , Vec3f(0.5f, 0.5f, 0.5f), MD_Material::MatType::DIFFUSE);

}

MD_Scene::~MD_Scene() {
    delete default_material;
    for (auto* obj : objects) delete obj;
    for (auto* lgt : point_lights) delete lgt;
}

MD_Object* MD_Scene::createObject(const std::string& _name, MD_Shape* _shape, const TRSDataf& _transform, MD_Material* _mat) {
    // The .lnt parser stores objects in a map keyed by name, so duplicate names would
    // silently collapse into one object at render time. Keep names unique.
    std::string unique_name = _name;
    for (int n = 2; ; ++n) {
        bool taken = false;
        for (const auto* o : objects) if (o->name == unique_name) { taken = true; break; }
        if (!taken) break;
        unique_name = _name + "_" + std::to_string(n);
    }
    MD_Object* obj = new MD_Object(unique_name, _shape, _mat, _transform);
    objects.push_back(obj);
    return obj;
}

void MD_Scene::removeObject(int index) {
    if (index < 0 || index >= (int)objects.size()) return;
    delete objects[index];
    std::swap(objects[index], objects.back());
    objects.pop_back();
}

MD_Object* MD_Scene::getObject(int index) {
    if (index < 0 || index >= (int)objects.size()) return nullptr;
    return objects[index];
}

std::vector<MD_Object*>& MD_Scene::getObjects() { return objects; }

void MD_Scene::nextObject() {
    if (objects.empty()) return;
    selected_obj_index = (selected_obj_index + 1) % (int)objects.size();
}


// ── Point lights ─────────────────────────────────────────────────────────

MD_PointLight* MD_Scene::createPointLight(const Vec3f& position, const Color& color, float intensity) {
    MD_PointLight* light = new MD_PointLight(position, color, intensity);
    point_lights.push_back(light);
    return light;
}


void MD_Scene::removePointLight(int index) {
    if (index < 0 || index >= (int)point_lights.size()) return;
    delete point_lights[index];
    std::swap(point_lights[index], point_lights.back());
    point_lights.pop_back();
}

MD_PointLight* MD_Scene::getPointLight(int index) {
    if (index < 0 || index >= (int)point_lights.size()) return nullptr;
    return point_lights[index];
}

std::vector<MD_PointLight*>& MD_Scene::getPointLights() { return point_lights; }

void MD_Scene::loadDefaultScene(ModelingResources& modeling) {
    // clear anything already in the scene
    for (auto* o : objects)     delete o;
    for (auto* l : point_lights) delete l;
    objects.clear();
    point_lights.clear();
    selected_obj_index = 0;

    MD_Material* ground_mat = modeling.addMaterial("ground_mat",
        new MD_Material("ground_mat", Vec3f(0.5f, 0.5f, 0.5f), MD_Material::MatType::DIFFUSE));
    // ground — not selectable
    MD_Object* ground = createObject("ground", &default_ground,
                                     TRSDataf{
                                        {0.f, 0.f, 0.f},   // translation
                                        {50.f, 50.f, 50.f}, // scale
                                        {0.f, 0.f, 0.f}    // rotation
                                    },
                                     ground_mat);
    ground->selectable = false;
    // one warm point light above and to the side
    createPointLight(Vec3f(3.f, 4.f, 3.f), Color(1.f, 1.f, 1.f), 2.0f);
}

MD_Object* MD_Scene::getSelectedObject() const {
    if (selected_is_light || selected_obj_index < 0
        || selected_obj_index >= (int)objects.size()) return nullptr;
    return objects[selected_obj_index];
}

MD_PointLight* MD_Scene::getSelectedLight() const {
    if (!selected_is_light || selected_light_index < 0
        || selected_light_index >= (int)point_lights.size()) return nullptr;
    return point_lights[selected_light_index];
}

void MD_Scene::deselect() {
    show_selected = false;
    selected_is_light = false;
    selected_light_index = -1;
    selected_obj_index = -1;
}


void MD_Scene::setSelectedObject(int index) {
    selected_obj_index = index;
    selected_is_light = false;
    selected_light_index = -1;
    show_selected = true;
}

void MD_Scene::setSelectedPointLight(int index) {
    selected_light_index = index;
    selected_is_light = true;
    selected_obj_index = -1;
    show_selected = true;
}