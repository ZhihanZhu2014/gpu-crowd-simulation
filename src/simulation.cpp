#include "simulation.h"

#include <cmath>
#include <random>
#include <stdexcept>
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

Vec2 flow_steering(const Agent& agent, const FlowField& field)
{
    constexpr float cruise_speed = 8.0f;
    constexpr float approach_gain = 2.0f;
    constexpr float velocity_gain = 4.0f;

    const Cell cell = cell_at(agent.position);
    const auto next = field.next_cell(cell);
    if (!next && !(cell == field.goal())) {
        return {};
    }

    const Vec2 offset = cell_center(next.value_or(cell)) - agent.position;
    const Vec2 desired = limit_length(offset * approach_gain, cruise_speed);
    return (desired - agent.velocity) * velocity_gain;
}

}  // namespace

Simulation::Simulation(std::vector<Agent> agents, SteeringWeights weights,
                       std::optional<FlowField> flow_field)
    : agents_(std::move(agents)), next_agents_(agents_.size()), weights_(weights),
      flow_field_(std::move(flow_field))
{
    if (flow_field_) {
        for (const Agent& agent : agents_) {
            if (!flow_field_->walkable(cell_at(agent.position))) {
                throw std::invalid_argument("Initial agent position must be in a walkable cell");
            }
        }
    }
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
        Vec2 acceleration = steering(agents_, index, weights_);
        if (flow_field_) {
            acceleration = acceleration + flow_steering(next, *flow_field_);
        }
        acceleration = limit_length(acceleration, max_acceleration);
        next.velocity = limit_length(next.velocity + acceleration * dt, max_speed);
        const Vec2 previous_position = next.position;
        next.position = next.position + next.velocity * dt;
        reflect_at_bounds(next.position.x, next.velocity.x, world_width);
        reflect_at_bounds(next.position.y, next.velocity.y, world_height);
        if (flow_field_) {
            // Test X first, then Y from the accepted X position to prevent corner cutting.
            const Vec2 x_only{next.position.x, previous_position.y};
            if (!flow_field_->walkable(cell_at(x_only))) {
                next.position.x = previous_position.x;
                next.velocity.x = 0.0f;
            }
            if (!flow_field_->walkable(cell_at(next.position))) {
                next.position.y = previous_position.y;
                next.velocity.y = 0.0f;
            }
        }
        next_agents_[index] = next;
    }
    agents_.swap(next_agents_);
}

}  // namespace crowd
