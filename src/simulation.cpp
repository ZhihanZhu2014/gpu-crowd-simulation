#include "simulation.h"

#include <cmath>
#include <random>
#include <utility>

namespace crowd {
namespace {

Vec2 operator+(Vec2 left, Vec2 right)
{
    return {left.x + right.x, left.y + right.y};
}

Vec2 operator-(Vec2 left, Vec2 right)
{
    return {left.x - right.x, left.y - right.y};
}

Vec2 operator*(Vec2 vector, float scale)
{
    return {vector.x * scale, vector.y * scale};
}

float length_squared(Vec2 vector)
{
    return vector.x * vector.x + vector.y * vector.y;
}

Vec2 limit_length(Vec2 vector, float limit)
{
    const float squared = length_squared(vector);
    if (squared > limit * limit) {
        return vector * (limit / std::sqrt(squared));
    }
    return vector;
}

void reflect_at_bounds(float& position, float& velocity, float extent)
{
    if (position < 0.0f) {
        position = -position;
        velocity = -velocity;
    } else if (position > extent) {
        position = 2.0f * extent - position;
        velocity = -velocity;
    }
}

Vec2 steering(const std::vector<Agent>& agents, std::size_t index,
              const SteeringWeights& weights)
{
    const Agent& agent = agents[index];
    Vec2 repulsion;
    Vec2 neighbor_velocity;
    Vec2 neighbor_offset;
    std::size_t neighbors = 0;
    std::size_t close_neighbors = 0;

    for (std::size_t other = 0; other < agents.size(); ++other) {
        if (other == index) {
            continue;
        }
        const Vec2 offset = agents[other].position - agent.position;
        const float distance_squared = length_squared(offset);
        if (distance_squared > neighbor_radius * neighbor_radius) {
            continue;
        }
        neighbor_velocity = neighbor_velocity + agents[other].velocity;
        neighbor_offset = neighbor_offset + offset;
        ++neighbors;

        if (distance_squared < separation_radius * separation_radius) {
            const float distance = std::sqrt(distance_squared);
            // Give coincident agents opposite directions without dividing by zero.
            const Vec2 away = distance > 0.0001f
                ? offset * (-1.0f / distance)
                : Vec2{index < other ? -1.0f : 1.0f, 0.0f};
            repulsion = repulsion + away * (1.0f - distance / separation_radius);
            ++close_neighbors;
        }
    }

    if (neighbors == 0) {
        return {};
    }
    const float inverse_count = 1.0f / static_cast<float>(neighbors);
    const Vec2 alignment = neighbor_velocity * inverse_count - agent.velocity;
    const Vec2 cohesion = neighbor_offset * (inverse_count / neighbor_radius);
    if (close_neighbors != 0) {
        repulsion = repulsion * (1.0f / static_cast<float>(close_neighbors));
    }
    return repulsion * weights.separation + alignment * weights.alignment
        + cohesion * weights.cohesion;
}

}  // namespace

Simulation::Simulation(std::vector<Agent> agents, SteeringWeights weights)
    : agents_(std::move(agents)), next_agents_(agents_.size()), weights_(weights)
{
}

Simulation Simulation::seeded(std::size_t count, std::uint32_t seed)
{
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> x(0.05f * world_width, 0.95f * world_width);
    std::uniform_real_distribution<float> y(0.05f * world_height, 0.95f * world_height);
    std::uniform_real_distribution<float> angle(0.0f, 6.2831853f);
    constexpr float initial_speed = 0.52f * max_speed;

    std::vector<Agent> agents;
    agents.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float heading = angle(random);
        agents.push_back({
            {x(random), y(random)},
            {std::cos(heading) * initial_speed, std::sin(heading) * initial_speed},
        });
    }
    return Simulation(std::move(agents));
}

void Simulation::step()
{
    constexpr float dt = static_cast<float>(fixed_time_step);
    for (std::size_t index = 0; index < agents_.size(); ++index) {
        Agent next = agents_[index];
        const Vec2 acceleration = limit_length(steering(agents_, index, weights_),
                                              max_acceleration);
        next.velocity = limit_length(next.velocity + acceleration * dt, max_speed);
        next.position = next.position + next.velocity * dt;
        reflect_at_bounds(next.position.x, next.velocity.x, world_width);
        reflect_at_bounds(next.position.y, next.velocity.y, world_height);
        next_agents_[index] = next;
    }
    agents_.swap(next_agents_);
}

}  // namespace crowd
