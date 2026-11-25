#pragma once

#include "navigation.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace crowd {

inline constexpr double fixed_time_step = 1.0 / 60.0;
inline constexpr float neighbor_radius = 7.0f;
inline constexpr float separation_radius = 3.0f;
inline constexpr float max_speed = 10.0f;
inline constexpr float max_acceleration = 20.0f;

inline constexpr std::size_t demo_agent_count = 256;
inline constexpr std::uint32_t demo_seed = 42;

struct Agent {
    Vec2 position;
    Vec2 velocity;
};

struct SteeringWeights {
    float separation = 16.0f;
    float alignment = 0.75f;
    float cohesion = 6.0f;
};

class Simulation {
public:
    // Initial positions must be inside the world and outside obstacles.
    // State and weights must be finite.
    explicit Simulation(std::vector<Agent> agents, SteeringWeights weights = {},
                        std::optional<FlowField> flow_field = std::nullopt);
    static Simulation seeded(std::size_t count, std::uint32_t seed);

    const std::vector<Agent>& agents() const { return agents_; }
    const std::optional<FlowField>& flow_field() const { return flow_field_; }
    void step();

private:
    std::vector<Agent> agents_;
    std::vector<Agent> next_agents_;
    SteeringWeights weights_;
    std::optional<FlowField> flow_field_;
};

}  // namespace crowd
