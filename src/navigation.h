#pragma once

#include "world.h"

#include <array>
#include <optional>
#include <vector>

namespace crowd {

inline constexpr float navigation_cell_size = 4.0f;
inline constexpr int navigation_columns = static_cast<int>(world_width / navigation_cell_size);
inline constexpr int navigation_rows = static_cast<int>(world_height / navigation_cell_size);
static_assert(navigation_columns * navigation_cell_size == world_width
              && navigation_rows * navigation_cell_size == world_height);

struct Cell {
    int x;
    int y;
};

constexpr bool operator==(Cell left, Cell right)
{
    return left.x == right.x && left.y == right.y;
}

// Positions on the outer edge belong to the last cell on that axis.
// Positions outside the world map to an invalid cell.
Cell cell_at(Vec2 position);
Vec2 cell_center(Cell cell);

class FlowField {
public:
    static constexpr int blocked_cost = -2;
    static constexpr int unreachable_cost = -1;

    FlowField(const std::vector<Cell>& obstacles, Cell goal);

    Cell goal() const { return goal_; }
    int cost(Cell cell) const;
    bool walkable(Cell cell) const { return cost(cell) != blocked_cost; }
    std::optional<Cell> next_cell(Cell cell) const;

private:
    Cell goal_;
    std::array<int, navigation_columns * navigation_rows> costs_;
    std::array<Cell, navigation_columns * navigation_rows> next_{};
};

}  // namespace crowd
