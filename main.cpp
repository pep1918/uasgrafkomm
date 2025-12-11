#define _CRT_SECURE_NO_WARNINGS
#define _USE_MATH_DEFINES

#include <math.h>
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// --- DEFINE FALLBACK ---
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

// --- ENUM WAKTU ---
typedef enum { PAGI, SIANG, MALAM } TimeMode;
TimeMode currentTime = SIANG;

// --- KAMERA & INTERAKSI ---
float angleX = 25.0f, angleY = -45.0f;
float zoomZ = -150.0f;
int lastMouseX, lastMouseY;
bool isDragging = false;

// --- ANIMASI ---
float fountainPulse = 0.0f;
float cloudOffset = 0.0f;
float carPos = 0.0f; // Posisi mobil

// --- WARNA MATERIAL ---
const float COL_CONCRETE[] = { 0.95f, 0.95f, 0.93f };
const float COL_GLASS_DAY[] = { 0.1f, 0.2f, 0.3f };
const float COL_GLASS_NIGHT[] = { 0.95f, 0.85f, 0.5f };
const float COL_GRASS[] = { 0.18f, 0.45f, 0.18f };
const float COL_ASPHALT[] = { 0.12f, 0.12f, 0.12f };
const float COL_SIDEWALK[] = { 0.6f, 0.6f, 0.6f };
const float COL_AUDITORIUM[] = { 0.78f, 0.78f, 0.72f };
const float COL_ROOF_TEAL[] = { 0.18f, 0.55f, 0.62f };
const float COL_WATER[] = { 0.24f, 0.6f, 0.85f };
const float COL_TREE_TRUNK[] = { 0.45f, 0.32f, 0.22f };
const float COL_TREE_LEAF[] = { 0.05f, 0.45f, 0.05f };
const float COL_BENCH_WOOD[] = { 0.6f, 0.4f, 0.2f };

// --- GEDUNG UTAMA ---
const int FLOORS = 8;
const float R_BASE = 14.0f;
const float R_OUTER = 13.0f;
const float R_INNER = 12.2f;
const float H_FLOOR = 4.0f;
const float H_BAND = 1.2f;
const float H_GLASS = 2.8f;

// --- HELPERS MATERIAL ---
void setMaterial(bool isEmissive, float r, float g, float b, float emissivePower) {
    GLfloat amb[4] = { r * 0.3f, g * 0.3f, b * 0.3f, 1.0f };
    GLfloat dif[4] = { r, g, b, 1.0f };
    GLfloat spec[4] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat emis[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    if (isEmissive) {
        emis[0] = r * emissivePower;
        emis[1] = g * emissivePower;
        emis[2] = b * emissivePower;
    }
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emis);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, isEmissive ? 5.0f : 20.0f);
}

// --- GEOMETRY HELPERS ---
void drawBox(float w, float h, float d) {
    glPushMatrix();
    glScalef(w, h, d);
    glutSolidCube(1.0f);
    glPopMatrix();
}

void drawCylinderTegak(float r, float h) {
    GLUquadric* q = gluNewQuadric();
    glPushMatrix(); glRotatef(-90, 1, 0, 0); gluCylinder(q, r, r, h, 40, 1); glPopMatrix();
    gluDeleteQuadric(q);
}

void drawDiskTegak(float rInner, float rOuter) {
    GLUquadric* q = gluNewQuadric();
    glPushMatrix(); glRotatef(-90, 1, 0, 0); gluDisk(q, rInner, rOuter, 40, 1); glPopMatrix();
    gluDeleteQuadric(q);
}

// --- NEW: 3D TEXT ---
void drawText3D(const char* str, float x, float y, float z, float scale, float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);
    setMaterial(true, r, g, b, 0.2f); // Sedikit bercahaya
    glColor3f(r, g, b);
    glLineWidth(2.5f);
    for (const char* c = str; *c; c++) {
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    }
    glPopMatrix();
}

