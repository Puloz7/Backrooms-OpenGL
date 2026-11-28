// ============================================================
//  Backrooms — 第一视角低恐后室场景（C++ / OpenGL 3.3 Core）
//  所有几何、纹理、光照均在运行时由代码生成，无任何外部素材文件。
// ============================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "Shader.h"
#include "Camera.h"
#include "Maze.h"

#ifndef SHADER_DIR
#define SHADER_DIR "shaders/"
#endif

// ---------- 常量 ----------
static const int   SCR_W = 1280;
static const int   SCR_H = 720;
static const int   MAP_SIZE = 210;              // 右上角小地图边长（像素）
static const float FOG_DENSITY = 0.052f;
static const glm::vec3 FOG_COLOR(0.145f, 0.140f, 0.095f);

// ---------- 全局 ----------
Maze   maze;
Camera camera(glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f);
float  lastX = SCR_W / 2.0f, lastY = SCR_H / 2.0f;
bool   firstMouse = true;
float  deltaTime = 0.0f, lastFrame = 0.0f;
unsigned int seedValue = 0;

bool       shotMode = false;
std::string shotFile;

// ---------- 回调 ----------
void framebuffer_size_callback(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}
void mouse_callback(GLFWwindow*, double xpos, double ypos)
{
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoff = (float)xpos - lastX;
    float yoff = lastY - (float)ypos;
    lastX = (float)xpos; lastY = (float)ypos;
    camera.ProcessMouseMovement(xoff, yoff);
}
void scroll_callback(GLFWwindow*, double, double yoff)
{
    camera.ProcessMouseScroll((float)yoff);
}

// ---------- 输入与移动（含碰撞 / 边界约束 / 地形跟随）----------
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float speed = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 6.0f : 3.2f;

    glm::vec3 flatFront = glm::normalize(glm::vec3(camera.Front.x, 0.0f, camera.Front.z));
    glm::vec3 flatRight = glm::normalize(glm::vec3(camera.Right.x, 0.0f, camera.Right.z));
    glm::vec3 move(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) move += flatFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) move -= flatFront;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) move += flatRight;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) move -= flatRight;

    if (glm::length(move) > 0.001f) {
        move = glm::normalize(move);
        float v = speed * deltaTime;
        float nx = camera.Position.x + move.x * v;
        float nz = camera.Position.z + move.z * v;
        // 分轴滑动碰撞
        if (!maze.isBlocked(nx, camera.Position.z, Maze::PLAYER_R)) camera.Position.x = nx;
        if (!maze.isBlocked(camera.Position.x, nz, Maze::PLAYER_R)) camera.Position.z = nz;
    }
    // 视点始终贴合地形，既不钻地也不穿天花板
    camera.Position.y = maze.heightAt(camera.Position.x, camera.Position.z) + Maze::EYE;
}

// ---------- 截图工具：写 PPM（无需任何外部库）----------
void savePPM(const std::string& path, int w, int h)
{
    std::vector<unsigned char> px((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) { std::cerr << "Cannot open screenshot file: " << path << "\n"; return; }
    std::fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w; ++x) {
            unsigned char* p = &px[((size_t)y * w + x) * 4];
            std::fwrite(p, 1, 3, f);
        }
    }
    std::fclose(f);
    std::cout << "Screenshot saved: " << path << "\n";
}

