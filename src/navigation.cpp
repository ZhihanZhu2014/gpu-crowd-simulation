#include "navigation.h"

#include <algorithm>
#include <cstddef>
#include <queue>
#include <stdexcept>

namespace crowd {
namespace {

bool in_bounds(Cell cell)
{
    return cell.x >= 0 && cell.x < navigation_columns
        && cell.y >= 0 && cell.y < navigation_rows;
}

std::size_t cell_index(Cell cell)
{
    return static_cast<std::size_t>(cell.y * navigation_columns + cell.x);
}

}  // namespace

Cell cell_at(Vec2 position)
{
    if (!(position.x >= 0 && position.x <= world_width
          && position.y >= 0 && position.y <= world_height)) {
        return {-1, -1};
    }
    return {
        std::min(static_cast<int>(position.x / navigation_cell_size), navigation_columns - 1),
        std::min(static_cast<int>(position.y / navigation_cell_size), navigation_rows - 1),
    };
}

Vec2 cell_center(Cell cell)
{
    return {
        (static_cast<float>(cell.x) + 0.5f) * navigation_cell_size,
        (static_cast<float>(cell.y) + 0.5f) * navigation_cell_size,
    };
}

FlowField::FlowField(const std::vector<Cell>& obstacles, Cell goal) : goal_(goal)
{
    costs_.fill(unreachable_cost);
    for (const Cell obstacle : obstacles) {
        if (!in_bounds(obstacle)) {
            throw std::invalid_argument("Obstacle cell is outside the navigation grid");
        }
        costs_[cell_index(obstacle)] = blocked_cost;
    }
    if (!walkable(goal_)) {
        throw std::invalid_argument("Goal cell must be inside the grid and walkable");
    }

    constexpr Cell neighbors[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    std::queue<Cell> frontier;
    costs_[cell_index(goal_)] = 0;
    frontier.push(goal_);
    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        for (const Cell offset : neighbors) {
            const Cell neighbor{current.x + offset.x, current.y + offset.y};
            if (cost(neighbor) == unreachable_cost) {
                const std::size_t index = cell_index(neighbor);
                costs_[index] = cost(current) + 1;
                next_[index] = current;
                frontier.push(neighbor);
            }
        }
    }
}

int FlowField::cost(Cell cell) const
{
    return in_bounds(cell) ? costs_[cell_index(cell)] : blocked_cost;
}

std::optional<Cell> FlowField::next_cell(Cell cell) const
{
    if (cost(cell) > 0) {
        return next_[cell_index(cell)];
    }
    return std::nullopt;
}

}  // namespace crowd