// --- NEW: CLOUDS ---
void drawCloud(float x, float y, float z, float s) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(s, s * 0.6f, s * 0.8f);
    setMaterial(false, 0.95f, 0.95f, 0.95f, 0.0f);
    glColor3f(0.95f, 0.95f, 0.95f);

    glutSolidSphere(1.0f, 10, 10);
    glTranslatef(0.8f, 0.2f, 0.0f); glutSolidSphere(0.8f, 10, 10);
    glTranslatef(-1.4f, -0.1f, 0.2f); glutSolidSphere(0.9f, 10, 10);
    glPopMatrix();
}

void drawCloudsSystem() {
    float shift = cloudOffset * 10.0f;
    // Awan 1
    float c1 = fmod(shift, 400.0f) - 200.0f;
    drawCloud(c1, 80.0f, -50.0f, 8.0f);
    // Awan 2
    float c2 = fmod(shift + 100.0f, 400.0f) - 200.0f;
    drawCloud(c2, 90.0f, 20.0f, 10.0f);
    // Awan 3
    float c3 = fmod(shift + 250.0f, 400.0f) - 200.0f;
    drawCloud(c3, 85.0f, 80.0f, 7.0f);
}

// --- NEW: BENCH ---
void drawBench(float x, float z, float angle) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(angle, 0, 1, 0);

    setMaterial(false, COL_BENCH_WOOD[0], COL_BENCH_WOOD[1], COL_BENCH_WOOD[2], 0.0f);
    glColor3fv(COL_BENCH_WOOD);

    // Seat
    glPushMatrix(); glTranslatef(0, 0.6f, 0); drawBox(3.0f, 0.2f, 1.2f); glPopMatrix();
    // Back
    glPushMatrix(); glTranslatef(0, 1.2f, -0.5f); drawBox(3.0f, 1.0f, 0.2f); glPopMatrix();
    // Legs
    setMaterial(false, 0.2f, 0.2f, 0.2f, 0.0f); // Iron
    glColor3f(0.2f, 0.2f, 0.2f);
    glPushMatrix(); glTranslatef(1.2f, 0.3f, 0); drawBox(0.2f, 0.6f, 1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(-1.2f, 0.3f, 0); drawBox(0.2f, 0.6f, 1.0f); glPopMatrix();

    glPopMatrix();
}

