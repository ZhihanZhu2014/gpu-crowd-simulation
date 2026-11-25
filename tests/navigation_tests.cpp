#include "demo_scene.h"
#include "navigation.h"
#include "simulation.h"

#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

using crowd::Cell;
using crowd::FlowField;
using crowd::Simulation;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::vector<Cell> wall(int height)
{
    std::vector<Cell> cells;
    for (int row = 0; row < height; ++row) {
        cells.push_back({11, row});
    }
    return cells;
}

void check_flow_field()
{
    const FlowField field(wall(10), {13, 6});
    Cell cell{10, 6};
    const int start_cost = field.cost(cell);
    require(start_cost == 11, "BFS must find the shortest route around the wall");
    require(field.cost(field.goal()) == 0 && !field.next_cell(field.goal()),
            "The goal must have zero cost and no outgoing direction");
    require(field.cost({11, 6}) == FlowField::blocked_cost && !field.next_cell({11, 6}),
            "Blocked cells must have no outgoing direction");
    require(!field.walkable(crowd::cell_at({-1, 2})), "Outside positions must be rejected");
    require(crowd::cell_at({crowd::world_width, crowd::world_height})
                == Cell{crowd::navigation_columns - 1, crowd::navigation_rows - 1},
            "The outer world edge must map to the final navigation cell");

    bool used_opening = false;
    for (int step = 0; step < start_cost; ++step) {
        const auto next = field.next_cell(cell);
        require(next && field.cost(*next) == field.cost(cell) - 1,
                "Each flow direction must lower the cost by one");
        require(std::abs(next->x - cell.x) + std::abs(next->y - cell.y) == 1,
                "Each flow direction must point to a four-connected neighbor");
        cell = *next;
        used_opening = used_opening || (cell == Cell{11, 10});
    }
    require(cell == field.goal() && used_opening, "The shortest path must go around the wall");
}

void check_unreachable_and_collision()
{
    const FlowField sealed(wall(crowd::navigation_rows), {13, 6});
    const Cell separated{10, 6};
    require(sealed.walkable(separated) && sealed.cost(separated) == FlowField::unreachable_cost
                && !sealed.next_cell(separated),
            "A separated walkable cell must be unreachable and have no flow direction");
    Simulation stationary({{crowd::cell_center(separated), {}}}, {}, sealed);
    stationary.step();
    require(stationary.agents().front().velocity.x == 0
                && stationary.agents().front().velocity.y == 0,
            "An unreachable agent at rest must receive no goal steering");

    Simulation sliding({{{43.95f, 25}, {8, 4}}}, {}, sealed);
    sliding.step();
    const auto& slide = sliding.agents().front();
    require(slide.position.x == 43.95f && slide.velocity.x == 0
                && slide.position.y > 25 && slide.velocity.y == 4,
            "A wall must stop the normal component and allow tangential movement");

    const FlowField corner({{11, 6}, {10, 7}}, {13, 6});
    Simulation diagonal({{{43.98f, 27.98f}, {5, 5}}}, {}, corner);
    diagonal.step();
    const auto& stopped = diagonal.agents().front();
    require(crowd::cell_at(stopped.position) == separated
                && stopped.velocity.x == 0 && stopped.velocity.y == 0,
            "An agent cannot cut diagonally between two blocked cells");
}

void check_initial_positions()
{
    bool rejected_goal = false;
    try {
        FlowField invalid({{11, 6}}, {11, 6});
    } catch (const std::invalid_argument&) {
        rejected_goal = true;
    }
    require(rejected_goal, "A blocked goal must be rejected");

    bool rejected_agent = false;
    try {
        Simulation invalid({{crowd::cell_center({11, 6}), {}}}, {},
                           FlowField({{11, 6}}, {13, 6}));
    } catch (const std::invalid_argument&) {
        rejected_agent = true;
    }
    require(rejected_agent, "An agent cannot start inside an obstacle");
}

void check_agent_detour()
{
    const FlowField field(wall(10), {13, 6});
    Simulation simulation({{crowd::cell_center({10, 6}), {8, 0}}}, {}, field);
    bool used_opening = false;
    for (int step = 0; step < 900; ++step) {
        simulation.step();
        const Cell cell = crowd::cell_at(simulation.agents().front().position);
        require(field.walkable(cell), "The detouring agent must stay in walkable cells");
        used_opening = used_opening || (cell.x == 11 && cell.y >= 10);
        if (cell == field.goal()) {
            require(used_opening, "The agent must reach the goal through the opening");
            return;
        }
    }
    throw std::runtime_error("The agent did not reach the goal in 900 steps");
}

void check_demo_crowd()
{
    auto simulation = crowd::make_navigation_demo();
    const FlowField& field = *simulation.flow_field();
    std::vector<bool> reached(simulation.agents().size());
    std::size_t arrivals = 0;
    for (int step = 0; step < 1800; ++step) {
        simulation.step();
        for (std::size_t i = 0; i < simulation.agents().size(); ++i) {
            const auto& agent = simulation.agents()[i];
            const auto [vx, vy] = agent.velocity;
            const Cell cell = crowd::cell_at(agent.position);
            require(field.walkable(cell), "Every crowd center must stay in walkable cells");
            require(std::isfinite(vx) && std::isfinite(vy)
                        && std::hypot(vx, vy) <= crowd::max_speed + 0.0001f,
                    "The demo crowd must keep finite, bounded velocities");
            if (!reached[i] && cell == field.goal()) {
                reached[i] = true;
                ++arrivals;
            }
        }
    }
    std::cout << "Demo wall detour: " << arrivals << '/' << reached.size()
              << " agents visited the goal within 1800 steps.\n";
    require(arrivals >= reached.size() * 3 / 4, "Most demo agents must reach the goal");
}

}  // namespace

int main()
{
    try {
        check_flow_field();
        check_unreachable_and_collision();
        check_initial_positions();
        check_agent_detour();
        check_demo_crowd();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
