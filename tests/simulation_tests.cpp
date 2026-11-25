#include "simulation.h"

#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>

namespace {

using crowd::Simulation;
using crowd::Vec2;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool near(float actual, float expected)
{
    return std::abs(actual - expected) < 0.0001f;
}

bool equal(Vec2 left, Vec2 right)
{
    return left.x == right.x && left.y == right.y;
}

void check_steering()
{
    Simulation separation({{{10, 10}, {}}, {{11, 10}, {}}}, {1, 0, 0});
    separation.step();
    require(separation.agents()[0].velocity.x < 0
                && separation.agents()[1].velocity.x > 0,
            "Separation must push close agents apart");

    Simulation alignment({{{10, 10}, {1, 0}}, {{14, 10}, {-1, 0}}}, {0, 1, 0});
    alignment.step();
    const float aligned_speed = 1.0f - 2.0f * static_cast<float>(crowd::fixed_time_step);
    require(near(alignment.agents()[0].velocity.x, aligned_speed)
                && near(alignment.agents()[1].velocity.x, -aligned_speed),
            "Both updates must align using the previous frame's velocities");

    Simulation cohesion({{{10, 10}, {}}, {{14, 10}, {}}}, {0, 0, 1});
    cohesion.step();
    require(cohesion.agents()[0].velocity.x > 0 && cohesion.agents()[1].velocity.x < 0,
            "Cohesion must pull agents toward their neighbors");

    Simulation outside_radius({{{10, 10}, {1, 0}}, {{18, 10}, {-1, 0}}});
    outside_radius.step();
    require(equal(outside_radius.agents()[0].velocity, {1, 0})
                && equal(outside_radius.agents()[1].velocity, {-1, 0}),
            "Agents outside the neighborhood radius must have no influence");
}

void check_limits_and_bounds()
{
    Simulation overlap({{{10, 10}, {}}, {{10, 10}, {}}}, {1000, 0, 0});
    overlap.step();
    const float capped_velocity = crowd::max_acceleration
        * static_cast<float>(crowd::fixed_time_step);
    require(near(overlap.agents()[0].velocity.x, -capped_velocity)
                && near(overlap.agents()[1].velocity.x, capped_velocity),
            "Coincident agents must separate with finite, capped acceleration");

    Simulation fast({{{20, 20}, {30, 40}}});
    fast.step();
    const Vec2 velocity = fast.agents().front().velocity;
    require(near(std::hypot(velocity.x, velocity.y), crowd::max_speed),
            "Speed must be capped by vector magnitude");

    Simulation boundary({{{crowd::world_width - 0.01f, 0.01f}, {4, -3}}});
    boundary.step();
    const auto& reflected = boundary.agents().front();
    require(reflected.position.x < crowd::world_width && reflected.position.y > 0
                && equal(reflected.velocity, {-4, 3}),
            "Agents crossing a wall must reflect into the world");

    auto empty = Simulation::seeded(0, crowd::demo_seed);
    empty.step();
    require(empty.agents().empty(), "An empty simulation must step safely");
}

void check_seeded_scene()
{
    auto first = Simulation::seeded(crowd::demo_agent_count, crowd::demo_seed);
    auto second = Simulation::seeded(crowd::demo_agent_count, crowd::demo_seed);
    const Vec2 initial_position = first.agents().front().position;

    for (int step = 0; step < 600; ++step) {
        first.step();
        second.step();
        require(first.agents().size() == crowd::demo_agent_count
                    && second.agents().size() == crowd::demo_agent_count,
                "A step must preserve the agent count");
        for (std::size_t index = 0; index < first.agents().size(); ++index) {
            const auto& agent = first.agents()[index];
            const auto& repeat = second.agents()[index];
            const auto [x, y] = agent.position;
            const auto [vx, vy] = agent.velocity;
            require(std::isfinite(x) && std::isfinite(y) && std::isfinite(vx)
                        && std::isfinite(vy),
                    "All positions and velocities must remain finite");
            require(x >= 0 && x <= crowd::world_width && y >= 0 && y <= crowd::world_height,
                    "Agents must remain inside the world");
            require(std::hypot(vx, vy) <= crowd::max_speed + 0.0001f,
                    "All agents must respect the speed limit");
            require(equal(agent.position, repeat.position)
                        && equal(agent.velocity, repeat.velocity),
                    "Two runs with the same seed and build must match");
        }
    }
    require(!equal(initial_position, first.agents().front().position),
            "The seeded simulation must advance agent positions");
}

}  // namespace

int main()
{
    try {
        check_steering();
        check_limits_and_bounds();
        check_seeded_scene();
        std::cout << "Boids checks passed (256 agents, 600 steps, seed 42).\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