// --- NEW: MOVING CAR ---
void drawCar(float x, float z, float rot, float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(rot, 0, 1, 0);

    // Body
    setMaterial(false, r, g, b, 0.0f);
    glColor3f(r, g, b);
    glPushMatrix(); glTranslatef(0, 0.8f, 0); drawBox(4.0f, 0.8f, 2.0f); glPopMatrix(); // Lower
    glPushMatrix(); glTranslatef(0, 1.5f, 0); drawBox(2.5f, 0.7f, 1.8f); glPopMatrix(); // Upper

    // Wheels
    setMaterial(false, 0.1f, 0.1f, 0.1f, 0.0f);
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(1.2f, 0.4f, 1.0f); drawBox(0.8f, 0.8f, 0.2f); glPopMatrix();
    glPushMatrix(); glTranslatef(-1.2f, 0.4f, 1.0f); drawBox(0.8f, 0.8f, 0.2f); glPopMatrix();
    glPushMatrix(); glTranslatef(1.2f, 0.4f, -1.0f); drawBox(0.8f, 0.8f, 0.2f); glPopMatrix();
    glPushMatrix(); glTranslatef(-1.2f, 0.4f, -1.0f); drawBox(0.8f, 0.8f, 0.2f); glPopMatrix();

    // Headlights (Menyala saat malam)
    if (currentTime == MALAM) {
        setMaterial(true, 1.0f, 1.0f, 0.8f, 1.0f); // High emission
        glColor3f(1.0f, 1.0f, 0.8f);
    }
    else {
        setMaterial(false, 0.9f, 0.9f, 0.8f, 0.0f);
        glColor3f(0.9f, 0.9f, 0.8f);
    }
    glPushMatrix(); glTranslatef(1.9f, 0.8f, 0.6f); glutSolidSphere(0.3f, 8, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(1.9f, 0.8f, -0.6f); glutSolidSphere(0.3f, 8, 8); glPopMatrix();

    // Tail lights
    setMaterial(true, 1.0f, 0.0f, 0.0f, 0.5f);
    glColor3f(1.0f, 0.0f, 0.0f);
    glPushMatrix(); glTranslatef(-1.9f, 0.8f, 0.6f); glutSolidSphere(0.2f, 8, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(-1.9f, 0.8f, -0.6f); glutSolidSphere(0.2f, 8, 8); glPopMatrix();

    glPopMatrix();
}

// --- SKYBOX ---
void drawSkybox(float size) {
    glDisable(GL_LIGHTING);
    glPushMatrix();
    glTranslatef(0, size / 2.0f - 10.0f, 0);
    glScalef(size, size, size);

    float top[3], bottom[3], side[3];
    if (currentTime == PAGI) {
        top[0] = 0.95f; top[1] = 0.7f; top[2] = 0.6f;
        bottom[0] = 0.9f; bottom[1] = 0.5f; bottom[2] = 0.35f;
        side[0] = 0.9f; side[1] = 0.6f; side[2] = 0.45f;
    }
    else if (currentTime == SIANG) {
        top[0] = 0.65f; top[1] = 0.9f; top[2] = 1.0f;
        bottom[0] = 0.45f; bottom[1] = 0.75f; bottom[2] = 0.95f;
        side[0] = 0.5f; side[1] = 0.8f; side[2] = 1.0f;
    }
    else {
        top[0] = 0.05f; top[1] = 0.05f; top[2] = 0.12f;
        bottom[0] = 0.02f; bottom[1] = 0.02f; bottom[2] = 0.06f;
        side[0] = 0.03f; side[1] = 0.03f; side[2] = 0.08f;
    }

    glBegin(GL_QUADS);
    // Front
    glColor3fv(side); glVertex3f(-1, -1, 1); glVertex3f(1, -1, 1);
    glColor3fv(top); glVertex3f(1, 1, 1); glVertex3f(-1, 1, 1);
    // Back
    glColor3fv(side); glVertex3f(1, -1, -1); glVertex3f(-1, -1, -1);
    glColor3fv(top); glVertex3f(-1, 1, -1); glVertex3f(1, 1, -1);
    // Left
    glColor3fv(side); glVertex3f(-1, -1, -1); glVertex3f(-1, -1, 1);
    glColor3fv(top); glVertex3f(-1, 1, 1); glVertex3f(-1, 1, -1);
    // Right
    glColor3fv(side); glVertex3f(1, -1, 1); glVertex3f(1, -1, -1);
    glColor3fv(top); glVertex3f(1, 1, -1); glVertex3f(1, 1, 1);
    // Top
    glColor3fv(top); glVertex3f(-1, 1, 1); glVertex3f(1, 1, 1);
    glVertex3f(1, 1, -1); glVertex3f(-1, 1, -1);
    // Bottom
    glColor3fv(bottom); glVertex3f(-1, -1, -1); glVertex3f(1, -1, -1);
    glVertex3f(1, -1, 1); glVertex3f(-1, -1, 1);
    glEnd();

    glPopMatrix();
    glEnable(GL_LIGHTING);
}

// --- FAKE SHADOW ---
void drawShadowDisc(float x, float z, float scale, float alpha) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, alpha);
    glPushMatrix();
    glTranslatef(x, 0.11f, z);
    glRotatef(-90, 1, 0, 0);
    glScalef(scale, scale, 1.0f);
    glutSolidSphere(1.0f, 20, 20);
    glPopMatrix();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// --- DRAW TREE ---
void drawTree(float x, float z) {
    drawShadowDisc(x, z, 4.5f, 0.25f);

    glPushMatrix();
    glTranslatef(x, 0, z);
    setMaterial(false, COL_TREE_TRUNK[0], COL_TREE_TRUNK[1], COL_TREE_TRUNK[2], 0.0f);
    glColor3fv(COL_TREE_TRUNK);
    glPushMatrix(); glTranslatef(0, 3.0f, 0); drawBox(1.0f, 6.0f, 1.0f); glPopMatrix();

    // Leaves
    setMaterial(false, COL_TREE_LEAF[0], COL_TREE_LEAF[1], COL_TREE_LEAF[2], 0.0f);
    glColor3fv(COL_TREE_LEAF);
    glPushMatrix(); glTranslatef(0, 8.0f, 0);
    float sway = sinf(fountainPulse + x * 0.1f + z * 0.2f) * 0.2f;
    glRotatef(sway * 10.0f, 0, 0, 1);
    glutSolidSphere(4.0f, 15, 15);
    glPopMatrix();

    glPopMatrix();
}

// --- DRAW LAMP POST ---
void drawLampPost(float x, float z) {
    drawShadowDisc(x, z, 1.3f, 0.12f);

    glPushMatrix();
    glTranslatef(x, 0, z);
    setMaterial(false, 0.12f, 0.12f, 0.12f, 0.0f);
    glColor3f(0.12f, 0.12f, 0.12f);
    glPushMatrix(); glTranslatef(0, 6.0f, 0); drawBox(0.6f, 12.0f, 0.6f); glPopMatrix();

    // Bulb
    float bulbY = 12.5f;
    if (currentTime == MALAM) {
        setMaterial(true, 1.0f, 0.92f, 0.6f, 0.9f);
    }
    else {
        setMaterial(false, 1.0f, 0.92f, 0.6f, 0.0f);
    }
    glPushMatrix(); glTranslatef(0, bulbY, 0); glutSolidSphere(0.9f, 16, 16); glPopMatrix();
    glPopMatrix();
}

// --- DRAW CURVED BUILDING ---
void drawCurvedBuilding() {
    float totalH = (FLOORS + 1) * H_FLOOR;

    // Podium Dasar
    setMaterial(false, COL_CONCRETE[0], COL_CONCRETE[1], COL_CONCRETE[2], 0.0f);
    glColor3fv(COL_CONCRETE);
    glPushMatrix(); glTranslatef(0, 0, 0); drawCylinderTegak(R_BASE, 2.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 2.0f, 0); drawDiskTegak(0, R_BASE); glPopMatrix();

    drawShadowDisc(0, 0, R_OUTER * 0.8f, 0.35f);

    for (int i = 0; i < FLOORS; i++) {
        float yBase = 2.0f + i * H_FLOOR;

        // A. Kaca Dalam
        if (currentTime == MALAM) {
            setMaterial(true, COL_GLASS_NIGHT[0], COL_GLASS_NIGHT[1], COL_GLASS_NIGHT[2], 0.6f);
            glColor3fv(COL_GLASS_NIGHT);
        }
        else {
            setMaterial(false, COL_GLASS_DAY[0], COL_GLASS_DAY[1], COL_GLASS_DAY[2], 0.0f);
            glColor3fv(COL_GLASS_DAY);
        }
        glPushMatrix(); glTranslatef(0, yBase, 0); drawCylinderTegak(R_INNER, H_GLASS + H_BAND); glPopMatrix();

        // B. Ban Beton Luar
        setMaterial(false, COL_CONCRETE[0], COL_CONCRETE[1], COL_CONCRETE[2], 0.0f);
        glColor3fv(COL_CONCRETE);
        float bandY = yBase + H_GLASS;
        glPushMatrix(); glTranslatef(0, bandY, 0); drawCylinderTegak(R_OUTER, H_BAND); glPopMatrix();
        glPushMatrix(); glTranslatef(0, bandY, 0); drawDiskTegak(R_INNER, R_OUTER); glPopMatrix();
        glPushMatrix(); glTranslatef(0, bandY + H_BAND, 0); drawDiskTegak(R_INNER, R_OUTER); glPopMatrix();
    }
    // Atap
    setMaterial(false, COL_CONCRETE[0], COL_CONCRETE[1], COL_CONCRETE[2], 0.0f);
    glPushMatrix(); glTranslatef(0, 2.0f + FLOORS * H_FLOOR + H_BAND, 0); drawCylinderTegak(R_OUTER, 2.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 2.0f + FLOORS * H_FLOOR + H_BAND + 2.0f, 0); drawDiskTegak(0, R_OUTER); glPopMatrix();

    // Kanopi depan
    glPushMatrix(); glTranslatef(0, H_FLOOR * 1.5f, R_OUTER - 2.0f);
    setMaterial(false, COL_CONCRETE[0], COL_CONCRETE[1], COL_CONCRETE[2], 0.0f);
    glColor3fv(COL_CONCRETE); drawBox(10.0f, 1.0f, 8.0f); glPopMatrix();

    // 3D Text Sign
    drawText3D("FAKULTAS", -3.5f, 5.0f, R_OUTER + 2.5f, 0.015f, 0.2f, 0.2f, 0.2f);
    drawText3D("PSIKOLOGI", -3.8f, 3.5f, R_OUTER + 2.5f, 0.015f, 0.1f, 0.1f, 0.5f);
    drawText3D("UNESA", -2.0f, 1.5f, R_OUTER + 2.5f, 0.02f, 0.8f, 0.6f, 0.1f);
}

// --- SURROUNDINGS ---
void drawSurroundingCampus() {
    setMaterial(false, COL_AUDITORIUM[0], COL_AUDITORIUM[1], COL_AUDITORIUM[2], 0.0f);
    // GOR
    glPushMatrix(); glTranslatef(-55.0f, 0.0f, 10.0f);
    glColor3fv(COL_AUDITORIUM);
    glPushMatrix(); glTranslatef(0, 8.0f, 0); drawBox(40.0f, 16.0f, 60.0f); glPopMatrix();
    glColor3fv(COL_ROOF_TEAL); glPushMatrix(); glTranslatef(0, 17.0f, 0); glRotatef(-5, 1, 0, 0); drawBox(42.0f, 2.0f, 64.0f); glPopMatrix();
    glPopMatrix();

    // Gedung lain
    glPushMatrix(); glTranslatef(55.0f, 10.0f, -40.0f);
    setMaterial(false, COL_AUDITORIUM[0], COL_AUDITORIUM[1], COL_AUDITORIUM[2], 0.0f);
    glColor3fv(COL_AUDITORIUM); drawBox(30.0f, 20.0f, 40.0f);
    glPopMatrix();
}

// --- ENVIRONMENT ---
void drawEnvironment() {
    // Grass
    setMaterial(false, COL_GRASS[0], COL_GRASS[1], COL_GRASS[2], 0.0f);
    glColor3fv(COL_GRASS);
    glPushMatrix(); glTranslatef(0, -0.1f, 0); drawBox(250.0f, 0.2f, 250.0f); glPopMatrix();

    // Road horizontal
    setMaterial(false, COL_ASPHALT[0], COL_ASPHALT[1], COL_ASPHALT[2], 0.0f);
    glColor3fv(COL_ASPHALT);
    glPushMatrix(); glTranslatef(0, 0.11f, 65.0f); drawBox(250.0f, 0.2f, 20.0f); glPopMatrix();
    // Sidewalk (NEW)
    setMaterial(false, COL_SIDEWALK[0], COL_SIDEWALK[1], COL_SIDEWALK[2], 0.0f);
    glColor3fv(COL_SIDEWALK);
    glPushMatrix(); glTranslatef(0, 0.15f, 53.0f); drawBox(250.0f, 0.2f, 4.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 0.15f, 77.0f); drawBox(250.0f, 0.2f, 4.0f); glPopMatrix();

    // Road vertical
    setMaterial(false, COL_ASPHALT[0], COL_ASPHALT[1], COL_ASPHALT[2], 0.0f);
    glColor3fv(COL_ASPHALT);
    glPushMatrix(); glTranslatef(-85.0f, 0.11f, 0.0f); drawBox(20.0f, 0.2f, 200.0f); glPopMatrix();

    // Road markings
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = -120; i < 120; i += 18) {
        glBegin(GL_QUADS);
        glVertex3f((float)i, 0.12f, 66.0f); glVertex3f((float)(i + 10), 0.12f, 66.0f);
        glVertex3f((float)(i + 10), 0.12f, 64.0f); glVertex3f((float)i, 0.12f, 64.0f);
        glEnd();
    }
    glEnable(GL_LIGHTING);

    // Fountain
    glPushMatrix();
    glTranslatef(0, 0.5f, 40.0f);
    // ring concrete
    setMaterial(false, COL_CONCRETE[0], COL_CONCRETE[1], COL_CONCRETE[2], 0.0f); glColor3fv(COL_CONCRETE);
    glutSolidTorus(1.0f, 7.0f, 20, 40);

    // water sphere
    float hScale = 1.0f + 0.08f * sinf(fountainPulse * 2.0f);
    setMaterial(true, COL_WATER[0], COL_WATER[1], COL_WATER[2], 0.25f);
    glPushMatrix(); glTranslatef(0, -0.5f, 0); glScalef(1.0f, hScale, 1.0f); glutSolidSphere(6.5f, 20, 20); glPopMatrix();

    // jets
    setMaterial(true, COL_WATER[0], COL_WATER[1], COL_WATER[2], 0.6f);
    for (int i = 0; i < 8; i++) {
        float a = i * ((float)M_PI * 2.0f / 8.0f) + fountainPulse * 0.3f;
        float rx = cosf(a) * 4.5f, rz = sinf(a) * 4.5f;
        float jh = 2.5f + fabsf(sinf(fountainPulse * 2.0f + i)) * 2.0f;
        glPushMatrix(); glTranslatef(rx, jh, rz); glutSolidSphere(0.4f, 8, 8); glPopMatrix();
    }
    glPopMatrix();

    // Benches (NEW)
    for (int i = -1; i <= 1; i++) {
        drawBench(i * 15.0f, 30.0f, 0.0f);
    }

    // Trees
    for (int i = -4; i <= 4; i++) drawTree(i * 30.0f, 50.0f);
    for (int i = -3; i <= 3; i++) drawTree(-70.0f, i * 30.0f);

    // Lamp posts
    for (int i = -4; i <= 4; i++) drawLampPost(i * 25.0f + 10.0f, 53.0f);

    // Traffic Cars (NEW - Animated)
    // Mobil 1 (Merah, jalan ke kanan)
    float car1X = fmod(carPos, 200.0f) - 100.0f;
    drawCar(car1X, 60.0f, 0.0f, 0.8f, 0.1f, 0.1f);

    // Mobil 2 (Biru, jalan ke kiri)
    float car2X = 100.0f - fmod(carPos + 50.0f, 200.0f);
    drawCar(car2X, 70.0f, 180.0f, 0.1f, 0.2f, 0.8f);

    // Clouds (NEW)
    drawCloudsSystem();
}

