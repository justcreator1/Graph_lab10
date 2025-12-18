#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <limits>

using namespace std;

struct Point3D {
    float x, y, z;
};

struct Color {
    int r, g, b;
};

class PPMImage {
private:
    int width;
    int height;
    int max_val;
    vector<vector<Color>> pixels;

public:
    PPMImage(int w, int h, int mv = 255) : width(w), height(h), max_val(mv) {
        pixels.resize(height, vector<Color>(width, { 0, 0, 0 }));
    }

    void setPixel(int x, int y, Color c) {
        if (x >= 0 && x < width && y >= 0 && y < height) {
            pixels[y][x] = c;
        }
    }

    void drawLine(int x0, int y0, int x1, int y1, Color c) {
        int dx = abs(x1 - x0);
        int sx = x0 < x1 ? 1 : -1;
        int dy = -abs(y1 - y0);
        int sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        int e2;

        while (true) {
            setPixel(x0, y0, c);
            if (x0 == x1 && y0 == y1) break;
            e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }

    void drawPoint(int x, int y, Color c, int size) {
        for (int dy = -size; dy <= size; ++dy) {
            for (int dx = -size; dx <= size; ++dx) {
                if (dx * dx + dy * dy <= size * size) {
                    setPixel(x + dx, y + dy, c);
                }
            }
        }
    }

    void save(const string& filename) {
        ofstream file(filename);
        if (!file.is_open()) return;
        file << "P3\n" << width << " " << height << "\n" << max_val << "\n";
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                file << pixels[y][x].r << " " << pixels[y][x].g << " " << pixels[y][x].b << " ";
            }
            file << "\n";
        }
        file.close();
    }

    int getWidth() const { return width; }
    int getHeight() const { return height; }
};

class MathUtils {
public:
    static float binomial(int n, int k) {
        if (k < 0 || k > n) return 0;
        float res = 1;
        for (int i = 1; i <= k; ++i) {
            res = res * (n - i + 1) / i;
        }
        return res;
    }

    static float bernstein(int n, int i, float t) {
        return binomial(n, i) * pow(t, i) * pow(1 - t, n - i);
    }

    static Point3D lerp(Point3D p1, Point3D p2, float t) {
        return {
            (1 - t) * p1.x + t * p2.x,
            (1 - t) * p1.y + t * p2.y,
            (1 - t) * p1.z + t * p2.z
        };
    }
};

class Visualizer {
public:
    static void getBounds(const vector<Point3D>& points, float& minX, float& maxX, float& minY, float& maxY) {
        if (points.empty()) return;
        minX = numeric_limits<float>::max();
        maxX = numeric_limits<float>::lowest();
        minY = numeric_limits<float>::max();
        maxY = numeric_limits<float>::lowest();

        for (const auto& p : points) {
            if (p.x < minX) minX = p.x;
            if (p.x > maxX) maxX = p.x;
            if (p.y < minY) minY = p.y;
            if (p.y > maxY) maxY = p.y;
        }

        float padX = (maxX - minX) * 0.1f;
        float padY = (maxY - minY) * 0.1f;
        if (padX == 0) padX = 10;
        if (padY == 0) padY = 10;
        minX -= padX; maxX += padX;
        minY -= padY; maxY += padY;
    }

    static Point3D mapToScreen(Point3D p, int w, int h, float minX, float maxX, float minY, float maxY) {
        float rangeX = maxX - minX;
        float rangeY = maxY - minY;
        int ix = (int)((p.x - minX) / rangeX * (w - 1));
        int iy = (int)((1.0f - (p.y - minY) / rangeY) * (h - 1));
        return { (float)ix, (float)iy, 0 };
    }

