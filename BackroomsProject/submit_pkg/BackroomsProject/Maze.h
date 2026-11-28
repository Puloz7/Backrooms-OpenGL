#pragma once
// Maze.h
// 程序化后室迷宫：迷宫生成、连续地形高度、几何数据构建、碰撞检测。
// 所有几何均由代码在运行时生成，不依赖任何外部模型/贴图/图片文件。

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <random>
#include <queue>
#include <cmath>
#include <algorithm>

// 顶点布局：pos(3) + normal(3) + uv(2) + type(1) = 9 floats
// type: 0=墙纸墙, 1=地毯地面, 2=天花板, 3=荧光灯发光面
struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    float type;
};

class Maze {
public:
    static constexpr int   W = 9;          // 迷宫列数
    static constexpr int   H = 9;          // 迷宫行数
    static constexpr float CELL = 4.0f;    // 单个格子边长（米）
    static constexpr float CEIL_H = 3.2f;  // 层高
    static constexpr float EYE = 1.62f;    // 视点高度
    static constexpr float PLAYER_R = 0.34f; // 玩家碰撞半径
    static constexpr int   MAX_LIGHTS = 24;

    // walls[x][z][dir]  dir: 0=北(-z) 1=东(+x) 2=南(+z) 3=西(-x)
    bool walls[W][H][4];
    float h[W][H];

    std::vector<Vertex>   vertices;
    std::vector<glm::vec3> lightPos;
    std::vector<glm::vec3> lightColor;
    std::vector<glm::vec3> dustPos;
    glm::vec3 spawnPos{ 0.0f };
    float spawnYaw = -90.0f;