// --- HUD ---
void drawText2D(float x, float y, const char* str) {
    glRasterPos2f(x, y);
    while (*str) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *str++);
}

int windowWidth = 1280, windowHeight = 720;
void drawHUD(int winW, int winH) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();

    glDisable(GL_LIGHTING);
    glColor3f(1, 1, 1);
    char buf[128];
    const char* waktu = (currentTime == PAGI) ? "PAGI" : (currentTime == SIANG) ? "SIANG" : "MALAM";
    sprintf(buf, "Waktu: %s   Kamera angX: %.1f angY: %.1f   Zoom: %.1f", waktu, angleX, angleY, zoomZ);
    drawText2D(10, (float)winH - 20, buf);
    drawText2D(10, (float)winH - 36, "Kontrol: 1/2/3 Waktu | Drag Mouse | W/S Zoom | Esc Keluar");
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// --- SETUP LIGHTING ---
void setupLightingForTime() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat lightPos[4], lightAmb[4], lightDif[4], skyCol[4];
    if (currentTime == PAGI) {
        lightPos[0] = 150.0f; lightPos[1] = 50.0f; lightPos[2] = 0.0f; lightPos[3] = 0.0f;
        lightAmb[0] = 0.4f; lightAmb[1] = 0.2f; lightAmb[2] = 0.1f; lightAmb[3] = 1.0f;
        lightDif[0] = 0.8f; lightDif[1] = 0.5f; lightDif[2] = 0.2f; lightDif[3] = 1.0f;
        skyCol[0] = 0.95f; skyCol[1] = 0.75f; skyCol[2] = 0.65f; skyCol[3] = 1.0f;
    }
    else if (currentTime == SIANG) {
        lightPos[0] = 50.0f; lightPos[1] = 200.0f; lightPos[2] = 100.0f; lightPos[3] = 0.0f;
        lightAmb[0] = 0.3f; lightAmb[1] = 0.3f; lightAmb[2] = 0.35f; lightAmb[3] = 1.0f;
        lightDif[0] = 1.0f; lightDif[1] = 0.98f; lightDif[2] = 0.95f; lightDif[3] = 1.0f;
        skyCol[0] = 0.5f; skyCol[1] = 0.75f; skyCol[2] = 0.95f; skyCol[3] = 1.0f;
    }
    else {
        lightPos[0] = -50.0f; lightPos[1] = 150.0f; lightPos[2] = -50.0f; lightPos[3] = 0.0f;
        lightAmb[0] = 0.05f; lightAmb[1] = 0.05f; lightAmb[2] = 0.12f; lightAmb[3] = 1.0f;
        lightDif[0] = 0.2f; lightDif[1] = 0.2f; lightDif[2] = 0.35f; lightDif[3] = 1.0f;
        skyCol[0] = 0.05f; skyCol[1] = 0.05f; skyCol[2] = 0.12f; skyCol[3] = 1.0f;
    }

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDif);
    glClearColor(skyCol[0], skyCol[1], skyCol[2], skyCol[3]);
}

