#pragma once

namespace rope { class Scene; }

namespace view {

class Painter;

void drawScene(Painter& painter, const rope::Scene& scene, double blend = 1.0);

}
