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

    return 0;
}

