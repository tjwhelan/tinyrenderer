#include <cmath>
#include "tgaimage.h"
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

class Point {
    public:
    int x;
    int y;
    int z;
    
    Point(int newX, int newY, int newZ)
        : x(newX), y(newY), z(newZ) {}
};

void drawLine(int ax, int ay, int bx, int by, TGAImage &buffer, TGAColor color) {
    bool isSteep = std::abs(ay - by) > std::abs(ax - bx);
    if (isSteep) {
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax > bx) {
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    int y = ay;
    int ierror = 0;
    for (int x = ax; x <= bx; x++) {
        if (isSteep) {
            buffer.set(y, x, color);
        } else {
            buffer.set(x, y, color);
        }
        ierror += 2 * std::abs(by - ay);
        if (ierror > bx - ax) {
            y += by > ay ? 1 : -1;
            ierror -= 2 * (bx - ax);
        }
    }
}

int main(int argc, char** argv) {
    constexpr int width  = 800;
    constexpr int height = 800;
    TGAImage framebuffer(width, height, TGAImage::RGB);
    
    /*
    int ax =  7, ay =  3;
    int bx = 12, by = 37;
    int cx = 62, cy = 53;

    framebuffer.set(ax, ay, white);
    framebuffer.set(bx, by, white);
    framebuffer.set(cx, cy, white);

    drawLine(ax, ay, bx, by, framebuffer, red);
    drawLine(bx, by, cx, cy, framebuffer, green);
    drawLine(cx, cy, ax, ay, framebuffer, blue);
    drawLine(ax, ay, cx, cy, framebuffer, yellow);
    */

    std::ifstream file(argv[1]);
    std::string line;
    std::vector<Point> points;
    std::vector<std::string> faces;

    if (!file.is_open()) {
        std::cerr << "failed to open file\n";
        return 1;
    }

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string type;

        iss >> type;

        if (type == "v") {
            float x, y, z;
            if (iss >> x >> y >> z) {
                Point newPoint(static_cast<int>(width * (x + 1) / 2), static_cast<int>(height * (y + 1) / 2), static_cast<int>((z + 1) / 2 * height));
                //points.emplace_back(static_cast<int>(width * (x + 1) / 2), static_cast<int>(height * (y + 1) / 2), static_cast<int>((z + 1) / 2 * height));
                points.emplace_back(newPoint);
                //framebuffer.set(static_cast<int>(width * (x + 1) / 2), static_cast<int>(height * (y + 1) / 2), white);
                //framebuffer.set(newPoint.x, newPoint.y, white);
            }
        }
        if (type == "f") {
            //three lines need to be drawn per face
            std::string a, b, c;
            if (iss >> a >> b >> c) {
                int indexOne = std::stoi(a);
                int indexTwo = std::stoi(b);
                int indexThree = std::stoi(c);
                //std::printf("lines drawn between %d, %d, and %d\n", indexOne, indexTwo, indexThree);
                Point pOne = points.at(indexOne - 1);
                Point pTwo = points.at(indexTwo - 1);
                Point pThree = points.at(indexThree - 1);
                drawLine(pOne.x, pOne.y, pTwo.x, pTwo.y, framebuffer, red);
                drawLine(pTwo.x, pTwo.y, pThree.x, pThree.y, framebuffer, red);
                drawLine(pThree.x, pThree.y, pOne.x, pOne.y, framebuffer, red);
            }
        }
    }

    for (Point pnt : points) {
        framebuffer.set(pnt.x, pnt.y, white);
    }

    framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}
