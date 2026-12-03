#include <glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

enum GameState {
    STATE_IDLE,
    STATE_CHOOSING_LEVEL,
    STATE_PREVIEW,
    STATE_SHUFFLING,
    STATE_GUESSING,
    STATE_ROUND_OVER,
    STATE_GOOD_GUESS,
    STATE_GAME_OVER
};

// Posisi Cup (X dan Z untuk lintasan melingkar)
float cupX[3] = { -3.0f, 0.0f, 3.0f };
float cupZ[3] = { 0.0f, 0.0f, 0.0f };

// Posisi Awal dan Target X untuk Animasi Kurva Melingkar
float startX[3] = { -3.0f, 0.0f, 3.0f };
float targetX[3] = { -3.0f, 0.0f, 3.0f };

float cupY = -1.0f;

// Indeks Bola dan Panah Pilihan
int ballCupIndex = 0;
int arrowIndex = 0;

// Variabel Zoom & Rotasi Global (berlaku untuk seluruh objek 3D)
float zoomFactor = 1.0f;
float rotX = 0.0f;
float rotY = 0.0f;

// Status Game, Nyawa, & Level
GameState gameState = STATE_IDLE;
bool levelSelected = false;
int lives = 3;
int stateTimer = 0;

float shuffleSpeed = 0.04f;
int levelShuffleSteps = 6;
const char* levelName = "-";
const char* shuffleMessage = "Sedang memutar cup...";
const char* message = "Tekan 'Enter' untuk mulai, 'PgUp/PgDn' Zoom, 'WASD' Rotasi.";

// Variabel Animasi Perputaran Melengkung
float animProgress = 1.0f;
int shuffleStepCount = 0;
int activeCup1 = 0;
int activeCup2 = 1;

GLUquadric* getCupQuadric() {
    static GLUquadric* quad = nullptr;
    if (!quad) {
        quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);
    }
    return quad;
}

void beginHUD2D(int width, int height) {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, width, 0, height);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void endHUD2D() {
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// Fungsi membuat tulisan sesuai Modul 2.5 (dengan proyeksi 2D HUD)
void write(float x, float y, float z, void* font, const char* string) {
    beginHUD2D(800, 600);

    glColor3f(1.0f, 1.0f, 1.0f);
    glRasterPos3f(x, y, z);
    for (const char* c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }

    endHUD2D();
}

// Fungsi menggambar satu ikon hati merah 2D di koordinat layar (cx, cy)
void drawHeart2D(float cx, float cy, float size) {
    const float pi = 3.14159265f;
    float r = size * 0.28f;
    float lobeOffsetX = size * 0.24f;
    float lobeOffsetY = size * 0.10f;
    float bottomY = cy - size * 0.45f;

    glColor3ub(230, 45, 55);

    // Lobus kiri
    glBegin(GL_POLYGON);
    for (int i = 0; i <= 18; i++) {
        float angle = pi * (float)i / 18.0f;
        float hx = (cx - lobeOffsetX) + cosf(angle) * r;
        float hy = (cy + lobeOffsetY) + sinf(angle) * r;
        glVertex2f(hx, hy);
    }
    glEnd();

    // Lobus kanan
    glBegin(GL_POLYGON);
    for (int i = 0; i <= 18; i++) {
        float angle = pi * (float)i / 18.0f;
        float hx = (cx + lobeOffsetX) + cosf(angle) * r;
        float hy = (cy + lobeOffsetY) + sinf(angle) * r;
        glVertex2f(hx, hy);
    }
    glEnd();

    // Badan segitiga bawah hati
    glBegin(GL_TRIANGLES);
    glVertex2f(cx - lobeOffsetX - r, cy + lobeOffsetY);
    glVertex2f(cx + lobeOffsetX + r, cy + lobeOffsetY);
    glVertex2f(cx, bottomY);
    glEnd();
}

// Fungsi menggambar seluruh hati nyawa merah di pojok kanan atas
void drawLivesHearts() {
    beginHUD2D(800, 600);

    float startXPos = 700.0f;
    float yPos = 556.0f;
    float spacing = 28.0f;
    float heartSize = 22.0f;

    for (int i = 0; i < lives; i++) {
        drawHeart2D(startXPos + i * spacing, yPos, heartSize);
    }

    endHUD2D();
}

// Fungsi menggambar tanda panah 2D berbentuk poligon presisi di atas cup aktif
void drawCustomArrow2D(float worldX, float worldY, float worldZ) {
    GLdouble modelview[16];
    GLdouble projection[16];
    GLint viewport[4];

    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    GLdouble screenX, screenY, screenZ;
    gluProject(worldX, worldY + 2.2f, worldZ, modelview, projection, viewport, &screenX, &screenY, &screenZ);

    float cx = (float)screenX;
    float cy = (float)screenY;

    beginHUD2D(viewport[2], viewport[3]);

    // Warna isi poligon panah (Cyan terang)
    glColor3f(0.0f, 0.8f, 1.0f);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 12.0f, cy + 15.0f);
    glVertex2f(cx + 12.0f, cy + 15.0f);
    glVertex2f(cx + 12.0f, cy - 5.0f);
    glVertex2f(cx + 0.0f, cy - 20.0f);
    glVertex2f(cx - 12.0f, cy - 5.0f);
    glEnd();

    endHUD2D();
}