    void generate(unsigned seed) {
        std::mt19937 rng(seed);
        const int dx[4] = { 0, 1, 0, -1 };
        const int dz[4] = { -1, 0, 1, 0 };

        for (int x = 0; x < W; ++x)
            for (int z = 0; z < H; ++z)
                for (int d = 0; d < 4; ++d)
                    walls[x][z][d] = true;

        // --- 随机 DFS 生成连通迷宫（天然多走廊、多转角、多分支）---
        bool vis[W][H] = {};
        std::vector<glm::ivec2> st;
        glm::ivec2 s((int)(rng() % W), (int)(rng() % H));
        vis[s.x][s.y] = true;
        st.push_back(s);
        while (!st.empty()) {
            glm::ivec2 cur = st.back();
            int opts[4], n = 0;
            for (int d = 0; d < 4; ++d) {
                int nx = cur.x + dx[d], nz = cur.y + dz[d];
                if (nx >= 0 && nx < W && nz >= 0 && nz < H && !vis[nx][nz]) opts[n++] = d;
            }
            if (n == 0) { st.pop_back(); continue; }
            int d = opts[rng() % n];
            int nx = cur.x + dx[d], nz = cur.y + dz[d];
            walls[cur.x][cur.y][d] = false;
            walls[nx][nz][(d + 2) % 4] = false;
            vis[nx][nz] = true;
            st.push_back({ nx, nz });
        }

        // --- 额外打通少量内墙形成环路，避免纯树状死胡同 ---
        for (int x = 0; x < W; ++x) {
            for (int z = 0; z < H; ++z) {
                if (x + 1 < W && (rng() % 14) == 0) { walls[x][z][1] = false; walls[x + 1][z][3] = false; }
                if (z + 1 < H && (rng() % 14) == 0) { walls[x][z][2] = false; walls[x][z + 1][0] = false; }
            }
        }

        // --- 高度场：以图距离构造的高斯"山丘/洼地"，产生上坡、下坡与平地 ---
        for (int x = 0; x < W; ++x)
            for (int z = 0; z < H; ++z)
                h[x][z] = 0.0f;

        auto hill = [&](glm::ivec2 c, float amp, float sigma) {
            int dist[W][H];
            for (int x = 0; x < W; ++x)
                for (int z = 0; z < H; ++z)
                    dist[x][z] = -1;
            std::queue<glm::ivec2> q;
            dist[c.x][c.y] = 0;
            q.push(c);
            while (!q.empty()) {
                glm::ivec2 cur = q.front(); q.pop();
                for (int d = 0; d < 4; ++d) {
                    if (walls[cur.x][cur.y][d]) continue;
                    int nx = cur.x + dx[d], nz = cur.y + dz[d];
                    if (nx >= 0 && nx < W && nz >= 0 && nz < H && dist[nx][nz] < 0) {
                        dist[nx][nz] = dist[cur.x][cur.y] + 1;
                        q.push({ nx, nz });
                    }
                }
            }
            for (int x = 0; x < W; ++x) {
                for (int z = 0; z < H; ++z) {
                    if (dist[x][z] < 0) continue;
                    float t = dist[x][z] / sigma;
                    h[x][z] += amp * std::exp(-t * t);
                }
            }
        };
        hill({ (int)(rng() % W), (int)(rng() % H) }, 1.85f, 2.6f);   // 上坡区
        hill({ (int)(rng() % W), (int)(rng() % H) }, -1.15f, 2.1f);  // 下坡区
        for (int x = 0; x < W; ++x)
            for (int z = 0; z < H; ++z)
                h[x][z] += ((float)(rng() % 100) / 100.0f - 0.5f) * 0.06f;

        // --- 荧光灯与点光源：至少 2 个，最多 MAX_LIGHTS ---
        lightPos.clear();
        lightColor.clear();
        std::vector<glm::ivec2> cells;
        for (int x = 0; x < W; ++x)
            for (int z = 0; z < H; ++z)
                cells.push_back({ x, z });
        std::shuffle(cells.begin(), cells.end(), rng);
        for (size_t i = 0; i < cells.size() && lightPos.size() < (size_t)MAX_LIGHTS; ++i) {
            if (i >= 2 && (rng() % 100) > 45) continue;
            glm::ivec2 c = cells[i];
            float wx = (c.x + 0.5f) * CELL, wz = (c.y + 0.5f) * CELL;
            lightPos.push_back({ wx, heightAt(wx, wz) + CEIL_H - 0.22f, wz });
            float tint = 0.86f + 0.14f * (float)(rng() % 100) / 100.0f;
            // 少量灯偏冷/偏暗，制造"有的区域不太对劲"的低恐氛围
            if (rng() % 9 == 0) lightColor.push_back({ 0.78f * tint, 0.85f * tint, 0.80f * tint });
            else                lightColor.push_back({ 1.00f * tint, 0.93f * tint, 0.74f * tint });
        }

        // --- 空气中的尘埃微粒初始位置 ---
        dustPos.clear();
        for (int i = 0; i < 800; ++i) {
            int x = (int)(rng() % W), z = (int)(rng() % H);
            float wx = (float)(rng() % 1000) / 1000.0f * CELL + x * CELL;
            float wz = (float)(rng() % 1000) / 1000.0f * CELL + z * CELL;
            float base = heightAt(wx, wz);
            float wy = base + 0.2f + (float)(rng() % 1000) / 1000.0f * (CEIL_H - 0.5f);
            dustPos.push_back({ wx, wy, wz });
        }

        // --- 出生点：选高度最接近 0 的格子，朝向一个通路 ---
        glm::ivec2 sc(W / 2, H / 2);
        float best = 1e9f;
        for (int x = 0; x < W; ++x) {
            for (int z = 0; z < H; ++z) {
                if (std::fabs(h[x][z]) < best) { best = std::fabs(h[x][z]); sc = { x, z }; }
            }
        }
        float sx = (sc.x + 0.5f) * CELL, sz = (sc.y + 0.5f) * CELL;
        spawnPos = { sx, heightAt(sx, sz) + EYE, sz };
        int openDir = 0;
        for (int d = 0; d < 4; ++d) if (!walls[sc.x][sc.y][d]) { openDir = d; break; }
        spawnYaw = -90.0f + openDir * 90.0f;

        buildGeometry();
    }