int main(int argc, char** argv)
{
    // ---------- 命令行参数（用于复现与截图，不影响正常游玩）----------
    seedValue = (unsigned int)std::time(nullptr);
    bool customPos = false;
    float px = 0, pz = 0, pyaw = -90.0f, ppitch = 0.0f;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) seedValue = (unsigned int)std::atoi(argv[++i]);
        else if (a == "--pos" && i + 4 < argc) {
            px = (float)std::atof(argv[++i]);
            pz = (float)std::atof(argv[++i]);
            pyaw = (float)std::atof(argv[++i]);
            ppitch = (float)std::atof(argv[++i]);
            customPos = true;
        } else if (a == "--shot" && i + 1 < argc) {
            shotFile = argv[++i];
            shotMode = true;
        }
    }

    maze.generate(seedValue);
    if (customPos) {
        camera.Position = { px, maze.heightAt(px, pz) + Maze::EYE, pz };
        camera.Yaw = pyaw;
        camera.Pitch = ppitch;
    } else {
        camera.Position = maze.spawnPos;
        camera.Yaw = maze.spawnYaw;
        camera.Pitch = 0.0f;
    }
    camera.ProcessMouseMovement(0.0f, 0.0f, false); // 依据 Yaw/Pitch 刷新前/右向量
    std::cout << "Seed: " << seedValue
              << " | Lights: " << maze.lightPos.size()
              << " | Vertices: " << maze.vertices.size() << "\n";

    // ---------- GLFW / GLAD ----------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(SCR_W, SCR_H, "Backrooms - loading...", nullptr, nullptr);
    if (!window) { std::cerr << "Failed to create GLFW window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n"; return -1;
    }
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    if (!shotMode) glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    std::string dir = SHADER_DIR;
    Shader sceneShader((dir + "scene.vert").c_str(), (dir + "scene.frag").c_str());
    Shader dustShader((dir + "dust.vert").c_str(),  (dir + "dust.frag").c_str());
    Shader mapShader((dir + "map.vert").c_str(),   (dir + "map.frag").c_str());

    // ---------- 场景 VAO ----------
    unsigned int sceneVAO = 0, sceneVBO = 0;
    glGenVertexArrays(1, &sceneVAO);
    glGenBuffers(1, &sceneVBO);
    glBindVertexArray(sceneVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sceneVBO);
    glBufferData(GL_ARRAY_BUFFER, maze.vertices.size() * sizeof(Vertex), maze.vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glBindVertexArray(0);

    // ---------- 尘埃 VAO ----------
    std::vector<float> dustData;
    for (const glm::vec3& p : maze.dustPos) {
        dustData.push_back(p.x); dustData.push_back(p.y); dustData.push_back(p.z);
    }
    unsigned int dustVAO = 0, dustVBO = 0;
    glGenVertexArrays(1, &dustVAO);
    glGenBuffers(1, &dustVBO);
    glBindVertexArray(dustVAO);
    glBindBuffer(GL_ARRAY_BUFFER, dustVBO);
    glBufferData(GL_ARRAY_BUFFER, dustData.size() * sizeof(float), dustData.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // ---------- 小地图静态几何 ----------
    std::vector<float> mapData; // 每顶点: x, y(即世界 z), r, g, b
    auto mapQuad = [&](float x0, float y0, float x1, float y1, const glm::vec3& col) {
        float v[6][5] = {
            { x0,y0,col.r,col.g,col.b }, { x1,y0,col.r,col.g,col.b }, { x1,y1,col.r,col.g,col.b },
            { x0,y0,col.r,col.g,col.b }, { x1,y1,col.r,col.g,col.b }, { x0,y1,col.r,col.g,col.b }
        };
        for (auto& q : v) for (float f : q) mapData.push_back(f);
    };
    glm::vec3 floorCol(0.10f, 0.09f, 0.065f);
    glm::vec3 wallCol(0.86f, 0.80f, 0.52f);
    for (int x = 0; x < Maze::W; ++x) {
        for (int z = 0; z < Maze::H; ++z) {
            mapQuad(x + 0.06f, z + 0.06f, x + 0.94f, z + 0.94f, floorCol);
            const float wt = 0.10f;
            if (maze.walls[x][z][0]) mapQuad(x, z - wt / 2, x + 1, z + wt / 2, wallCol);
            if (maze.walls[x][z][3]) mapQuad(x - wt / 2, z, x + wt / 2, z + 1, wallCol);
            if (z == Maze::H - 1 && maze.walls[x][z][2]) mapQuad(x, z + 1 - wt / 2, x + 1, z + 1 + wt / 2, wallCol);
            if (x == Maze::W - 1 && maze.walls[x][z][1]) mapQuad(x + 1 - wt / 2, z, x + 1 + wt / 2, z + 1, wallCol);
        }
    }
    for (const glm::vec3& lp : maze.lightPos) {
        float mx = lp.x / Maze::CELL, mz = lp.z / Maze::CELL;
        mapQuad(mx - 0.14f, mz - 0.14f, mx + 0.14f, mz + 0.14f, glm::vec3(1.0f, 0.90f, 0.55f));
    }
    unsigned int mapVAO = 0, mapVBO = 0;
    glGenVertexArrays(1, &mapVAO);
    glGenBuffers(1, &mapVBO);
    glBindVertexArray(mapVAO);
    glBindBuffer(GL_ARRAY_BUFFER, mapVBO);
    glBufferData(GL_ARRAY_BUFFER, mapData.size() * sizeof(float), mapData.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // ---------- 小地图玩家箭头（动态）----------
    unsigned int playerVAO = 0, playerVBO = 0;
    glGenVertexArrays(1, &playerVAO);
    glGenBuffers(1, &playerVBO);
    glBindVertexArray(playerVAO);
    glBindBuffer(GL_ARRAY_BUFFER, playerVBO);
    glBufferData(GL_ARRAY_BUFFER, 3 * 5 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    glm::mat4 mapProj = glm::ortho(-0.5f, (float)Maze::W - 0.5f,
                                   (float)Maze::H - 0.5f, -0.5f, -1.0f, 1.0f);
    glm::mat4 model = glm::mat4(1.0f);

    int   frames = 0;
    float lastTitle = 0.0f;

    // ---------- 渲染循环 ----------
    while (!glfwWindowShouldClose(window)) {
        float current = (float)glfwGetTime();
        deltaTime = current - lastFrame;
        lastFrame = current;

        processInput(window);

        glClearColor(FOG_COLOR.r, FOG_COLOR.g, FOG_COLOR.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 proj = glm::perspective(glm::radians(camera.Zoom),
                                          (float)SCR_W / (float)SCR_H, 0.1f, 120.0f);

        // --- 主场景 ---
        sceneShader.use();
        sceneShader.setMat4("uModel", model);
        sceneShader.setMat4("uView", view);
        sceneShader.setMat4("uProjection", proj);
        sceneShader.setVec3("uCamPos", camera.Position);
        sceneShader.setFloat("uTime", current);
        sceneShader.setVec3("uFogColor", FOG_COLOR);
        sceneShader.setFloat("uFogDensity", FOG_DENSITY);
        int lc = (int)maze.lightPos.size();
        sceneShader.setInt("uLightCount", lc);
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "uLightPos[0]"), lc,
                     reinterpret_cast<const float*>(maze.lightPos.data()));
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "uLightColor[0]"), lc,
                     reinterpret_cast<const float*>(maze.lightColor.data()));
        glBindVertexArray(sceneVAO);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)maze.vertices.size());

        // --- 尘埃 ---
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        dustShader.use();
        dustShader.setMat4("uView", view);
        dustShader.setMat4("uProjection", proj);
        dustShader.setFloat("uTime", current);
        glBindVertexArray(dustVAO);
        glDrawArrays(GL_POINTS, 0, (GLsizei)maze.dustPos.size());
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        // --- 右上角俯视小地图 ---
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_SCISSOR_TEST);
        int mx0 = SCR_W - MAP_SIZE - 12, my0 = SCR_H - MAP_SIZE - 12;
        glViewport(mx0, my0, MAP_SIZE, MAP_SIZE);
        glScissor(mx0, my0, MAP_SIZE, MAP_SIZE);
        glClearColor(0.02f, 0.02f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);

        mapShader.use();
        mapShader.setMat4("uProj", mapProj);
        glBindVertexArray(mapVAO);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(mapData.size() / 5));

        float pmx = camera.Position.x / Maze::CELL;
        float pmz = camera.Position.z / Maze::CELL;
        float yaw = glm::radians(camera.Yaw);
        glm::vec2 fdir(cos(yaw), sin(yaw));
        glm::vec2 perp(-fdir.y, fdir.x);
        glm::vec2 c(pmx, pmz);
        glm::vec2 tip = c + fdir * 0.42f;
        glm::vec2 b1 = c - fdir * 0.26f + perp * 0.28f;
        glm::vec2 b2 = c - fdir * 0.26f - perp * 0.28f;
        float pd[15] = {
            tip.x, tip.y, 1.0f, 0.20f, 0.10f,
            b1.x,  b1.y,  1.0f, 0.20f, 0.10f,
            b2.x,  b2.y,  1.0f, 0.20f, 0.10f
        };
        glBindBuffer(GL_ARRAY_BUFFER, playerVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(pd), pd);
        glBindVertexArray(playerVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glBindVertexArray(0);
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);
        glViewport(0, 0, SCR_W, SCR_H);

        // --- 标题栏：周期刷新 FPS 与坐标 ---
        ++frames;
        if (current - lastTitle >= 1.0f) {
            float fps = frames / (current - lastTitle);
            char title[256];
            std::snprintf(title, sizeof(title),
                          "Backrooms | FPS: %.0f | Pos: (%.1f, %.1f, %.1f) | Seed: %u",
                          fps, camera.Position.x, camera.Position.y, camera.Position.z, seedValue);
            glfwSetWindowTitle(window, title);
            frames = 0;
            lastTitle = current;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        if (shotMode && current > 1.1f) {
            savePPM(shotFile, SCR_W, SCR_H);
            glfwSetWindowShouldClose(window, true);
        }
    }

    glDeleteVertexArrays(1, &sceneVAO);
    glDeleteBuffers(1, &sceneVBO);
    glDeleteVertexArrays(1, &dustVAO);
    glDeleteBuffers(1, &dustVBO);
    glDeleteVertexArrays(1, &mapVAO);
    glDeleteBuffers(1, &mapVBO);
    glDeleteVertexArrays(1, &playerVAO);
    glDeleteBuffers(1, &playerVBO);
    glfwTerminate();
    return 0;
}