// Fungsi kamera dan pencahayaan sesuai Modul 7.1
void LV() {
    gluLookAt(0.0f, 2.0f, 7.0f,   // melihat dari mana
        0.0f, 0.0f, 0.0f,   // melihat ke mana
        0.0f, 1.0f, 0.0f);  // up vector

    GLfloat light_position[] = { 3.0f, 8.0f, 6.0f, 1.0f };
    GLfloat ambient_light[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    GLfloat diffuse_light[] = { 0.9f, 0.9f, 0.9f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient_light);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse_light);

    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
}

// Fungsi menggambar bentuk cup
void cup() {
    GLUquadric* quad = getCupQuadric();
    gluCylinder(quad, 0.6f, 0.4f, 1.5f, 20, 20);

    glPushMatrix();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 0.6f, 20, 20);
    glPopMatrix();
}

// Fungsi menggambar meja 3D sebagai alas cup dan bola
void meja() {
    glPushMatrix();
    glTranslatef(0.0f, -1.15f, 0.0f);
    glScalef(9.5f, 0.3f, 5.0f);
    glColor3ub(115, 71, 38);
    glutSolidCube(1.0f);
    glPopMatrix();
}

// Render Cup beserta bola jika dibuka/diangkat
void drawCupAndBall(float x, float y, float z, bool showBall, bool liftCup) {
    float currentCupY = y;
    if (liftCup) currentCupY += 1.5f;

    glPushMatrix();
    glTranslatef(x, currentCupY, z);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);

    glColor3ub(230, 51, 51); // Semua cup berwarna sama (Merah)

    cup();
    glPopMatrix();

    if (showBall) {
        glPushMatrix();
        glTranslatef(x, y + 0.2f, z);
        glColor3ub(255, 255, 255); // Bola Putih
        glutSolidSphere(0.3f, 20, 20);
        glPopMatrix();
    }
}

void resetCupsDefault() {
    cupX[0] = -3.0f; cupZ[0] = 0.0f;
    cupX[1] = 0.0f;  cupZ[1] = 0.0f;
    cupX[2] = 3.0f;  cupZ[2] = 0.0f;
}

void resetToInitialState(const char* nextMessage) {
    gameState = STATE_IDLE;
    levelSelected = false;
    lives = 3;
    stateTimer = 0;

    shuffleSpeed = 0.04f;
    levelShuffleSteps = 6;
    levelName = "-";
    shuffleMessage = "Sedang memutar cup...";

    animProgress = 1.0f;
    shuffleStepCount = 0;
    activeCup1 = 0;
    activeCup2 = 1;

    ballCupIndex = 0;
    resetCupsDefault();

    arrowIndex = 0;
    zoomFactor = 1.0f;
    rotX = 0.0f;
    rotY = 0.0f;
    message = nextMessage;
}

