#include <cmath>
#include "tgaimage.h"
#include "model.h"
#include "geometry.h"
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

constexpr int width  = 800;
constexpr int height = 800;

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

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

std::tuple<int,int,int> project(vec3 v) { // First of all, (x,y) is an orthogonal projection of the vector (x,y,z).
    return { (v.x + 1.) *  width/2,   // Second, since the input models are scaled to have fit in the [-1,1]^3 world coordinates,
             (v.y + 1.) * height/2,
             (v.z + 1.) * 255./2}; // we want to shift the vector (x,y) and then scale it to span the entire screen.
}


double signed_triangle_area(int ax, int ay, int bx, int by, int cx, int cy) {
    return .5*((by-ay)*(bx+ax) + (cy-by)*(cx+bx) + (ay-cy)*(ax+cx));
}

//modern version con bounding box
void triangle(int ax, int ay, int az, int bx, int by, int bz, int cx, int cy, int cz, TGAImage &framebuffer, TGAImage &depthbuffer, TGAColor color) {
    //find bottom left corner coords
    int smallestX = std::min(ax, bx);
    smallestX = std::min(smallestX, cx);
    int smallestY = std::min(ay, by);
    smallestY = std::min(smallestY, cy);

    //find top right corner coords
    int largestX = std::max(ax, bx);
    largestX = std::max(largestX, cx);
    int largestY = std::max(ay, by);
    largestY = std::max(largestY, cy);

    double totalArea = signed_triangle_area(ax, ay, bx, by, cx, cy);

    if (totalArea < 1) return;

#pragma omp parallel for
    for (int row = smallestX; row <= largestX; row++) {
        for (int col = smallestY; col <= largestY; col++) {
            double alpha = signed_triangle_area(row, col, bx, by, cx, cy) / totalArea;
            double beta  = signed_triangle_area(row, col, cx, cy, ax, ay) / totalArea;
            double gamma = signed_triangle_area(row, col, ax, ay, bx, by) / totalArea;
            if (alpha<0 || beta<0 || gamma<0) continue; // negative barycentric coordinate => the pixel is outside the triangle
            unsigned char z = static_cast<unsigned char>(alpha * az + beta * bz + gamma * cz);
            if (depthbuffer.get(row, col).bgra[0] > z) continue;
            depthbuffer.set(row, col, {z, z, z});
            framebuffer.set(row, col, color);

        }
    }
}

/* scanline version
void triangle(int ax, int ay, int bx, int by, int cx, int cy, TGAImage &framebuffer, TGAColor color) {
    if (ay > by) {
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    if (ay > cy) {
        std::swap(ax, cx);
        std::swap(ay, cy);
    }
    if (by > cy) {
        std::swap(bx, cx);
        std::swap(by, cy);
    }
    int totalHeight = cy - ay;
    if (ay != by) {
        int segmentHeight = by - ay;
        for (int row = ay; row <= by; row++) {
            int x1 = ax + ((cx - ax) * (row - ay)) / totalHeight;
            int x2 = ax + ((bx - ax) * (row - ay)) / segmentHeight;
            if (x1 > x2) {
                std::swap(x1, x2);
            }
            for (int col = x1; col <= x2; col++) {
                framebuffer.set(col, row, color);
            }
        }
    }
    if (by != cy) {
        int segmentHeight = cy - by;
        for (int row = by; row <= cy; row++) {
            int x1 = bx + ((cx - bx) * (row - by)) / segmentHeight;
            int x2 = ax + ((cx - ax) * (row - ay)) / totalHeight;
            if (x1 > x2) {
                std::swap(x1, x2);
            }
            for (int col = x1; col <= x2; col++) {
                framebuffer.set(col, row, color);
            }
        }
    }

    drawLine(ax, ay, bx, by, framebuffer, green);
    drawLine(bx, by, cx, cy, framebuffer, green);
    drawLine(cx, cy, ax, ay, framebuffer, red);
    //starting from one line, repeat another line for the lenght of the first line but have it terminate when it hits the slope of the third lin
}
*/


int main(int argc, char** argv) {
    TGAImage framebuffer(width, height, TGAImage::RGB);
    TGAImage depthbuffer(width, height, TGAImage::RGB);
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
        return 1;
    }

    Model model(argv[1]);

    for (int i=0; i<model.nfaces(); i++) { // iterate through all triangles
        auto[ax, ay, az] = project(model.vert(i, 0));
        auto[bx, by, bz] = project(model.vert(i, 1));
        auto[cx, cy, cz] = project(model.vert(i, 2));

        // auto [ax, ay] = project(a);
        // auto [bx, by] = project(b);
        // auto [cx, cy] = project(c);
        // drawLine(ax, ay, bx, by, framebuffer, red);
        // drawLine(bx, by, cx, cy, framebuffer, red);
        // drawLine(cx, cy, ax, ay, framebuffer, red);
        TGAColor rand;
        for (int i = 0; i < 3; i++) {
            rand[i] = std::rand() % 255;
        }
        triangle(ax, ay, az, bx, by, bz, cx, cy, cz, framebuffer, depthbuffer, rand);
    }

    // for (int i=0; i<model.nverts(); i++) { // iterate through all vertices
    //     vec3 v = model.vert(i);            // get i-th vertex
    //     auto [x, y] = project(v);          // project it to the screen
    //     framebuffer.set(x, y, white);
    // }

    depthbuffer.write_tga_file("depthbuffer.tga");
    framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}
