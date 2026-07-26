#ifndef MESH_LOADER_H
#define MESH_LOADER_H

#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>

// 三维坐标
struct Vector3 {
    float x, y, z;
};

// 图形学齐次坐标（四维向量），w=1 表示点，w=0 表示方向
struct Vector4 {
    float x, y, z, w;
};

// 将三维坐标转为齐次坐标（w=1，表示顶点/点）
inline Vector4 toVector4(const Vector3& v) {
    return {v.x, v.y, v.z, 1.0f};
}

// 读取 .pos 文件，返回齐次坐标（w=1）
inline std::vector<Vector4> readCubePos(const std::string& filename) {
    std::vector<Vector4> vertices;
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "无法打开文件: " << filename << std::endl;
        return vertices;
    }

    std::string line;
    while (std::getline(file, line)) {
        // 移除末尾逗号
        if (!line.empty() && line.back() == ',') {
            line.pop_back();
        }

        std::istringstream iss(line);
        float x, y, z;

        if (iss >> x >> y >> z) {
            // 顶点坐标 w=1，方向向量 w=0
            vertices.push_back({x, y, z, 1.0f});
        }
    }

    return vertices;
}

#endif // MESH_LOADER_H

