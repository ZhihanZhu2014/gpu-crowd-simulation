#include "demo_scene.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

using Color = std::array<GLubyte, 3>;
constexpr Color obstacle_color{92, 112, 135};
constexpr Color goal_color{247, 183, 91};
constexpr Color arrow_color{52, 82, 109};
constexpr Color agent_color{148, 228, 249};

void on_glfw_error(int code, const char* message)
{
    std::cerr << "GLFW error " << code << ": " << message << '\n';
}

void on_key(GLFWwindow* window, int key, int, int action, int)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

void draw_navigation(const crowd::FlowField& field)
{
    glBegin(GL_QUADS);
    for (int y = 0; y < crowd::navigation_rows; ++y) {
        for (int x = 0; x < crowd::navigation_columns; ++x) {
            const crowd::Cell cell{x, y};
            if (cell == field.goal()) {
                glColor3ubv(goal_color.data());
            } else if (!field.walkable(cell)) {
                glColor3ubv(obstacle_color.data());
            } else {
                continue;
            }
            const float left = x * crowd::navigation_cell_size;
            const float bottom = y * crowd::navigation_cell_size;
            const float right = left + crowd::navigation_cell_size;
            const float top = bottom + crowd::navigation_cell_size;
            glVertex2f(left, bottom);
            glVertex2f(right, bottom);
            glVertex2f(right, top);
            glVertex2f(left, top);
        }
    }
    glEnd();

    glColor3ubv(arrow_color.data());
    glBegin(GL_LINES);
    for (int y = 0; y < crowd::navigation_rows; ++y) {
        for (int x = 0; x < crowd::navigation_columns; ++x) {
            const auto next = field.next_cell({x, y});
            if (!next) {
                continue;
            }
            const auto [cx, cy] = crowd::cell_center({x, y});
            const float dx = static_cast<float>(next->x - x);
            const float dy = static_cast<float>(next->y - y);
            const float tip_x = cx + 0.9f * dx;
            const float tip_y = cy + 0.9f * dy;
            glVertex2f(cx - 0.65f * dx, cy - 0.65f * dy);
            glVertex2f(tip_x, tip_y);
            glVertex2f(tip_x, tip_y);
            glVertex2f(cx + 0.45f * dx - 0.3f * dy, cy + 0.45f * dy + 0.3f * dx);
            glVertex2f(tip_x, tip_y);
            glVertex2f(cx + 0.45f * dx + 0.3f * dy, cy + 0.45f * dy - 0.3f * dx);
        }
    }
    glEnd();
}

void draw(const std::vector<crowd::Agent>& agents, GLuint map_geometry, int width, int height)
{
    const float scale = std::min(width / crowd::world_width, height / crowd::world_height);
    const int view_width = static_cast<int>(scale * crowd::world_width);
    const int view_height = static_cast<int>(scale * crowd::world_height);
    glViewport((width - view_width) / 2, (height - view_height) / 2,
               view_width, view_height);
    glClearColor(0.027f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, crowd::world_width, 0, crowd::world_height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glCallList(map_geometry);
    glPointSize(5.0f);
    glColor3ubv(agent_color.data());
    glBegin(GL_POINTS);
    for (const auto& agent : agents) {
        glVertex2f(agent.position.x, agent.position.y);
    }
    glEnd();
}

std::vector<unsigned char> read_back_buffer(int width, int height)
{
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    return pixels;
}

bool contains_color(const std::vector<unsigned char>& pixels, const Color& color)
{
    for (std::size_t i = 0; i < pixels.size(); i += 4) {
        if (std::abs(pixels[i] - color[0]) <= 2
            && std::abs(pixels[i + 1] - color[1]) <= 2
            && std::abs(pixels[i + 2] - color[2]) <= 2) {
            return true;
        }
    }
    return false;
}

bool run(GLFWwindow* window, bool smoke, crowd::Simulation& simulation, GLuint map_geometry)
{
    const double start_time = glfwGetTime();
    double previous_time = start_time;
    double accumulated_time = 0;
    std::size_t steps = 0;
    std::vector<unsigned char> first_frame;
    bool smoke_passed = false;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        const double now = glfwGetTime();
        if (smoke && now - start_time > 5.0) {
            std::cerr << "Viewer smoke test timed out waiting for two rendered frames.\n";
            return false;
        }
        // Limit catch-up work after a stall. Every simulated step still has the same dt.
        accumulated_time += std::min(now - previous_time, 0.1);
        previous_time = now;
        while (accumulated_time >= crowd::fixed_time_step) {
            simulation.step();
            accumulated_time -= crowd::fixed_time_step;
            ++steps;
        }

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            glfwWaitEventsTimeout(0.05);
            continue;
        }
        draw(simulation.agents(), map_geometry, width, height);

        if (smoke && (first_frame.empty() || steps >= 60)) {
            auto pixels = read_back_buffer(width, height);
            if (glGetError() != GL_NO_ERROR || !contains_color(pixels, agent_color)
                || !contains_color(pixels, obstacle_color) || !contains_color(pixels, goal_color)
                || !contains_color(pixels, arrow_color)) {
                std::cerr << "Viewer smoke test could not read every navigation scene layer.\n";
                return false;
            }
            if (first_frame.empty()) {
                first_frame.swap(pixels);
            } else {
                smoke_passed = first_frame.size() == pixels.size() && first_frame != pixels;
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
        }
        glfwSwapBuffers(window);
    }

    if (smoke && !smoke_passed) {
        std::cerr << "Viewer smoke test did not observe moving agents.\n";
    }
    if (smoke_passed) {
        std::cout << "Viewer rendered the wall, goal, flow arrows and moving agents after "
                  << steps << " fixed steps.\n";
    }
    return !smoke || smoke_passed;
}

}  // namespace

int main(int argc, char** argv)
{
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke";
    if (argc != 1 && !smoke) {
        std::cerr << "Usage: crowd_viewer [--smoke]\n";
        return 1;
    }

    glfwSetErrorCallback(on_glfw_error);
    if (!glfwInit()) {
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    if (smoke) {
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    }
    GLFWwindow* window = glfwCreateWindow(960, 600, "GPU Crowd Simulation | Flow field",
                                          nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(window, on_key);
    std::cout << "OpenGL " << glGetString(GL_VERSION)
              << " | " << glGetString(GL_RENDERER) << '\n';

    auto simulation = crowd::make_navigation_demo();
    const GLuint map_geometry = glGenLists(1);
    bool passed = false;
    if (map_geometry == 0) {
        std::cerr << "Could not allocate OpenGL geometry for the navigation map.\n";
    } else {
        // HW7's atom viewer also precompiled reusable geometry into a display list.
        glNewList(map_geometry, GL_COMPILE);
        draw_navigation(*simulation.flow_field());
        glEndList();
        passed = run(window, smoke, simulation, map_geometry);
        glDeleteLists(map_geometry, 1);
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return passed ? 0 : 1;
}
