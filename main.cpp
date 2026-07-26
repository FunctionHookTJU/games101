#include <iostream>
#include <algorithm>
#include <cstring>
#include "mesh_loader.h"

using namespace std;

struct Matrix4{
    float m[16];

    Matrix4(){
        memset(m,0,sizeof(m));
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
    
};

int main() {
    vector<Vector4> cube = readCubePos("cube.pos");

    cout << "读取到 " << cube.size() << " 个顶点:" << endl;
    for (size_t i = 0; i < cube.size(); ++i) {
        cout << "  [" << i << "] ("
             << cube[i].x << ", "
             << cube[i].y << ", "
             << cube[i].z << ", "
             << cube[i].w << ")" << endl;
    }

    return 0;
}

