#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdlib>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Point {
    float x = 0.0f;
    float y = 0.0f;
    Point() = default;
    Point(float _x, float _y) : x(_x), y(_y) {}
};

// ----------------- Global Variables -----------------
float car1X = 0, car1Y = 0;
float car2X = 0, car2Y = 0;
float roadAngle = 25.0f;
float mdx = 0, mdy = 0;
float pdx = 0, pdy = 0;
bool car1Moving = false;
bool car2Moving = false;
float carSpeed = 2.0f;

// ----------------- Function Declarations -----------------
void init();
void display();
void drawLineBresenham(int x0, int y0, int x1, int y1);
void transformPoint(float x, float y, const float matrix[3][3], float& xr, float& yr);
void createTranslationMatrix(float tx, float ty, float matrix[3][3]);
void createRotationMatrix(float angle, float matrix[3][3]);
void multiplyMatrices(const float A[3][3], const float B[3][3], float result[3][3]);
void rotatePointMatrix(float x, float y, float angle, float px, float py, float& xr, float& yr);
void translatePointMatrix(float x, float y, float tx, float ty, float& xr, float& yr);
void scanLineFill(std::vector<Point>& vertices, float r, float g, float b);
void drawRoadDivider(float x, float y, float length, float width, float dx, float dy);
void drawLampPost(float x, float y, float height = 100, bool faceLeft = false);
void drawMoon(float x, float y, float radius);
void drawCircleFilled(int xc, int yc, int r, float red, float green, float blue);
std::vector<Point> applyMatrixTransform(const std::vector<Point>& vertices, const float matrix[3][3]);
void drawShearedCar(float x, float y, float angle, float scale, float r1, float g1, float b1, float r2, float g2, float b2);
void mouse(int button, int state, int x, int y);
void update(int value);

// Building-related functions
void drawBuildingWindows(const std::vector<Point>& buildingFace, int rows, int cols, float offsetX, float offsetY);
void drawBuilding(float x, float y, float scale = 1.0f);

// ----------------- Matrix Operations -----------------
void transformPoint(float x, float y, const float matrix[3][3], float& xr, float& yr) {
    xr = matrix[0][0] * x + matrix[0][1] * y + matrix[0][2] * 1;
    yr = matrix[1][0] * x + matrix[1][1] * y + matrix[1][2] * 1;
}

void createTranslationMatrix(float tx, float ty, float matrix[3][3]) {
    matrix[0][0] = 1; matrix[0][1] = 0; matrix[0][2] = tx;
    matrix[1][0] = 0; matrix[1][1] = 1; matrix[1][2] = ty;
    matrix[2][0] = 0; matrix[2][1] = 0; matrix[2][2] = 1;
}

void createRotationMatrix(float angle, float matrix[3][3]) {
    float rad = angle * (float)M_PI / 180.0f;
    float c = cosf(rad), s = sinf(rad);
    matrix[0][0] = c;  matrix[0][1] = -s; matrix[0][2] = 0;
    matrix[1][0] = s;  matrix[1][1] = c;  matrix[1][2] = 0;
    matrix[2][0] = 0;  matrix[2][1] = 0;  matrix[2][2] = 1;
}

void createShearMatrix(float shx, float shy, float matrix[3][3]) {
    matrix[0][0] = 1;   matrix[0][1] = shx; matrix[0][2] = 0;
    matrix[1][0] = shy; matrix[1][1] = 1;   matrix[1][2] = 0;
    matrix[2][0] = 0;   matrix[2][1] = 0;   matrix[2][2] = 1;
}

void multiplyMatrices(const float A[3][3], const float B[3][3], float result[3][3]) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            result[i][j] = 0;
            for (int k = 0; k < 3; k++)
                result[i][j] += A[i][k] * B[k][j];
        }
    }
}

std::vector<Point> applyMatrixTransform(const std::vector<Point>& vertices, const float matrix[3][3]) {
    std::vector<Point> transformed;
    for (const auto& v : vertices) {
        float x, y;
        transformPoint(v.x, v.y, matrix, x, y);
        transformed.push_back(Point(x, y));
    }
    return transformed;
}

// ----------------- Initialization -----------------
void init() {
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    gluOrtho2D(0, 800, 0, 800);
}

