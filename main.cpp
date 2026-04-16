#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>

std::vector<glm::vec2> controlPoints;
std::vector<glm::vec2> curvePoints;
int draggedPointIndex = -1;

// pontok méreter
float pointDiameter = 8.0f;
float pointRadius = pointDiameter / 2.0f;

void updateCurve() {
    curvePoints.clear();
    if (controlPoints.size() < 2) return;

    // görbe felbontás
    int resolution = 100;

    for (int i = 0; i <= resolution; ++i) {
        float t = (float)i / (float)resolution;
        std::vector<glm::vec2> temp = controlPoints;
        int n = temp.size();
        for (int r = 1; r < n; r++) {
            for (int j = 0; j < n - r; j++) {
                temp[j] = (1.0f - t) * temp[j] + t * temp[j + 1];
            }
        }
        curvePoints.push_back(temp[0]);
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    glm::vec2 mousePos((float)xpos, (float)ypos);

    // kattintás érz
    float hitRadius = pointRadius * 3.0f;

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            draggedPointIndex = -1;
            for (int i = 0; i < controlPoints.size(); ++i) {
                if (glm::length(controlPoints[i] - mousePos) <= hitRadius) {
                    draggedPointIndex = i; break;
                }
            }
            if (draggedPointIndex == -1) {
                controlPoints.push_back(mousePos);
                draggedPointIndex = controlPoints.size() - 1;
                updateCurve();
            }
        }
        else if (action == GLFW_RELEASE) {
            draggedPointIndex = -1;
        }
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
        for (auto it = controlPoints.begin(); it != controlPoints.end(); ++it) {
            if (glm::length(*it - mousePos) <= hitRadius) {
                controlPoints.erase(it);
                updateCurve();
                break;
            }
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    if (draggedPointIndex != -1) {
        controlPoints[draggedPointIndex] = glm::vec2((float)xpos, (float)ypos);
        updateCurve();
    }
}

unsigned int createShaderProgram(const char* vertexPath, const char* fragmentPath) {
    auto readCode = [](const char* path) {
        std::ifstream file(path);
        if (!file.is_open()) return std::string("");
        std::stringstream buffer; buffer << file.rdbuf(); return buffer.str();
        };
    std::string vCodeStr = readCode(vertexPath); std::string fCodeStr = readCode(fragmentPath);
    const char* vCode = vCodeStr.c_str(); const char* fCode = fCodeStr.c_str();
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vertex, 1, &vCode, NULL); glCompileShader(vertex);
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fragment, 1, &fCode, NULL); glCompileShader(fragment);
    unsigned int program = glCreateProgram(); glAttachShader(program, vertex); glAttachShader(program, fragment); glLinkProgram(program);
    glDeleteShader(vertex); glDeleteShader(fragment);
    return program;
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // ablak méret, cím
    GLFWwindow* window = glfwCreateWindow(800, 600, "Bezier Gorbe", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);

    glewExperimental = GL_TRUE;
    glewInit();

    unsigned int shaderProgram = createShaderProgram("bezier_vertex.glsl", "bezier_fragment.glsl");

    unsigned int dynVAO, dynVBO;
    glGenVertexArrays(1, &dynVAO);
    glGenBuffers(1, &dynVBO);
    glBindVertexArray(dynVAO);
    glBindBuffer(GL_ARRAY_BUFFER, dynVBO);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    std::vector<glm::vec2> circleVertices;
    int circleSegments = 32;
    for (int i = 0; i < circleSegments; i++) {
        float theta = 2.0f * 3.1415926f * float(i) / float(circleSegments);
        circleVertices.push_back(glm::vec2(pointRadius * cos(theta), pointRadius * sin(theta)));
    }

    unsigned int circleVAO, circleVBO;
    glGenVertexArrays(1, &circleVAO);
    glGenBuffers(1, &circleVBO);
    glBindVertexArray(circleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, circleVBO);
    glBufferData(GL_ARRAY_BUFFER, circleVertices.size() * sizeof(glm::vec2), circleVertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glm::mat4 projection = glm::ortho(0.0f, 800.0f, 600.0f, 0.0f, -1.0f, 1.0f);

    while (!glfwWindowShouldClose(window)) {

        // háttér
        glClearColor(0.9f, 0.9f, 0.9f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        if (controlPoints.size() >= 2) {
            glBindVertexArray(dynVAO);
            glBindBuffer(GL_ARRAY_BUFFER, dynVBO);
            glBufferData(GL_ARRAY_BUFFER, controlPoints.size() * sizeof(glm::vec2), controlPoints.data(), GL_DYNAMIC_DRAW);

            // poligon vastagság és szín
            glLineWidth(1.0f);
            glUniform3f(glGetUniformLocation(shaderProgram, "uColor"), 0.0f, 0.8f, 0.0f); // Zöld
            glm::mat4 model = glm::mat4(1.0f);
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_LINE_STRIP, 0, controlPoints.size());
        }

        if (curvePoints.size() >= 2) {
            glBindVertexArray(dynVAO);
            glBindBuffer(GL_ARRAY_BUFFER, dynVBO);
            glBufferData(GL_ARRAY_BUFFER, curvePoints.size() * sizeof(glm::vec2), curvePoints.data(), GL_DYNAMIC_DRAW);

            // görbe vastagsás és szin
            glLineWidth(3.0f);
            glUniform3f(glGetUniformLocation(shaderProgram, "uColor"), 0.0f, 0.0f, 1.0f); // Kék
            glDrawArrays(GL_LINE_STRIP, 0, curvePoints.size());
        }

        glBindVertexArray(circleVAO);

        // Kör színe
        glUniform3f(glGetUniformLocation(shaderProgram, "uColor"), 1.0f, 0.0f, 0.0f); // Piros

        for (const auto& pt : controlPoints) {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(pt.x, pt.y, 0.0f));
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLE_FAN, 0, circleVertices.size());
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}