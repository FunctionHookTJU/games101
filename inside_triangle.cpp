#include<cstring>
#include<vector>
#include<cmath>
#include<iostream>
#include<fstream>
#include<algorithm>
#include<omp.h>
#include <cstdint>

using namespace std;
#define EPS 1e-6
struct P{
    float x,y;
    P(){
        x=0.0f;
        y=0.0f;
    }
    P(float a,float b){
        x = a;
        y = b;
    }
};

float cross_Mul(P a,P b){
    return a.x*b.y-a.y*b.x;
}

bool inside(P a, P b, P c, P t) {
    P ab(b.x - a.x, b.y - a.y);
    P bc(c.x - b.x, c.y - b.y);
    P ca(a.x - c.x, a.y - c.y);
    P at(t.x - a.x, t.y - a.y);
    P bt(t.x - b.x, t.y - b.y);
    P ct(t.x - c.x, t.y - c.y);
    
    float res[3] = {
        cross_Mul(ab, at),
        cross_Mul(bc, bt),
        cross_Mul(ca, ct)
    };
    
    // 同一侧（含边界容差）
    bool pos = (res[0] >= -EPS) && (res[1] >= -EPS) && (res[2] >= -EPS);
    bool neg = (res[0] <=  EPS) && (res[1] <=  EPS) && (res[2] <=  EPS);
    
    return pos || neg;
}
float pixelCoverage(int px,int py ,P a, P b,P c,int sampleSize = 4){
    int cnt = 0;
    int total = sampleSize * sampleSize;
    for( int i=0;i<sampleSize;i++){
        for(int j =0;j<sampleSize;j++){
            float offsetX = (i+0.5f)/sampleSize - 0.5f;
            float offsetY = (j+0.5f)/sampleSize - 0.5f;
            P samplePoint(px + 0.5f + offsetX,py + 0.5f + offsetY);

            if(inside(a,b,c,samplePoint)){
                cnt++;
            }
        }
    }

    return (float)cnt/total;
}

struct RGB {
    uint8_t r, g, b;
};

RGB color_mix(int px,int py ,P a, P b,P c,int sampleSize = 4){
    float alpha = pixelCoverage(px,py,a,b,c,sampleSize);
    uint8_t B = (uint8_t)((1.0f - alpha) * 255);
    uint8_t G = (uint8_t)((1.0f - alpha) * 255);
    uint8_t R = (uint8_t)255;//预设三角形为红色，B和G为抗锯齿颜色加权。
    return {R, G, B};
}


void saveBMP(const char* filename, int width, int height, 
             P a, P b, P c, int sampleSize = 4) {
    ofstream out(filename, ios::binary);
    
    // BMP 每行字节数必须 4 字节对齐
    int rowSize = (width * 3 + 3) & ~3;
    int dataSize = rowSize * height;          // 修复: 乘法而非加法
    int fileSize = 54 + dataSize;
    
    uint8_t header[54] = {0};
    header[0] = 'B'; header[1] = 'M';                    // 签名
    *(int*)&header[2] = fileSize;                         // 文件大小
    *(int*)&header[10] = 54;                              // 像素数据偏移
    *(int*)&header[14] = 40;                              // DIB头大小
    *(int*)&header[18] = width;                           // 宽度
    *(int*)&header[22] = height;                          // 高度
    *(short*)&header[26] = 1;                             // 平面数
    *(short*)&header[28] = 24;                            // 每像素位数
    *(int*)&header[34] = dataSize;                        // 数据大小
    
    out.write((char*)header, 54);

    // 先并行计算所有像素颜色，存入缓冲区
    vector<RGB> buffer(width * height);

#pragma omp parallel for collapse(2)
    for(int y = 0; y < height; y++) {
        for(int x = 0; x < width; x++) {
            buffer[y * width + x] = color_mix(x, y, a, b, c, sampleSize);
        }
    }

    // BMP 从最后一行（底部）向上逐行写入
    for(int y = height - 1; y >= 0; y--) {
        for(int x = 0; x < width; x++) {
            RGB color = buffer[y * width + x];
            out.write((char*)&color.b, 1);
            out.write((char*)&color.g, 1);
            out.write((char*)&color.r, 1);
        }
        // 行末补齐到 4 字节对齐
        uint8_t padding[3] = {0, 0, 0};
        out.write((char*)padding, rowSize - width * 3);
    }
    out.close();
}

int main() {
    P a(123.0f, 50.0f), b(369.0f, 123.0f), c(29.0f, 277.0f);
    int samplesize=4;
    while(cin>>samplesize){
        saveBMP("output.bmp", 400, 400, a, b, c, samplesize);
        cout << "Saved to output.bmp\n";
    }
    return 0;
}