    static void drawPolygon(PPMImage& img, const vector<Point3D>& points, float minX, float maxX, float minY, float maxY, Color c, bool closeLoop) {
        if (points.size() < 2) return;
        for (size_t i = 0; i < points.size() - 1; ++i) {
            Point3D p1 = mapToScreen(points[i], img.getWidth(), img.getHeight(), minX, maxX, minY, maxY);
            Point3D p2 = mapToScreen(points[i + 1], img.getWidth(), img.getHeight(), minX, maxX, minY, maxY);
            img.drawLine((int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, c);
        }
        if (closeLoop && points.size() > 2) {
            Point3D p1 = mapToScreen(points.back(), img.getWidth(), img.getHeight(), minX, maxX, minY, maxY);
            Point3D p2 = mapToScreen(points.front(), img.getWidth(), img.getHeight(), minX, maxX, minY, maxY);
            img.drawLine((int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, c);
        }
        for (const auto& p : points) {
            Point3D sp = mapToScreen(p, img.getWidth(), img.getHeight(), minX, maxX, minY, maxY);
            img.drawPoint((int)sp.x, (int)sp.y, { 255, 255, 0 }, 2);
        }
    }
};

void runCubicBezier() {
    cout << "=== Cubic Bezier Curve ===\n";
    vector<Point3D> points(4);
    for (int i = 0; i < 4; ++i) {
        cout << "Enter Control Point " << i << " (x y): ";
        cin >> points[i].x >> points[i].y;
        points[i].z = 0;
    }

    int steps;
    cout << "Enter number of steps (resolution): ";
    cin >> steps;
    if (steps < 1) steps = 10;

    float t_param;
    cout << "Enter parameter t for visualization (0.0 - 1.0): ";
    cin >> t_param;

    PPMImage img(600, 600);
    float minX, maxX, minY, maxY;
    Visualizer::getBounds(points, minX, maxX, minY, maxY);
    Visualizer::drawPolygon(img, points, minX, maxX, minY, maxY, { 255, 0, 0 }, false);

    Point3D p0 = points[0];
    Point3D prev = Visualizer::mapToScreen(p0, 600, 600, minX, maxX, minY, maxY);

    for (int i = 1; i <= steps; ++i) {
        float t = (float)i / steps;
        float x = 0, y = 0;
        int n = 3;
        for (int j = 0; j <= n; ++j) {
            float b = MathUtils::bernstein(n, j, t);
            x += points[j].x * b;
            y += points[j].y * b;
        }
        Point3D curr = { x, y, 0 };
        Point3D currScreen = Visualizer::mapToScreen(curr, 600, 600, minX, maxX, minY, maxY);
        img.drawLine((int)prev.x, (int)prev.y, (int)currScreen.x, (int)currScreen.y, { 0, 255, 0 });
        prev = currScreen;
    }

    Point3D q0 = MathUtils::lerp(points[0], points[1], t_param);
    Point3D q1 = MathUtils::lerp(points[1], points[2], t_param);
    Point3D q2 = MathUtils::lerp(points[2], points[3], t_param);
    Point3D r0 = MathUtils::lerp(q0, q1, t_param);
    Point3D r1 = MathUtils::lerp(q1, q2, t_param);
    Point3D s0 = MathUtils::lerp(r0, r1, t_param);

    vector<Point3D> step1 = { q0, q1, q2 };
    vector<Point3D> step2 = { r0, r1 };

    Visualizer::drawPolygon(img, step1, minX, maxX, minY, maxY, { 0, 255, 255 }, false);
    Visualizer::drawPolygon(img, step2, minX, maxX, minY, maxY, { 255, 0, 255 }, false);

    Point3D finalPt = Visualizer::mapToScreen(s0, 600, 600, minX, maxX, minY, maxY);
    img.drawPoint((int)finalPt.x, (int)finalPt.y, { 255, 255, 255 }, 4);

    img.save("cubic_bezier.ppm");
    cout << "Saved to cubic_bezier.ppm\n";
}

void runBezierSurface() {
    cout << "=== Bezier Surface ===\n";
    int n, m;
    cout << "Enter grid rows (2-5): "; cin >> n;
    cout << "Enter grid cols (2-5): "; cin >> m;

    vector<vector<Point3D>> grid(n, vector<Point3D>(m));
    vector<Point3D> allPoints;

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            cout << "Enter Point (" << i << "," << j << ") x y z: ";
            cin >> grid[i][j].x >> grid[i][j].y >> grid[i][j].z;
            allPoints.push_back(grid[i][j]);
        }
    }

    int u_steps, v_steps;
    cout << "Enter u steps: "; cin >> u_steps;
    cout << "Enter v steps: "; cin >> v_steps;

    PPMImage img(800, 800);
    float minX, maxX, minY, maxY;
    Visualizer::getBounds(allPoints, minX, maxX, minY, maxY);

    for (int i = 0; i < n; ++i) {
        Visualizer::drawPolygon(img, grid[i], minX, maxX, minY, maxY, { 100, 100, 100 }, false);
    }
    for (int j = 0; j < m; ++j) {
        vector<Point3D> col;
        for (int i = 0; i < n; ++i) col.push_back(grid[i][j]);
        Visualizer::drawPolygon(img, col, minX, maxX, minY, maxY, { 100, 100, 100 }, false);
    }