    // 任意世界坐标处的地面高度：对格子中心高度做双线性插值（连续、无裂缝）
    float heightAt(float x, float z) const {
        float gx = x / CELL - 0.5f;
        float gz = z / CELL - 0.5f;
        int x0 = (int)std::floor(gx), z0 = (int)std::floor(gz);
        float fx = gx - x0, fz = gz - z0;
        auto Hgt = [&](int ix, int iz) -> float {
            ix = std::max(0, std::min(ix, W - 1));
            iz = std::max(0, std::min(iz, H - 1));
            return h[ix][iz];
        };
        float a = Hgt(x0, z0), b = Hgt(x0 + 1, z0);
        float c = Hgt(x0, z0 + 1), d = Hgt(x0 + 1, z0 + 1);
        return (a * (1 - fx) + b * fx) * (1 - fz) + (c * (1 - fx) + d * fx) * fz;
    }

    glm::vec3 normalAt(float x, float z) const {
        float e = 0.12f;
        float dhdx = (heightAt(x + e, z) - heightAt(x - e, z)) / (2 * e);
        float dhdz = (heightAt(x, z + e) - heightAt(x, z - e)) / (2 * e);
        return glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));
    }

    // 圆-AABB(线段) 碰撞：检查玩家圆是否与任何墙线段重叠
    bool isBlocked(float x, float z, float r) const {
        int cx = (int)std::floor(x / CELL), cz = (int)std::floor(z / CELL);
        for (int oz = -1; oz <= 1; ++oz) {
            for (int ox = -1; ox <= 1; ++ox) {
                int ix = cx + ox, iz = cz + oz;
                if (ix < 0 || ix >= W || iz < 0 || iz >= H) continue;
                float x0 = ix * CELL, x1 = (ix + 1) * CELL;
                float z0 = iz * CELL, z1 = (iz + 1) * CELL;
                if (walls[ix][iz][0] && distSeg(x, z, x0, z0, x1, z0) < r) return true;
                if (walls[ix][iz][1] && distSeg(x, z, x1, z0, x1, z1) < r) return true;
                if (walls[ix][iz][2] && distSeg(x, z, x0, z1, x1, z1) < r) return true;
                if (walls[ix][iz][3] && distSeg(x, z, x0, z0, x0, z1) < r) return true;
            }
        }
        return false;
    }

    static float distSeg(float px, float py, float ax, float ay, float bx, float by) {
        float abx = bx - ax, aby = by - ay;
        float t = ((px - ax) * abx + (py - ay) * aby) / (abx * abx + aby * aby + 1e-6f);
        t = std::max(0.0f, std::min(1.0f, t));
        float ddx = px - (ax + t * abx), ddy = py - (ay + t * aby);
        return std::sqrt(ddx * ddx + ddy * ddy);
    }

