#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>


// Állapottér változók
float circleX = 300.0f, circleY = 300.0f, circleRadius = 50.0f;
// Kezdetben vízszintesen halad jobbra (3 pixel / képkocka sebességgel)
float velX = 0.2f, velY = 0.0f;
float lineY = 300.0f, lineHalfWidth = 100.0f, lineHalfHeight = 1.5f;

// Billentyűzet kezelése
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        if (key == GLFW_KEY_UP) lineY += 5.0f;
        if (key == GLFW_KEY_DOWN) lineY -= 5.0f;
    }
    // S billentyű: elindul 25 fokban
    if (key == GLFW_KEY_S && action == GLFW_PRESS) {
        float angleRad = 25.0f * (3.14159265f / 180.0f);
        velX = 0.2f * cos(angleRad); // 10.0f helyett 3.0f
        velY = 0.2f * sin(angleRad); // 10.0f helyett 3.0f
    
    }
}

// Shader beolvasó segédfüggvény
unsigned int createShaderProgram(const char* vertexPath, const char* fragmentPath) {
    auto readCode = [](const char* path) {
        std::ifstream file(path);
        if (!file.is_open()) { std::cout << "Hiba: Nem talalom a fajlt: " << path << std::endl; return std::string(""); }
        std::stringstream buffer; buffer << file.rdbuf(); return buffer.str();
        };

    std::string vCodeStr = readCode(vertexPath);
    std::string fCodeStr = readCode(fragmentPath);
    const char* vCode = vCodeStr.c_str();
    const char* fCode = fCodeStr.c_str();

    unsigned int vertex, fragment, program;
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vCode, NULL);
    glCompileShader(vertex);

    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fCode, NULL);
    glCompileShader(fragment);

    program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex); glDeleteShader(fragment);
    return program;
}

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(600, 600, "Beadando - CG", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(window, key_callback);

    // Ez a sor a kulcs a modern OpenGL függvények betöltéséhez!
    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK) {
        std::cout << "Hiba: GLEW inicializalasa sikertelen!" << std::endl;
        return -1;
    }

    // Négyzet geometria
    float vertices[] = { 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f };
    unsigned int indices[] = { 0, 1, 3, 1, 2, 3 };

    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO); glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Shaderek betöltése (fontos, hogy a .glsl fájlok jó helyen legyenek!)
    unsigned int circleShader = createShaderProgram("vertex_shader.glsl", "circle_fragment.glsl");
    unsigned int lineShader = createShaderProgram("vertex_shader.glsl", "line_fragment.glsl");

    glm::mat4 projection = glm::ortho(0.0f, 600.0f, 0.0f, 600.0f, -1.0f, 1.0f);

    while (!glfwWindowShouldClose(window)) {
        // --- FIZIKA ÉS ÜTKÖZÉS ---
        float nextX = circleX + velX;
        float nextY = circleY + velY;

        if (nextX + circleRadius > 600.0f) { nextX = 600.0f - circleRadius - ((nextX + circleRadius) - 600.0f); velX = -velX; }
        else if (nextX - circleRadius < 0.0f) { nextX = circleRadius + (0.0f - (nextX - circleRadius)); velX = -velX; }

        if (nextY + circleRadius > 600.0f) { nextY = 600.0f - circleRadius - ((nextY + circleRadius) - 600.0f); velY = -velY; }
        else if (nextY - circleRadius < 0.0f) { nextY = circleRadius + (0.0f - (nextY - circleRadius)); velY = -velY; }

        circleX = nextX; circleY = nextY;

        // Metszésvizsgálat a vonallal
        float closestX = std::max(300.0f - lineHalfWidth, std::min(circleX, 300.0f + lineHalfWidth));
        float closestY = std::max(lineY - lineHalfHeight, std::min(circleY, lineY + lineHalfHeight));
        bool isIntersecting = ((circleX - closestX) * (circleX - closestX) + (circleY - closestY) * (circleY - closestY)) <= (circleRadius * circleRadius);

        // --- RAJZOLÁS ---
        glClearColor(1.0f, 1.0f, 0.0f, 1.0f); // Sárga háttér
        glClear(GL_COLOR_BUFFER_BIT);

        // Vonal
        glUseProgram(lineShader);
        glUniformMatrix4fv(glGetUniformLocation(lineShader, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3f(glGetUniformLocation(lineShader, "u_color"), 0.0f, 0.0f, 1.0f); // Kék
        glm::mat4 modelLine = glm::translate(glm::mat4(1.0f), glm::vec3(300.0f, lineY, 0.0f));
        modelLine = glm::scale(modelLine, glm::vec3(lineHalfWidth, lineHalfHeight, 1.0f));
        glUniformMatrix4fv(glGetUniformLocation(lineShader, "model"), 1, GL_FALSE, glm::value_ptr(modelLine));
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Kör
        glUseProgram(circleShader);
        glUniformMatrix4fv(glGetUniformLocation(circleShader, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        if (!isIntersecting) {
            glUniform3f(glGetUniformLocation(circleShader, "u_centerColor"), 0.0f, 1.0f, 0.0f); // Zöld
            glUniform3f(glGetUniformLocation(circleShader, "u_borderColor"), 1.0f, 0.0f, 0.0f); // Piros
        }
        else {
            glUniform3f(glGetUniformLocation(circleShader, "u_centerColor"), 1.0f, 0.0f, 0.0f); // Piros
            glUniform3f(glGetUniformLocation(circleShader, "u_borderColor"), 0.0f, 1.0f, 0.0f); // Zöld
        }
        glm::mat4 modelCircle = glm::translate(glm::mat4(1.0f), glm::vec3(circleX, circleY, 0.0f));
        modelCircle = glm::scale(modelCircle, glm::vec3(circleRadius, circleRadius, 1.0f));
        glUniformMatrix4fv(glGetUniformLocation(circleShader, "model"), 1, GL_FALSE, glm::value_ptr(modelCircle));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}