void tampil() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    LV();

    // Transformasi global (Skalasi dan Rotasi) untuk seluruh objek 3D
    glScalef(zoomFactor, zoomFactor, zoomFactor);
    glRotatef(rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    meja();

    bool revealBall = (gameState == STATE_PREVIEW || gameState == STATE_ROUND_OVER ||
        gameState == STATE_GOOD_GUESS || gameState == STATE_GAME_OVER);

    for (int i = 0; i < 3; i++) {
        bool showBall = revealBall && (i == ballCupIndex);
        drawCupAndBall(cupX[i], cupY, cupZ[i], showBall, showBall);
    }

    if (gameState == STATE_GUESSING) {
        drawCustomArrow2D(cupX[arrowIndex], cupY, cupZ[arrowIndex]);
    }

    write(30, 550, 0, GLUT_BITMAP_HELVETICA_18, message);

    char levelText[48];
    snprintf(levelText, sizeof(levelText), "Level: %s", levelName);
    write(550, 550, 0, GLUT_BITMAP_HELVETICA_18, levelText);
    drawLivesHearts();

    write(30, 25, 0, GLUT_BITMAP_HELVETICA_18, "Kontrol: [WASD] Rotasi | [PgUp/PgDn] Zoom | [Panah Kiri/Kanan] Pilih Cup | [R] Reset");
    glutSwapBuffers();
}

void startRound() {
    gameState = STATE_PREVIEW;
    stateTimer = 0;
    ballCupIndex = rand() % 3;
    arrowIndex = 0;
    resetCupsDefault();
    message = "Perhatikan posisi bola di dalam cup...";
}

void applyLevelSettings(int level) {
    switch (level) {
    case 1:
        levelName = "Baby";
        shuffleSpeed = 0.02f;
        levelShuffleSteps = 3;
        shuffleMessage = "Level Baby: Sedang memutar cup...";
        break;
    case 2:
        levelName = "Easy";
        shuffleSpeed = 0.04f;
        levelShuffleSteps = 6;
        shuffleMessage = "Level Easy: Sedang memutar cup...";
        break;
    case 3:
        levelName = "Medium";
        shuffleSpeed = 0.065f;
        levelShuffleSteps = 9;
        shuffleMessage = "Level Medium: Sedang memutar cup...";
        break;
    case 4:
        levelName = "Hard";
        shuffleSpeed = 0.09f;
        levelShuffleSteps = 12;
        shuffleMessage = "Level Hard: Sedang memutar cup...";
        break;
    case 5:
        levelName = "Impossible";
        shuffleSpeed = 0.14f;
        levelShuffleSteps = 16;
        shuffleMessage = "Level Impossible: Sedang memutar cup...";
        break;
    }

    levelSelected = true;
    startRound();
}

void startNewShuffle() {
    activeCup1 = rand() % 3;
    activeCup2 = rand() % 3;
    while (activeCup1 == activeCup2) {
        activeCup2 = rand() % 3;
    }

    for (int i = 0; i < 3; i++) {
        startX[i] = cupX[i];
        targetX[i] = cupX[i];
    }

    float tempX = targetX[activeCup1];
    targetX[activeCup1] = targetX[activeCup2];
    targetX[activeCup2] = tempX;

    animProgress = 0.0f;
}