private:
    static constexpr int SUB = 5; // 每格地板/墙的细分数

    void pushTri(const Vertex& a, const Vertex& b, const Vertex& c) {
        vertices.push_back(a); vertices.push_back(b); vertices.push_back(c);
    }

    Vertex floorV(float x, float z) const {
        glm::vec3 n = normalAt(x, z);
        return { x, heightAt(x, z), z, n.x, n.y, n.z, x * 0.55f, z * 0.55f, 1.0f };
    }
    Vertex ceilV(float x, float z) const {
        glm::vec3 n = normalAt(x, z);
        return { x, heightAt(x, z) + CEIL_H, z, -n.x, -n.y, -n.z, x * 0.55f, z * 0.55f, 2.0f };
    }

    void addWall(int cx, int cz, int dir) {
        float x0 = cx * CELL, x1 = (cx + 1) * CELL;
        float z0 = cz * CELL, z1 = (cz + 1) * CELL;
        float ax, az, bx, bz, nx, ny, nz;
        if (dir == 0) { ax = x0; az = z0; bx = x1; bz = z0; nx = 0; ny = 0; nz = 1; }
        else if (dir == 2) { ax = x0; az = z1; bx = x1; bz = z1; nx = 0; ny = 0; nz = -1; }
        else if (dir == 3) { ax = x0; az = z0; bx = x0; bz = z1; nx = 1; ny = 0; nz = 0; }
        else             { ax = x1; az = z0; bx = x1; bz = z1; nx = -1; ny = 0; nz = 0; }

        bool reverse = (dir == 2 || dir == 3); // 保证正面朝向房间内部
        float totalLen = std::sqrt((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        Vertex prevB, prevT;
        for (int i = 0; i < SUB; ++i) {
            float t0 = i / (float)SUB, t1 = (i + 1) / (float)SUB;
            float sx = ax + (bx - ax) * t0, sz = az + (bz - az) * t0;
            float ex = ax + (bx - ax) * t1, ez = az + (bz - az) * t1;
            float hs = heightAt(sx, sz), he = heightAt(ex, ez);
            Vertex b{ sx, hs - 0.8f, sz, nx, ny, nz, t0 * totalLen * 0.5f, (hs - 0.8f) * 0.5f, 0.0f };
            Vertex t{ sx, hs + CEIL_H + 0.8f, sz, nx, ny, nz, t0 * totalLen * 0.5f, (hs + CEIL_H + 0.8f) * 0.5f, 0.0f };
            Vertex b2{ ex, he - 0.8f, ez, nx, ny, nz, t1 * totalLen * 0.5f, (he - 0.8f) * 0.5f, 0.0f };
            Vertex t2{ ex, he + CEIL_H + 0.8f, ez, nx, ny, nz, t1 * totalLen * 0.5f, (he + CEIL_H + 0.8f) * 0.5f, 0.0f };
            if (i > 0) {
                // 两个三角形必须绕序一致，否则一半被背面剔除形成锯齿
                if (!reverse) { pushTri(prevB, b2, t2); pushTri(prevB, t2, prevT); }
                else          { pushTri(prevB, t2, b2); pushTri(prevB, prevT, t2); }
            }
            prevB = b2; prevT = t2;
        }
    }

    void buildGeometry() {
        vertices.clear();

        // 地板与天花板
        for (int cx = 0; cx < W; ++cx) {
            for (int cz = 0; cz < H; ++cz) {
                for (int i = 0; i < SUB; ++i) {
                    for (int j = 0; j < SUB; ++j) {
                        float x0 = (cx + i / (float)SUB) * CELL, x1 = (cx + (i + 1) / (float)SUB) * CELL;
                        float z0 = (cz + j / (float)SUB) * CELL, z1 = (cz + (j + 1) / (float)SUB) * CELL;
                        Vertex f00 = floorV(x0, z0), f10 = floorV(x1, z0);
                        Vertex f11 = floorV(x1, z1), f01 = floorV(x0, z1);
                        pushTri(f00, f01, f11); pushTri(f00, f11, f10); // 法线朝上
                        Vertex c00 = ceilV(x0, z0), c10 = ceilV(x1, z0);
                        Vertex c11 = ceilV(x1, z1), c01 = ceilV(x0, z1);
                        pushTri(c00, c11, c01); pushTri(c00, c10, c11); // 法线朝下
                    }
                }
            }
        }

        // 墙：北/西各一次，南/东仅边界一次，避免共享墙重复
        for (int cx = 0; cx < W; ++cx) {
            for (int cz = 0; cz < H; ++cz) {
                if (walls[cx][cz][0]) addWall(cx, cz, 0);
                if (walls[cx][cz][3]) addWall(cx, cz, 3);
                if (cz == H - 1 && walls[cx][cz][2]) addWall(cx, cz, 2);
                if (cx == W - 1 && walls[cx][cz][1]) addWall(cx, cz, 1);
            }
        }

        // 荧光灯发光面（水平长条，法线朝下）
        const float sx = 1.25f, sz = 0.38f;
        for (const glm::vec3& p : lightPos) {
            Vertex a{ p.x - sx, p.y, p.z - sz, 0, -1, 0, 0, 0, 3 };
            Vertex b{ p.x + sx, p.y, p.z - sz, 0, -1, 0, 1, 0, 3 };
            Vertex c{ p.x + sx, p.y, p.z + sz, 0, -1, 0, 1, 1, 3 };
            Vertex d{ p.x - sx, p.y, p.z + sz, 0, -1, 0, 0, 1, 3 };
            pushTri(a, b, c); pushTri(a, c, d);
        }
    }
};
