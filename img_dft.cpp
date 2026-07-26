#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <string>
#include <cstring>

using namespace std;
using namespace cv;

int main(int argc, char *argv[]) {

    string inputPath = (argc >= 2) ? argv[1] : "input.png";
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
    string outputPath = (argc >= 3) ? argv[2] : tmpPath + "_output.bmp";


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

    //计算幅度谱
    split(complexImg, planes);
    magnitude(planes[0], planes[1], planes[0]);

    Mat mag = planes[0];
    mag += Scalar::all(1);          // 避免 log(0)
    log(mag, mag);
    normalize(mag, mag, 0, 1, NORM_MINMAX);

    //象限交换（低频移到中心）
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

    Mat outputImg;
    mag.convertTo(outputImg, CV_8U, 255.0);   // [0,1]浮点 → [0,255] 8-bit

    if (imwrite(outputPath, outputImg)) {
        cout << "输出: " << outputPath << " (" << outputImg.cols << "x" << outputImg.rows << ")" << endl;
    } else {
        cerr << "错误: 无法保存 " << outputPath << endl;
        return -1;
    }

    cout << "处理完成！" << endl;
    return 0;
}
