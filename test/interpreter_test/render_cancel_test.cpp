// Verifies the renderer's progress/cancel hooks used by the GUI's background render.
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>
#include "interpreter/interpreter.h"

int main() {
    std::ifstream f(SCENE_PATH);
    assert(f);
    std::stringstream ss; ss << f.rdbuf();

    Interpreter interp(ss.str(), true);
    RT_Renderer& rt = interp.makeRayTracer();
    assert(rt.pixelsDone() == 0);
    assert(rt.totalPixels() > 0);

    std::thread t([&] { rt.render(true); });
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    rt.requestCancel();
    t.join();

    assert(rt.wasCancelled());
    std::cout << "cancelled at " << rt.pixelsDone() << "/" << rt.totalPixels() << "\n";
    assert(rt.pixelsDone() < rt.totalPixels()); // stopped early
    std::cout << "render_cancel_test OK\n";
    return 0;
}
