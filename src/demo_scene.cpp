#include "demo_scene.h"

#include <random>
#include <utility>

namespace crowd {

Simulation make_navigation_demo()
{
    // The left-side crowd must cross the opening above the wall to reach the goal.
    std::vector<Cell> wall;
    for (int row = 0; row <= 10; ++row) {
        wall.push_back({11, row});
        wall.push_back({12, row});
    }

    std::mt19937 random(demo_seed);
    std::uniform_real_distribution<float> spawn_x(8.0f, 36.0f);
    std::uniform_real_distribution<float> spawn_y(10.0f, 36.0f);
    std::vector<Agent> agents;
    agents.reserve(navigation_demo_agent_count);
    for (std::size_t index = 0; index < navigation_demo_agent_count; ++index) {
        agents.push_back({{spawn_x(random), spawn_y(random)}, {}});
    }
    return Simulation(std::move(agents), {}, FlowField(wall, {20, 6}));
}

}  // namespace crowd
