#include "simulation.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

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

void draw(const std::vector<crowd::Agent>& agents, int width, int height)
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

    glPointSize(4.0f);
    glColor3ub(148, 228, 249);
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

bool contains_agents(const std::vector<unsigned char>& pixels)
{
    // Agent red is 148 and the background red is 7. Sample only the red channel.
    for (std::size_t red = 0; red < pixels.size(); red += 4) {
        if (pixels[red] > 100) {
            return true;
        }
    }
    return false;
}

bool run(GLFWwindow* window, bool smoke)
{
    auto simulation = crowd::Simulation::seeded(crowd::demo_agent_count, crowd::demo_seed);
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
        draw(simulation.agents(), width, height);

        if (smoke && (first_frame.empty() || steps >= 60)) {
            auto pixels = read_back_buffer(width, height);
            if (glGetError() != GL_NO_ERROR || !contains_agents(pixels)) {
                std::cerr << "Viewer smoke test could not read rendered agents.\n";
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
        std::cout << "Viewer rendered moving agents after " << steps << " fixed steps.\n";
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
    GLFWwindow* window = glfwCreateWindow(960, 600, "GPU Crowd Simulation | CPU naive",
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

    const bool passed = run(window, smoke);
    glfwDestroyWindow(window);
    glfwTerminate();
    return passed ? 0 : 1;
}
