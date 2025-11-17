

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <iostream>
#include <chrono>
#include <cmath>
#include <string>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

float camRadius = 3.0f;
float camAzimuth = 0.0f;
float camElevation = glm::radians(15.0f);
float camSpeed = glm::radians(60.0f);

float lastTime = 0.0f;

const char* vertexSrc = R"(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    gl_Position = projection * view * model * vec4(aPos,1.0);
}
)";

const char* fragmentSrc = R"(
#version 330 core
uniform vec3 objectColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(objectColor, 1.0);
}
)";

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0; glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
        std::string log(len, '\0');
        glGetShaderInfoLog(s, len, nullptr, &log[0]);
        std::cerr << "Shader compile error: " << log << "\n";
    }
    return s;
}


void buildFilledBox(GLuint& vao, GLuint& vbo, float halfW = 0.4f, float halfH = 0.4f, float depth = 0.2f) {
    float z0 = 0.0f;
    float z1 = -depth;

    std::vector<float> data;

    auto pushTri = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c) {
        data.push_back(a.x); data.push_back(a.y); data.push_back(a.z);
        data.push_back(b.x); data.push_back(b.y); data.push_back(b.z);
        data.push_back(c.x); data.push_back(c.y); data.push_back(c.z);
        };

    pushTri({ -halfW,-halfH,z0 }, { halfW,-halfH,z0 }, { halfW, halfH,z0 });
    pushTri({ halfW, halfH,z0 }, { -halfW, halfH,z0 }, { -halfW,-halfH,z0 });

    pushTri({ halfW,-halfH,z1 }, { -halfW,-halfH,z1 }, { -halfW, halfH,z1 });
    pushTri({ -halfW, halfH,z1 }, { halfW, halfH,z1 }, { halfW,-halfH,z1 });

    pushTri({ -halfW, halfH,z0 }, { halfW, halfH,z0 }, { halfW, halfH,z1 });
    pushTri({ halfW, halfH,z1 }, { -halfW, halfH,z1 }, { -halfW, halfH,z0 });

    pushTri({ -halfW,-halfH,z1 }, { halfW,-halfH,z1 }, { halfW,-halfH,z0 });
    pushTri({ halfW,-halfH,z0 }, { -halfW,-halfH,z0 }, { -halfW,-halfH,z1 });

    pushTri({ halfW,-halfH,z0 }, { halfW,-halfH,z1 }, { halfW, halfH,z1 });
    pushTri({ halfW, halfH,z1 }, { halfW, halfH,z0 }, { halfW,-halfH,z0 });

    pushTri({ -halfW,-halfH,z1 }, { -halfW,-halfH,z0 }, { -halfW, halfH,z0 });
    pushTri({ -halfW, halfH,z0 }, { -halfW, halfH,z1 }, { -halfW,-halfH,z1 });

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void buildFlatCircle(GLuint& vao, GLuint& vbo, float R = 0.35f, int segs = 64) {
    std::vector<float> data;
    // center
    data.push_back(0.0f); data.push_back(0.0f); data.push_back(0.0f);
    for (int i = 0;i <= segs;i++) {
        float a = (float)i / segs * 2.0f * M_PI;
        data.push_back(cos(a) * R);
        data.push_back(sin(a) * R);
        data.push_back(0.0f);
    }
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void buildArrow(GLuint& vao, GLuint& vbo, bool vertical = true) {
    std::vector<float> data;
    if (vertical) {
        float w = 0.02f, len = 0.32f, z = 0.0f;
        data.insert(data.end(), { -w,0.0f,z,  w,0.0f,z,  -w,len * 0.55f,z });
        data.insert(data.end(), { w,0.0f,z,  w,len * 0.55f,z,  -w,len * 0.55f,z });
        data.insert(data.end(), { -0.06f,len * 0.55f,z, 0.06f,len * 0.55f,z, 0.0f,len * 0.75f,z });
    }
    else {
        float h = 0.16f, w = 0.02f, z = 0.0f;
        data.insert(data.end(), { 0.0f,-w,z, h * 0.6f,-w,z, 0.0f,w,z });
        data.insert(data.end(), { h * 0.6f,-w,z, h * 0.6f,w,z, 0.0f,w,z });
        data.insert(data.end(), { h * 0.6f,-0.06f,z, h * 0.6f,0.06f,z, h * 0.9f,0.0f,z });
    }
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void buildRodAndBob(GLuint& rodVAO, GLuint& rodVBO, GLuint& bobVAO, GLuint& bobVBO) {
    float rodH = 0.7f, w = 0.01f, z = 0.0f;
    float rodData[] = {
        -w,0.0f,z,  w,0.0f,z,  -w,-rodH,z,  w,-rodH,z
    };
    unsigned int rodIdx[] = { 0,1,2, 1,3,2 };
    glGenVertexArrays(1, &rodVAO);
    glGenBuffers(1, &rodVBO);
    GLuint rodEBO;
    glGenBuffers(1, &rodEBO);
    glBindVertexArray(rodVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rodVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(rodData), rodData, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rodEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(rodIdx), rodIdx, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    int segs = 24;
    float R = 0.05f;
    std::vector<float> data;
    data.push_back(0.0f); data.push_back(-rodH); data.push_back(0.0f);
    for (int i = 0;i <= segs;i++) {
        float a = (float)i / segs * 2.0f * M_PI;
        data.push_back(cos(a) * R); data.push_back(sin(a) * R - rodH); data.push_back(0.0f);
    }
    glGenVertexArrays(1, &bobVAO);
    glGenBuffers(1, &bobVBO);
    glBindVertexArray(bobVAO);
    glBindBuffer(GL_ARRAY_BUFFER, bobVBO);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void processKeys(GLFWwindow* win, float dt) {
    if (glfwGetKey(win, GLFW_KEY_LEFT) == GLFW_PRESS) camAzimuth -= camSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS) camAzimuth += camSpeed * dt;
    if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) camRadius -= 1.5f * dt;
    if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) camRadius += 1.5f * dt;
    if (camRadius < 1.5f) camRadius = 1.5f;
    if (camRadius > 6.0f) camRadius = 6.0f;
    if (glfwGetKey(win, GLFW_KEY_UP) == GLFW_PRESS) camElevation += glm::radians(30.0f) * dt;
    if (glfwGetKey(win, GLFW_KEY_DOWN) == GLFW_PRESS) camElevation -= glm::radians(30.0f) * dt;
    if (camElevation > glm::radians(80.0f)) camElevation = glm::radians(80.0f);
    if (camElevation < glm::radians(-10.0f)) camElevation = glm::radians(-10.0f);
}

int main() {
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(900, 700, "Simple 3D Clock", nullptr, nullptr);
    if (!window) { std::cerr << "Window creation failed\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cerr << "Glad failed\n"; return -1; }
    glEnable(GL_DEPTH_TEST);

    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs); glDeleteShader(fs);

    GLuint boxVAO, boxVBO;
    buildFilledBox(boxVAO, boxVBO, 0.4f, 0.4f, 0.2f);

    GLuint circleVAO, circleVBO;
    const int circleSegs = 64;
    buildFlatCircle(circleVAO, circleVBO, 0.35f, circleSegs);

    GLuint arrowMinuteVAO, arrowMinuteVBO;
    buildArrow(arrowMinuteVAO, arrowMinuteVBO, true);
    GLuint arrowHourVAO, arrowHourVBO;
    buildArrow(arrowHourVAO, arrowHourVBO, false);

    GLuint rodVAO, rodVBO, bobVAO, bobVBO;
    buildRodAndBob(rodVAO, rodVBO, bobVAO, bobVBO);

    auto tStart = std::chrono::high_resolution_clock::now();
    lastTime = 0.0f;

    GLint modelLoc = glGetUniformLocation(prog, "model");
    GLint viewLoc = glGetUniformLocation(prog, "view");
    GLint projLoc = glGetUniformLocation(prog, "projection");
    GLint colorLoc = glGetUniformLocation(prog, "objectColor");

    while (!glfwWindowShouldClose(window)) {
        auto now = std::chrono::high_resolution_clock::now();
        float time = std::chrono::duration<float>(now - tStart).count();
        float dt = time - lastTime;
        lastTime = time;

        processKeys(window, dt);

        float cx = camRadius * cos(camElevation) * sin(camAzimuth);
        float cy = camRadius * sin(camElevation);
        float cz = camRadius * cos(camElevation) * cos(camAzimuth);
        glm::vec3 camPos(cx, cy, cz);
        glm::mat4 view = glm::lookAt(camPos, glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));

        int w, h; glfwGetFramebufferSize(window, &w, &h);
        float aspect = (h == 0) ? 1.0f : (float)w / (float)h;
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

        glViewport(0, 0, w, h);
        glClearColor(1, 1, 1, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(prog);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(proj));

        glm::mat4 cubeModel = glm::mat4(1.0f);
        cubeModel = glm::rotate(cubeModel, glm::radians(-18.0f), glm::vec3(1, 0, 0));
        cubeModel = glm::rotate(cubeModel, glm::radians(22.0f), glm::vec3(0, 1, 0));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(cubeModel));
        glUniform3f(colorLoc, 0.76f, 0.60f, 0.42f);
        glBindVertexArray(boxVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);

        {
            glm::mat4 model = cubeModel;
            model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0015f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(colorLoc, 0.95f, 0.95f, 0.88f);
            glBindVertexArray(circleVAO);
            glDrawArrays(GL_TRIANGLE_FAN, 0, circleSegs + 2); 
            glBindVertexArray(0);

            glUniform3f(colorLoc, 0.0f, 0.0f, 0.0f);
           
            glBindVertexArray(circleVAO);
            glDrawArrays(GL_LINE_LOOP, 1, circleSegs + 1);
            glBindVertexArray(0);
        }

       
        {
            float minuteDeg = -time * 6.0f; 
            glm::mat4 model = cubeModel;
            model = glm::translate(model, glm::vec3(0, 0, 0.003f));
            model = glm::rotate(model, glm::radians(minuteDeg), glm::vec3(0, 0, 1));
            model = glm::scale(model, glm::vec3(1.0f, 1.0f, 1.0f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(colorLoc, 0.0f, 0.0f, 0.0f);
            glBindVertexArray(arrowMinuteVAO);
            glDrawArrays(GL_TRIANGLES, 0, 9);
            glBindVertexArray(0);
        }

        {
            float hourDeg = -time * 0.5f; 
            glm::mat4 model = cubeModel;
            model = glm::translate(model, glm::vec3(0, 0, 0.0035f)); 
            model = glm::rotate(model, glm::radians(hourDeg), glm::vec3(0, 0, 1));
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(0, 0, 1));
            model = glm::scale(model, glm::vec3(1.0f, 1.0f, 1.0f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(colorLoc, 0.0f, 0.0f, 0.0f);
            glBindVertexArray(arrowHourVAO);
            glDrawArrays(GL_TRIANGLES, 0, 9);
            glBindVertexArray(0);
        }

        {
            glm::mat4 model = cubeModel;
            model = glm::translate(model, glm::vec3(0, 0, 0.004f));
            model = glm::scale(model, glm::vec3(0.06f, 0.06f, 1.0f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(colorLoc, 0.0f, 0.0f, 0.0f);
            glBindVertexArray(circleVAO);
            glDrawArrays(GL_TRIANGLE_FAN, 0, circleSegs + 2);
            glBindVertexArray(0);
        }

        float pendAmpDeg = 20.0f, pendFreq = 1.5f;
        float pendAngle = glm::radians(pendAmpDeg) * sin(time * pendFreq);
        glm::vec3 pendPivot(0.0f, -0.15f, 0.002f);

        {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, pendPivot);
            model = glm::rotate(model, pendAngle, glm::vec3(0, 0, 1));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(colorLoc, 0.2f, 0.2f, 0.25f);
            glBindVertexArray(rodVAO);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }

        {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, pendPivot);
            model = glm::rotate(model, pendAngle, glm::vec3(0, 0, 1));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(colorLoc, 0.2f, 0.2f, 0.25f);
            glBindVertexArray(bobVAO);
            glDrawArrays(GL_TRIANGLE_FAN, 0, 26);
            glBindVertexArray(0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}