// --- DISPLAY FUNCTION ---
void display() {
    setupLightingForTime();

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    glTranslatef(0, -20.0f, zoomZ);
    glRotatef(angleX, 1, 0, 0);
    glRotatef(angleY, 0, 1, 0);

    drawSkybox(700.0f);
    drawCurvedBuilding();
    drawSurroundingCampus();
    drawEnvironment();
    drawHUD(windowWidth, windowHeight);

    glutSwapBuffers();
}

// --- IDLE ---
void idleFunc() {
    fountainPulse += 0.03f;
    cloudOffset += 0.005f;
    carPos += 0.5f; // Animasi mobil

    if (fountainPulse > 1e6f) fountainPulse = 0.0f;
    if (carPos > 1000.0f) carPos = 0.0f;
    glutPostRedisplay();
}

// --- RESHAPE ---
void reshape(int w, int h) {
    if (h == 0) h = 1;
    windowWidth = w; windowHeight = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(50.0f, (float)w / (float)h, 1.0f, 1200.0f);
    glMatrixMode(GL_MODELVIEW);
}

// --- KEYBOARD ---
void keyboard(unsigned char key, int x, int y) {
    if (key == 27) exit(0);
    if (key == '1') currentTime = PAGI;
    if (key == '2') currentTime = SIANG;
    if (key == '3') currentTime = MALAM;
    if (key == 'w' || key == 'W') zoomZ += 5.0f;
    if (key == 's' || key == 'S') zoomZ -= 5.0f;
    if (key == 'r' || key == 'R') { angleX = 25; angleY = -45; zoomZ = -150; }
    glutPostRedisplay();
}

// --- MOUSE ---
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        isDragging = true; lastMouseX = x; lastMouseY = y;
    }
    else if (button == GLUT_LEFT_BUTTON && state == GLUT_UP) {
        isDragging = false;
    }
    if (button == 3) zoomZ += 5.0f;
    if (button == 4) zoomZ -= 5.0f;
    glutPostRedisplay();
}

// --- MOTION ---
void motion(int x, int y) {
    if (isDragging) {
        angleY += (x - lastMouseX) * 0.4f;
        angleX += (y - lastMouseY) * 0.4f;
        lastMouseX = x; lastMouseY = y;
        glutPostRedisplay();
    }
}

// --- MAIN ---
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("UNESA Kampus - Super Enhanced (Cars, Clouds, Text)");

#ifdef GL_MULTISAMPLE
    glEnable(GL_MULTISAMPLE);
#endif

    setupLightingForTime();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    glEnable(GL_COLOR_MATERIAL);
    // Menebalkan garis untuk font 3D
    glLineWidth(2.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutIdleFunc(idleFunc);

    printf("Kontrol:\n - 1/2/3: Ganti Waktu\n - W/S: Zoom\n - Mouse Drag: Putar\n");

    glutMainLoop();
    return 0;
}