void timer(int value) {
    if (gameState == STATE_GOOD_GUESS) {
        stateTimer++;
        if (stateTimer > 90) {
            resetToInitialState("Tekan 'Enter' untuk mulai, 'PgUp/PgDn' Zoom, 'WASD' Rotasi.");
        }
    }
    else if (gameState == STATE_PREVIEW) {
        stateTimer++;
        if (stateTimer > 120) {
            gameState = STATE_SHUFFLING;
            shuffleStepCount = levelShuffleSteps;
            message = shuffleMessage;
            startNewShuffle();
        }
    }
    else if (gameState == STATE_SHUFFLING) {
        animProgress += shuffleSpeed;
        if (animProgress >= 1.0f) {
            animProgress = 1.0f;
            for (int i = 0; i < 3; i++) {
                cupX[i] = targetX[i];
            }

            shuffleStepCount--;
            if (shuffleStepCount > 0) {
                startNewShuffle();
            }
            else {
                gameState = STATE_GUESSING;
                message = "Cup selesai berputar! Gunakan Panah Kiri/Kanan, lalu tekan 'Spasi'.";
            }
        }
        else {
            float t = animProgress;
            cupX[activeCup1] = startX[activeCup1] + (targetX[activeCup1] - startX[activeCup1]) * t;
            cupX[activeCup2] = startX[activeCup2] + (targetX[activeCup2] - startX[activeCup2]) * t;

            float arcHeight = 1.5f;
            cupZ[activeCup1] = sinf(t * 3.14159f) * arcHeight * ((activeCup1 < activeCup2) ? 1.0f : -1.0f);
            cupZ[activeCup2] = sinf(t * 3.14159f) * arcHeight * ((activeCup2 < activeCup1) ? 1.0f : -1.0f);
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void tombol(unsigned char key, int x, int y) {
    if (gameState == STATE_CHOOSING_LEVEL) {
        if (key >= '1' && key <= '5') {
            applyLevelSettings(key - '0');
            glutPostRedisplay();
            return;
        }
    }

    switch (key) {
    case 13: // Enter untuk pilih level (jika belum dipilih) atau mulai ronde baru
        if (gameState == STATE_IDLE || gameState == STATE_ROUND_OVER) {
            if (!levelSelected && lives > 0) {
                gameState = STATE_CHOOSING_LEVEL;
                resetCupsDefault();
                message = "Pilih Level: [1] Baby | [2] Easy | [3] Medium | [4] Hard | [5] Impossible";
            }
            else if (lives > 0) {
                startRound();
            }
        }
        break;

    case ' ': // Spasi untuk menjawab
        if (gameState == STATE_GUESSING) {
            if (arrowIndex == ballCupIndex) {
                gameState = STATE_GOOD_GUESS;
                stateTimer = 0;
                message = "GOOD GUESS!";
            }
            else {
                lives--;
                if (lives > 0) {
                    gameState = STATE_ROUND_OVER;
                    message = "SALAH! Nyawa berkurang 1. Tekan 'Enter' untuk ronde baru.";
                }
                else {
                    lives = 0;
                    gameState = STATE_GAME_OVER;
                    message = "GAME OVER! Nyawa habis. Tekan 'R' untuk reset.";
                }
            }
        }
        break;

    case 'r':
    case 'R': // R untuk Reset ke kondisi awal
        resetToInitialState("Tekan 'Enter' untuk mulai, 'PgUp/PgDn' Zoom, 'WASD' Rotasi.");
        break;

    case 'a':
    case 'A': // Putar scene ke kiri
        rotY -= 5.0f;
        break;

    case 'd':
    case 'D': // Putar scene ke kanan
        rotY += 5.0f;
        break;

    case 'w':
    case 'W': // Putar scene ke atas
        rotX -= 5.0f;
        if (rotX < -45.0f) rotX = -45.0f;
        break;

    case 's':
    case 'S': // Putar scene ke bawah
        rotX += 5.0f;
        if (rotX > 45.0f) rotX = 45.0f;
        break;

    case 27: // Tombol ESC untuk keluar
        exit(0);
        break;
    }
    glutPostRedisplay();
}

void specialKey(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_PAGE_UP:
        zoomFactor += 0.2f;
        if (zoomFactor > 2.0f) zoomFactor = 2.0f;
        break;

    case GLUT_KEY_PAGE_DOWN:
        zoomFactor -= 0.2f;
        if (zoomFactor < 0.4f) zoomFactor = 0.4f;
        break;

    case GLUT_KEY_LEFT:
    case GLUT_KEY_RIGHT:
        if (gameState == STATE_GUESSING) {
            int order[3] = { 0, 1, 2 };
            for (int i = 0; i < 2; i++) {
                for (int j = i + 1; j < 3; j++) {
                    if (cupX[order[i]] > cupX[order[j]]) {
                        int tmp = order[i];
                        order[i] = order[j];
                        order[j] = tmp;
                    }
                }
            }

            int pos = 0;
            for (int i = 0; i < 3; i++) {
                if (order[i] == arrowIndex) {
                    pos = i;
                    break;
                }
            }

            if (key == GLUT_KEY_LEFT) {
                pos = (pos > 0) ? pos - 1 : 2;
            }
            else {
                pos = (pos < 2) ? pos + 1 : 0;
            }
            arrowIndex = order[pos];
        }
        break;
    }
    glutPostRedisplay();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float ratio = (float)w / h;
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, ratio, 1.0f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char* argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Game Tebak Bola 3D");

    glClearColor(0.12f, 0.12f, 0.18f, 1.0f);
    srand((unsigned int)time(NULL));

    glutDisplayFunc(tampil);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(tombol);
    glutSpecialFunc(specialKey);
    glutTimerFunc(0, timer, 0);

    glutMainLoop();
    return 0;
}