    vector<vector<Point3D>> surface(u_steps + 1, vector<Point3D>(v_steps + 1));
    for (int i = 0; i <= u_steps; ++i) {
        float u = (float)i / u_steps;
        for (int j = 0; j <= v_steps; ++j) {
            float v = (float)j / v_steps;
            float x = 0, y = 0, z = 0;
            for (int row = 0; row < n; ++row) {
                for (int col = 0; col < m; ++col) {
                    float b = MathUtils::bernstein(n - 1, row, u) * MathUtils::bernstein(m - 1, col, v);
                    x += grid[row][col].x * b;
                    y += grid[row][col].y * b;
                    z += grid[row][col].z * b;
                }
            }
            surface[i][j] = { x, y, z };
        }
    }

    for (int i = 0; i <= u_steps; ++i) {
        Visualizer::drawPolygon(img, surface[i], minX, maxX, minY, maxY, { 0, 255, 0 }, false);
    }
    for (int j = 0; j <= v_steps; ++j) {
        vector<Point3D> curve;
        for (int i = 0; i <= u_steps; ++i) curve.push_back(surface[i][j]);
        Visualizer::drawPolygon(img, curve, minX, maxX, minY, maxY, { 0, 255, 0 }, false);
    }

    img.save("bezier_surface.ppm");
    cout << "Saved to bezier_surface.ppm\n";
}

void runDooSabin() {
    cout << "=== Doo-Sabin Face Construction ===\n";
    int numPoints;
    cout << "Enter number of vertices for the face: ";
    cin >> numPoints;
    if (numPoints < 3) return;

    vector<Point3D> polygon(numPoints);
    for (int i = 0; i < numPoints; ++i) {
        cout << "Vertex " << i << " (x y): ";
        cin >> polygon[i].x >> polygon[i].y;
        polygon[i].z = 0;
    }

    Point3D facePoint = { 0, 0, 0 };
    for (const auto& p : polygon) {
        facePoint.x += p.x;
        facePoint.y += p.y;
    }
    facePoint.x /= numPoints;
    facePoint.y /= numPoints;

    vector<Point3D> newVertices;
    for (int i = 0; i < numPoints; ++i) {
        Point3D p = polygon[i];
        Point3D pNext = polygon[(i + 1) % numPoints];
        Point3D pPrev = polygon[(i - 1 + numPoints) % numPoints];

        Point3D edge1Mid = { (p.x + pPrev.x) / 2, (p.y + pPrev.y) / 2, 0 };
        Point3D edge2Mid = { (p.x + pNext.x) / 2, (p.y + pNext.y) / 2, 0 };

        Point3D newP = {
            (p.x + edge1Mid.x + edge2Mid.x + facePoint.x) / 4,
            (p.y + edge1Mid.y + edge2Mid.y + facePoint.y) / 4,
            0
        };
        newVertices.push_back(newP);
    }

    PPMImage img(600, 600);
    float minX, maxX, minY, maxY;
    Visualizer::getBounds(polygon, minX, maxX, minY, maxY);

    Visualizer::drawPolygon(img, polygon, minX, maxX, minY, maxY, { 255, 0, 0 }, true);

    Point3D fpScreen = Visualizer::mapToScreen(facePoint, 600, 600, minX, maxX, minY, maxY);
    img.drawPoint((int)fpScreen.x, (int)fpScreen.y, { 0, 255, 255 }, 3);

    Visualizer::drawPolygon(img, newVertices, minX, maxX, minY, maxY, { 0, 255, 0 }, true);

    img.save("doo_sabin.ppm");
    cout << "Saved to doo_sabin.ppm\n";
}

int main() {
    while (true) {
        cout << "\nCurves and Surfaces Generator\n";
        cout << "1. Cubic Bezier Curve\n";
        cout << "2. Bezier Surface\n";
        cout << "3. Doo-Sabin Face\n";
        cout << "4. Exit\n";
        cout << "Select option: ";

        int choice;
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            string ignore;
            cin >> ignore;
            continue;
        }

        switch (choice) {
        case 1: runCubicBezier(); break;
        case 2: runBezierSurface(); break;
        case 3: runDooSabin(); break;
        case 4: return 0;
        default: cout << "Invalid option\n";
        }
    }
}