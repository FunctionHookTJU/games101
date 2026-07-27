#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <string>
#include <cstring>
#include <vector>
#include <cmath>

using namespace std;
using namespace cv;

// ========== 高通滤波相关函数 ==========

// 创建高斯高通滤波器 (Gaussian High-Pass Filter) 掩码
// 频域中 DC 分量在四角，因此用像素到最近角点的距离来衡量"低频程度"
//   D(u,v) = sqrt( du? + dv? ),  du = min(c, N-c), dv = min(r, M-r)
//   H(u,v) = 1 - exp( -D? / (2σ?) )
Mat create_gaussian_hpf_mask(Size size, double sigma) {
    Mat mask(size, CV_32F);
    int rows = size.height, cols = size.width;
    for (int r = 0; r < rows; r++) {
        float* ptr = mask.ptr<float>(r);
        double dv = (double)min(r, rows - 1 - r);   // 到最近水平边界的距离
        for (int c = 0; c < cols; c++) {
            double du = (double)min(c, cols - 1 - c); // 到最近垂直边界的距离
            double d2 = du * du + dv * dv;
            // 高斯高通: 低频 → 0, 高频 → 1
            ptr[c] = 1.0f - (float)exp(-d2 / (2.0 * sigma * sigma));
        }
    }
    return mask;
}

// 对复数频域图像应用高通滤波（原地修改 complexImg）
void apply_hpf(Mat& complexImg, double sigma) {
    Mat mask = create_gaussian_hpf_mask(complexImg.size(), sigma);
    Mat planes[2];
    split(complexImg, planes);
    multiply(planes[0], mask, planes[0]);  // 实部 × 掩码
    multiply(planes[1], mask, planes[1]);  // 虚部 × 掩码
    merge(planes, 2, complexImg);
}

int main(int argc, char *argv[]) {
    // 解析命令行参数：收集非 flag 的位置参数，识别 "--hpf" 标志
    vector<string> positional;
#ifndef HPF
    bool hpf = false; // 默认运行时关闭，除非传参开启
#else
    bool hpf = true;  // 如果编译时定义了 HPF，默认开启
#endif
#ifndef CENT
    bool cent = false; // 默认运行时关闭，除非传参开启
#else
    bool cent = true;  // 如果编译时定义了 HPF，默认开启
#endif
    bool bitwise__ = false;
    double hpf_range = 0.05;  // 默认截止比例（可被 --hpf-range 覆盖）
    for (int i = 1; i < argc; ++i) {
        string s = argv[i];
        if (s == "--hpf") {
            hpf = true;
        } 
        else if (s == "--hpf-range" && i + 1 < argc) {
            hpf = true;
            hpf_range = stod(argv[++i]);  // 读取下一个参数作为范围值
        } 
        else if (s == "--cent") {
            cent = true;
        } 
        else if( s == "--bitwise"){
            bitwise__ = true;
        }
        
        else {
            positional.push_back(s);
        }
    }

    string inputPath = (positional.size() >= 1) ? positional[0] : "input.png";
    string tmpPath;
    // 去掉扩展名（仅当扩展名在最后一个路径分隔符之后时）
    size_t last_slash = inputPath.find_last_of("/\\");
    size_t last_dot = inputPath.find_last_of('.');
    if (last_dot == string::npos || (last_slash != string::npos && last_dot < last_slash)) {
        // 没有扩展名或最后的点在路径分隔符之前：保留原名
        tmpPath = inputPath;
    } else {
        tmpPath = inputPath.substr(0, last_dot);
    }
    string outputPath = (positional.size() >= 2) ? positional[1] : tmpPath + "_output.png";


    Mat img = imread(inputPath, IMREAD_GRAYSCALE);
    if (img.empty()) {
        cerr << "错误: 无法读取图像 " << inputPath << endl;
        return -1;
    }
    cout << "输入: " << inputPath << " (" << img.cols << "x" << img.rows << ")" << endl;

    img.convertTo(img, CV_32F);

    //扩展到最优 DFT 尺寸（加速运算）
    Mat padded;
    int rows = getOptimalDFTSize(img.rows);
    int cols = getOptimalDFTSize(img.cols);
    copyMakeBorder(img, padded, 0, rows - img.rows, 0, cols - img.cols,
                   BORDER_CONSTANT, Scalar::all(0));

    //DFT
    Mat planes[] = {padded, Mat::zeros(padded.size(), CV_32F)};
    Mat complexImg;
    merge(planes, 2, complexImg);
    dft(complexImg, complexImg);

    // ========== 高通滤波（在频域中间步骤） ==========
    if (hpf) {
        // 截止参数 σ：通常设为图像短边的 3%~10%
        double sigma = max(1.0, (double)min(rows, cols) * hpf_range);
        apply_hpf(complexImg, sigma);
        cout << "高通滤波已应用 (sigma=" << sigma << ", range=" << hpf_range << ")" << endl;
    }

    // ===== 保存滤波后的频域副本（供 IDFT 用），因为后面计算幅度会覆盖实部 =====
    Mat complexForIDFT;
    if (hpf) {
        complexImg.copyTo(complexForIDFT);
    }

    //计算幅度谱（用于可视化）—— 注意 magnitude() 会原地覆盖 planes[0]！
    split(complexImg, planes);
    magnitude(planes[0], planes[1], planes[0]);

    Mat mag = planes[0];
    mag += Scalar::all(1);          // 避免 log(0)
    log(mag, mag);
    normalize(mag, mag, 0, 1, NORM_MINMAX);

    //象限交换（低频移到中心）
    if(cent){
        int cx = mag.cols / 2;
        int cy = mag.rows / 2;

        Mat q0(mag, Rect(0, 0, cx, cy));
        Mat q1(mag, Rect(cx, 0, cx, cy));
        Mat q2(mag, Rect(0, cy, cx, cy));
        Mat q3(mag, Rect(cx, cy, cx, cy));
        Mat tmp;

        q0.copyTo(tmp);
        q3.copyTo(q0);
        tmp.copyTo(q3);
        q1.copyTo(tmp);
        q2.copyTo(q1);
        tmp.copyTo(q2);
    }
    Mat outputImg;

    if (hpf) {
        // HPF 模式：用之前保存的频域副本做 IDFT，得到空间域锐化图像
        idft(complexForIDFT, complexForIDFT, DFT_SCALE | DFT_REAL_OUTPUT);
        // 裁剪回原始尺寸
        Mat cropped = complexForIDFT(Rect(0, 0, img.cols, img.rows));
        // 取绝对值：平坦区域≈0→黑，边缘(正/负大值)→白
        // 否则 NORM_MINMAX 会把 0 映射到灰色(~128)
        cropped = abs(cropped);
        // 归一化到 [0,255] 用于保存
        normalize(cropped, cropped, 0, 255, NORM_MINMAX);
        cropped.convertTo(outputImg, CV_8U);
        
        if(bitwise__){
            bitwise_not(outputImg,outputImg);
        }
    } else {
        mag.convertTo(outputImg, CV_8U, 255.0);   // [0,1]浮点 → [0,255] 8-bit
        if(bitwise__){
            bitwise_not(outputImg,outputImg);
        }
    }

    if (imwrite(outputPath, outputImg)) {
        cout << "输出: " << outputPath << " (" << outputImg.cols << "x" << outputImg.rows << ")" << endl;
    } else {
        cerr << "错误: 无法保存 " << outputPath << endl;
        return -1;
    }

    cout << "处理完成！" << endl;
    return 0;
}