// ----------------- Mouse Interaction -----------------
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float glX = x;
        float glY = 800 - y;

        float dist1 = sqrt(pow(glX - car1X, 2) + pow(glY - car1Y, 2));
        if (dist1 < 50) {
            car1Moving = !car1Moving;
        }

        float dist2 = sqrt(pow(glX - car2X, 2) + pow(glY - car2Y, 2));
        if (dist2 < 50) {
            car2Moving = !car2Moving;
        }
    }
}

// ----------------- Animation Update -----------------
void update(int value) {
    if (car1Moving) {
        translatePointMatrix(car1X, car1Y, -mdx * carSpeed, -mdy * carSpeed, car1X, car1Y);
        if (car1X > 900 || car1Y > 900 || car1X < -100 || car1Y < -100) {
            car1Moving = false;
            float mx0, my0, mx1, my1;
            rotatePointMatrix(-200, 400, roadAngle, 400, 400, mx0, my0);
            rotatePointMatrix(1200, 400, roadAngle, 400, 400, mx1, my1);

            float roadMdx = mx1 - mx0, roadMdy = my1 - my0;
            float roadMlen = sqrtf(roadMdx * roadMdx + roadMdy * roadMdy);
            roadMdx /= roadMlen; roadMdy /= roadMlen;

            float roadPdx = -roadMdy;
            float roadPdy = roadMdx;

            car1X = mx0 + roadMdx * 400.0f - roadPdx * 50;
            car1Y = my0 + roadMdy * 400.0f - roadPdy * 50;
        }
    }

    if (car2Moving) {
        translatePointMatrix(car2X, car2Y, -mdx * carSpeed, -mdy * carSpeed, car2X, car2Y);
        if (car2X > 900 || car2Y > 900 || car2X < -100 || car2Y < -100) {
            car2Moving = false;
            float mx0, my0, mx1, my1;
            rotatePointMatrix(-200, 400, roadAngle, 400, 400, mx0, my0);
            rotatePointMatrix(1200, 400, roadAngle, 400, 400, mx1, my1);

            float roadMdx = mx1 - mx0, roadMdy = my1 - my0;
            float roadMlen = sqrtf(roadMdx * roadMdx + roadMdy * roadMdy);
            roadMdx /= roadMlen; roadMdy /= roadMlen;

            float roadPdx = -roadMdy;
            float roadPdy = roadMdx;

            car2X = mx0 + roadMdx * 600.0f + roadPdx * 50;
            car2Y = my0 + roadMdy * 600.0f + roadPdy * 50;
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ----------------- Bresenham Line Algorithm -----------------
void drawLineBresenham(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        glVertex2i(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

// ----------------- Rotation using Matrix Composition -----------------
void rotatePointMatrix(float x, float y, float angle, float px, float py, float& xr, float& yr) {
    float T1[3][3], R[3][3], T2[3][3], temp[3][3], M[3][3];

    createTranslationMatrix(-px, -py, T1);
    createRotationMatrix(angle, R);
    createTranslationMatrix(px, py, T2);

    multiplyMatrices(R, T1, temp);
    multiplyMatrices(T2, temp, M);

    transformPoint(x, y, M, xr, yr);
}

// ----------------- Translation -----------------
void translatePointMatrix(float x, float y, float tx, float ty, float& xr, float& yr) {
    float T[3][3];
    createTranslationMatrix(tx, ty, T);
    transformPoint(x, y, T, xr, yr);
}

// ----------------- Scan Line Fill -----------------
void scanLineFill(std::vector<Point>& vertices, float r, float g, float b) {
    if (vertices.size() < 3) return;

    float yMin = vertices[0].y, yMax = vertices[0].y;
    for (const auto& v : vertices) {
        yMin = std::min(yMin, v.y);
        yMax = std::max(yMax, v.y);
    }

    glColor3f(r, g, b);

    for (int y = (int)yMin; y <= (int)yMax; y++) {
        std::vector<float> intersections;

        for (size_t i = 0; i < vertices.size(); i++) {
            size_t j = (i + 1) % vertices.size();
            float y1 = vertices[i].y;
            float y2 = vertices[j].y;
            if ((y1 <= y && y < y2) || (y2 <= y && y < y1)) {
                float x1 = vertices[i].x;
                float x2 = vertices[j].x;
                float x = x1 + (y - y1) * (x2 - x1) / (y2 - y1);
                intersections.push_back(x);
            }
        }

        std::sort(intersections.begin(), intersections.end());

        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            glBegin(GL_LINES);
            glVertex2f(intersections[i], y);
            glVertex2f(intersections[i + 1], y);
            glEnd();
        }
    }
}

// ----------------- Unified Circle Drawing (Midpoint Circle Algorithm) -----------------
void drawCircleFilled(int xc, int yc, int r, float red, float green, float blue) {
    glColor3f(red, green, blue);

    int x = 0, y = r;
    int d = 1 - r;

    while (x <= y) {
        glBegin(GL_LINES);
        glVertex2i(xc - x, yc + y); glVertex2i(xc + x, yc + y);
        glVertex2i(xc - x, yc - y); glVertex2i(xc + x, yc - y);
        glVertex2i(xc - y, yc + x); glVertex2i(xc + y, yc + x);
        glVertex2i(xc - y, yc - x); glVertex2i(xc + y, yc - x);
        glEnd();

        if (d < 0)
            d += 2 * x + 3;
        else {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

// ----------------- Moon -----------------
void drawMoon(float x, float y, float radius) {
    int ix = (int)x, iy = (int)y, ir = (int)radius;

    drawCircleFilled(ix, iy, ir, 0.9f, 0.9f, 0.7f);
    drawCircleFilled(ix - ir * 0.3f, iy + ir * 0.2f, ir * 0.15f, 0.7f, 0.7f, 0.5f);
    drawCircleFilled(ix + ir * 0.2f, iy - ir * 0.3f, ir * 0.1f, 0.7f, 0.7f, 0.5f);
    drawCircleFilled(ix + ir * 0.1f, iy + ir * 0.4f, ir * 0.08f, 0.7f, 0.7f, 0.5f);
}

// ----------------- Building Functions -----------------
void drawBuildingWindows(const std::vector<Point>& originalRect, const float transformMatrix[3][3], int rows, int cols) {
    // Calculate bounds of original rectangle before transformation
    float minX = originalRect[0].x, maxX = originalRect[0].x;
    float minY = originalRect[0].y, maxY = originalRect[0].y;

    for (const auto& vertex : originalRect) {
        minX = std::min(minX, vertex.x);
        maxX = std::max(maxX, vertex.x);
        minY = std::min(minY, vertex.y);
        maxY = std::max(maxY, vertex.y);
    }

    float width = maxX - minX;
    float height = maxY - minY;

    float marginX = width * 0.1f;
    float marginY = height * 0.1f;
    float availableWidth = width - 2 * marginX;
    float availableHeight = height - 2 * marginY;

    float windowWidth = availableWidth / cols * 0.6f;
    float windowHeight = availableHeight / rows * 0.6f;
    float spacingX = availableWidth / cols;
    float spacingY = availableHeight / rows;

    glColor3f(0.8f, 0.9f, 1.0f);

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            // Calculate window position in original coordinate system
            float winX = minX + marginX + col * spacingX + (spacingX - windowWidth) * 0.5f;
            float winY = minY + marginY + row * spacingY + (spacingY - windowHeight) * 0.5f;

            // Create window rectangle in original coordinates
            std::vector<Point> window = {
                Point(winX, winY),
                Point(winX + windowWidth, winY),
                Point(winX + windowWidth, winY + windowHeight),
                Point(winX, winY + windowHeight)
            };

            // Apply the same transformation matrix as the building face
            std::vector<Point> transformedWindow = applyMatrixTransform(window, transformMatrix);

            // Draw the transformed window
            glBegin(GL_POLYGON);
            for (const auto& p : transformedWindow) {
                glVertex2f(p.x, p.y);
            }
            glEnd();

            // Window frame (darker)
            glColor3f(0.3f, 0.3f, 0.4f);
            glLineWidth(2);
            glBegin(GL_LINE_LOOP);
            for (const auto& p : transformedWindow) {
                glVertex2f(p.x, p.y);
            }
            glEnd();
            glColor3f(0.8f, 0.9f, 1.0f); // Reset to window color
        }
    }
}

void drawBuilding(float x, float y, float scale) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(scale, scale, 1.0f);

    std::vector<Point> buildingRect = {
        Point(-80.0f, -120.0f),
        Point(80.0f, -120.0f),
        Point(80.0f, 120.0f),
        Point(-80.0f, 120.0f)
    };

    // Front face with shear
    float shearMatrix1[3][3];
    createShearMatrix(0.0f, -0.3f, shearMatrix1);
    std::vector<Point> sheared1 = applyMatrixTransform(buildingRect, shearMatrix1);

    glColor3f(0.4f, 0.45f, 0.5f);
    scanLineFill(sheared1, 0.4f, 0.45f, 0.5f);
    drawBuildingWindows(buildingRect, shearMatrix1, 8, 4); // Pass original rect and transformation matrix

    // Side face with shear and translation
    float shearMatrix2[3][3], transMatrix[3][3], combinedMatrix[3][3];
    createShearMatrix(0.0f, 0.3f, shearMatrix2);
    createTranslationMatrix(155.0f, 0.0f, transMatrix);
    multiplyMatrices(transMatrix, shearMatrix2, combinedMatrix);

    std::vector<Point> sheared2 = applyMatrixTransform(buildingRect, combinedMatrix);

    glColor3f(0.3f, 0.35f, 0.4f);
    scanLineFill(sheared2, 0.3f, 0.35f, 0.4f);
    drawBuildingWindows(buildingRect, combinedMatrix, 8, 3); // Pass original rect and combined transformation matrix

    // Building roof
    float frontTopLeft_X = sheared1[3].x;
    float frontTopLeft_Y = sheared1[3].y;
    float frontTopRight_X = sheared1[2].x;
    float frontTopRight_Y = sheared1[2].y;

    float sideTopLeft_X = sheared2[3].x;
    float sideTopLeft_Y = sheared2[3].y;
    float sideTopRight_X = sheared2[2].x;
    float sideTopRight_Y = sheared2[2].y;

    glColor3f(0.25f, 0.3f, 0.35f);
    glBegin(GL_POLYGON);
    glVertex2f(frontTopLeft_X, frontTopLeft_Y);
    glVertex2f(frontTopRight_X, frontTopRight_Y + 85.0f);
    glVertex2f(sideTopRight_X, sideTopRight_Y);
    glVertex2f(sideTopLeft_X, sideTopLeft_Y);
    glEnd();

    glPopMatrix();
}

// ----------------- Sheared Car Drawing with Matrix Transformations -----------------
void drawShearedCar(float x, float y, float angle, float scale, float r1, float g1, float b1, float r2, float g2, float b2) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(angle, 0, 0, 1);
    glScalef(scale, scale, 1.0f);

    std::vector<Point> rect = {
        Point(-20, -20), Point(20, -20), Point(20, 20), Point(-20, 20)
    };

    // Left side shear
    float shearMatrix1[3][3];
    createShearMatrix(0.0f, -0.5f, shearMatrix1);
    std::vector<Point> sheared1 = applyMatrixTransform(rect, shearMatrix1);
    scanLineFill(sheared1, r1 * 0.6f, g1 * 0.6f, b1 * 0.6f);

    // Right side shear with translation
    float shearMatrix2[3][3], transMatrix[3][3], combinedMatrix[3][3];
    createShearMatrix(0.0f, 0.5f, shearMatrix2);
    createTranslationMatrix(40.0f, 0.0f, transMatrix);
    multiplyMatrices(transMatrix, shearMatrix2, combinedMatrix);

    std::vector<Point> sheared2 = applyMatrixTransform(rect, combinedMatrix);
    scanLineFill(sheared2, r2 * 0.8f, g2 * 0.8f, b2 * 0.8f);

    // Top face
    glColor3f(r1 * 0.9f, g1 * 0.9f, b1 * 0.9f);
    glBegin(GL_POLYGON);
    glVertex2f(-20, 30);
    glVertex2f(20, 50);
    glVertex2f(60, 30);
    glVertex2f(20, 10);
    glEnd();

    // Windshield
    float windshieldMatrix[3][3], windTransMatrix[3][3], windCombined[3][3];
    createShearMatrix(0.25f, -0.5f, windshieldMatrix);
    createTranslationMatrix(45.0f, 60.0f, windTransMatrix);
    multiplyMatrices(windTransMatrix, windshieldMatrix, windCombined);

    std::vector<Point> windshield = applyMatrixTransform(rect, windCombined);
    scanLineFill(windshield, 0.1f, 0.15f, 0.3f);

    // Rear section
    float rearMatrix[3][3], rearTransMatrix[3][3], rearCombined[3][3];
    createShearMatrix(0.0f, 0.5f, rearMatrix);
    createTranslationMatrix(80.0f, 20.0f, rearTransMatrix);
    multiplyMatrices(rearTransMatrix, rearMatrix, rearCombined);

    std::vector<Point> rear = applyMatrixTransform(rect, rearCombined);
    scanLineFill(rear, r2, g2, b2);

    // Additional body parts
    glColor3f(r1 * 0.7f, g1 * 0.7f, b1 * 0.7f);
    glBegin(GL_POLYGON);
    glVertex2f(70, 70);
    glVertex2f(60, 30);
    glVertex2f(100, 50);
    glVertex2f(100, 90);
    glEnd();

    glColor3f(r2 * 0.9f, g2 * 0.9f, b2 * 0.9f);
    glBegin(GL_POLYGON);
    glVertex2f(30, 90);
    glVertex2f(65, 110);
    glVertex2f(100, 90);
    glVertex2f(70, 70);
    glEnd();

    // Wheels using unified circle function
    drawCircleFilled(40, -20, 15, 0.2f, 0.2f, 0.2f);
    drawCircleFilled(80, 0, 15, 0.2f, 0.2f, 0.2f);
    drawCircleFilled(40, -20, 10, 0.7f, 0.7f, 0.7f);
    drawCircleFilled(80, 0, 10, 0.7f, 0.7f, 0.7f);

    glPopMatrix();
}

// ----------------- Lamp Post (Base Implementation) -----------------
void drawBaseLampPost(float x, float y, bool faceLeft) {
    float height = 100.0f;
    int dir = faceLeft ? -1 : 1;

    float px, py; // transformed points

    // Pole
    glColor3f(0.8f, 0.8f, 0.8f);
    glLineWidth(3);
    glBegin(GL_LINES);
    translatePointMatrix(0, 0, x, y, px, py);
    glVertex2f(px, py);
    translatePointMatrix(0, height, x, y, px, py);
    glVertex2f(px, py);
    glEnd();

    // Slanted arm
    glBegin(GL_LINES);
    translatePointMatrix(0, height, x, y, px, py);
    glVertex2f(px, py);
    translatePointMatrix(dir * 40, height + 20, x, y, px, py);
    glVertex2f(px, py);
    glEnd();

    // Lamp rectangle
    glColor3f(1.0f, 1.0f, 0.4f);
    glBegin(GL_POLYGON);
    translatePointMatrix(dir * 35, height + 15, x, y, px, py);
    glVertex2f(px, py);
    translatePointMatrix(dir * 45, height + 15, x, y, px, py);
    glVertex2f(px, py);
    translatePointMatrix(dir * 45, height + 25, x, y, px, py);
    glVertex2f(px, py);
    translatePointMatrix(dir * 35, height + 25, x, y, px, py);
    glVertex2f(px, py);
    glEnd();
}

// ----------------- Road Divider (Base Implementation) -----------------
void drawBaseDivider(float x, float y, float length, float width, float dx, float dy) {
    float nx = -dy, ny = dx;
    float nLen = sqrtf(nx * nx + ny * ny);
    nx /= nLen; ny /= nLen;

    float hl = length * 0.5f;
    float hw = width * 0.5f;

    std::vector<Point> vertices = {
        Point(-dx * hl - nx * hw, -dy * hl - ny * hw),
        Point(dx * hl - nx * hw, dy * hl - ny * hw),
        Point(dx * hl + nx * hw, dy * hl + ny * hw),
        Point(-dx * hl + nx * hw, -dy * hl + ny * hw)
    };

    // Apply translation to all vertices using our translation matrix
    for (auto& vertex : vertices) {
        translatePointMatrix(vertex.x, vertex.y, x, y, vertex.x, vertex.y);
    }

    scanLineFill(vertices, 1.0f, 1.0f, 0.0f);
}

// ----------------- Display -----------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    drawMoon(720, 720, 40);
    drawBuilding(150, 600, 0.8f);

    // Road using matrix transformations
    int x0 = -200, y0 = 400, x1 = 1200, y1 = 400;
    int x2 = x0, y2 = y0 - 300, x3 = x1, y3 = y1 - 300;

    float rx0, ry0, rx1, ry1, rx2, ry2, rx3, ry3;
    rotatePointMatrix(x0, y0, roadAngle, 400, 400, rx0, ry0);
    rotatePointMatrix(x1, y1, roadAngle, 400, 400, rx1, ry1);
    rotatePointMatrix(x2, y2, roadAngle, 400, 400, rx2, ry2);
    rotatePointMatrix(x3, y3, roadAngle, 400, 400, rx3, ry3);

    std::vector<Point> roadPolygon = { {rx0, ry0}, {rx1, ry1}, {rx3, ry3}, {rx2, ry2} };
    scanLineFill(roadPolygon, 0.3f, 0.3f, 0.3f);

    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_POINTS);
    drawLineBresenham((int)rx0, (int)ry0, (int)rx1, (int)ry1);
    drawLineBresenham((int)rx1, (int)ry1, (int)rx3, (int)ry3);
    drawLineBresenham((int)rx3, (int)ry3, (int)rx2, (int)ry2);
    drawLineBresenham((int)rx2, (int)ry2, (int)rx0, (int)ry0);
    glEnd();

    // Road dividers
    float mx0 = (rx0 + rx2) * 0.5f;
    float my0 = (ry0 + ry2) * 0.5f;
    float mx1 = (rx1 + rx3) * 0.5f;
    float my1 = (ry1 + ry3) * 0.5f;

    mdx = mx1 - mx0;
    mdy = my1 - my0;
    float mlen = sqrtf(mdx * mdx + mdy * mdy);
    mdx /= mlen;
    mdy /= mlen;

    // Road dividers using our custom translation matrix
    float dividerLength = 40.0f;
    float dividerWidth = 6.0f;
    float spacing = 80.0f;

    for (float s = 230; s < mlen - 50; s += dividerLength + spacing) {
        // Calculate position along road using translation matrix
        float dividerX = mx0 + mdx * s;
        float dividerY = my0 + mdy * s;

        drawBaseDivider(dividerX, dividerY, dividerLength, dividerWidth, mdx, mdy);
    }

    pdx = -mdy;
    pdy = mdx;
    float offset = 170;

    // Cars
    if (!car1Moving) {
        car1X = mx0 + mdx * 400.0f - pdx * 50;
        car1Y = my0 + mdy * 400.0f - pdy * 50;
    }
    drawShearedCar(car1X, car1Y, 0.0f, 0.8f, 0.2f, 0.4f, 0.8f, 0.8f, 0.2f, 0.2f);

    if (!car2Moving) {
        car2X = mx0 + mdx * 600.0f + pdx * 50;
        car2Y = my0 + mdy * 600.0f + pdy * 50;
    }
    drawShearedCar(car2X, car2Y, 0.0f, 0.9f, 0.2f, 0.8f, 0.4f, 0.6f, 0.3f, 0.8f);

    // Lamp posts using our custom translation matrix
    float lampSpacing = 150.0f;
    for (float s = 50; s < mlen - 50; s += lampSpacing) {
        // Left side lamp posts (face right)
        float lx_left = mx0 + mdx * s + pdx * offset;
        float ly_left = my0 + mdy * s + pdy * offset;

        drawBaseLampPost(lx_left, ly_left, false); // face right

        // Right side lamp posts (face left)
        float lx_right = mx0 + mdx * s - pdx * offset;
        float ly_right = my0 + mdy * s - pdy * offset;

        drawBaseLampPost(lx_right, ly_right, true); // face left
    }

    glFlush();
}

// ----------------- Main -----------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_SINGLE);
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(800, 800);
    glutCreateWindow("Optimized Night City with Buildings");
    init();
    glutDisplayFunc(display);
    glutMouseFunc(mouse);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}