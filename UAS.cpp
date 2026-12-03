#include <glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

// Posisi Cup (X dan Z untuk lintasan melingkar)
float cupX[3] = { -3.0f, 0.0f, 3.0f };
float cupZ[3] = { 0.0f, 0.0f, 0.0f };

// Posisi Awal dan Target untuk Animasi Kurva Melingkar
float startX[3] = { -3.0f, 0.0f, 3.0f };
float startZ[3] = { 0.0f, 0.0f, 0.0f };
float targetX[3] = { -3.0f, 0.0f, 3.0f };
float targetZ[3] = { 0.0f, 0.0f, 0.0f };

float cupY = -1.0f;

// Indeks Bola dan Panah Pilihan
int ballCupIndex = 0;
int arrowIndex = 0;

// Variabel Zoom & Rotasi Global (berlaku untuk seluruh objek 3D)
float zoomFactor = 1.0f;
float rotX = 0.0f;
float rotY = 0.0f;

// Status Game, Nyawa, & Level
bool levelSelected = false;
bool choosingLevel = false;
bool isShuffling = false;
bool gameStarted = false;
bool gameOver = false;
bool showingGoodGuess = false;
int winPreviewTimer = 0;
int lives = 3;

int currentLevel = 2; // Default Easy
float shuffleSpeed = 0.04f;
int levelShuffleSteps = 6;
const char* levelName = "-";

bool showInitialPreview = false;
int previewTimer = 0;

const char* message = "Tekan 'Enter' untuk mulai, 'PgUp/PgDn' Zoom, 'WASD' Rotasi.";

// Variabel Animasi Perputaran Melengkung
float animProgress = 1.0f;
int shuffleStepCount = 0;
int activeCup1 = 0;
int activeCup2 = 1;

void resetToInitialState(const char* nextMessage) {
    levelSelected = false;
    choosingLevel = false;
    gameStarted = false;
    gameOver = false;
    showingGoodGuess = false;
    winPreviewTimer = 0;
    isShuffling = false;
    showInitialPreview = false;
    previewTimer = 0;
    lives = 3;

    currentLevel = 2;
    shuffleSpeed = 0.04f;
    levelShuffleSteps = 6;
    levelName = "-";

    animProgress = 1.0f;
    shuffleStepCount = 0;
    activeCup1 = 0;
    activeCup2 = 1;

    ballCupIndex = 0;
    cupX[0] = -3.0f; cupZ[0] = 0.0f;
    cupX[1] = 0.0f;  cupZ[1] = 0.0f;
    cupX[2] = 3.0f;  cupZ[2] = 0.0f;

    arrowIndex = 0;
    zoomFactor = 1.0f;
    rotX = 0.0f;
    rotY = 0.0f;
    message = nextMessage;
}

// Fungsi membuat tulisan sesuai Modul 2.5 (dengan proyeksi 2D HUD)
void write(float x, float y, float z, void* font, const char* string) {
    const char* c;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor3f(1.0f, 1.0f, 1.0f);
    glRasterPos3f(x, y, z);
    for (c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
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
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    float startXPos = 700.0f;
    float yPos = 556.0f;
    float spacing = 28.0f;
    float heartSize = 22.0f;

    for (int i = 0; i < lives; i++) {
        drawHeart2D(startXPos + i * spacing, yPos, heartSize);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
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

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, viewport[2], 0, viewport[3]);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Warna isi poligon panah (Cyan terang)
    glColor3f(0.0f, 0.8f, 1.0f);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 12.0f, cy + 15.0f);
    glVertex2f(cx + 12.0f, cy + 15.0f);
    glVertex2f(cx + 12.0f, cy - 5.0f);
    glVertex2f(cx + 0.0f, cy - 20.0f);
    glVertex2f(cx - 12.0f, cy - 5.0f);
    glEnd();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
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
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluCylinder(quad, 0.6f, 0.4f, 1.5f, 20, 20);

    glPushMatrix();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 0.6f, 20, 20);
    glPopMatrix();

    gluDeleteQuadric(quad);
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
void drawCupAndBall(int index, float x, float y, float z, bool showBall, bool liftCup) {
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

void tampil() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    LV();

    // Transformasi global (Skalasi dan Rotasi) untuk seluruh objek 3D
    glScalef(zoomFactor, zoomFactor, zoomFactor);
    glRotatef(rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    meja();

    for (int i = 0; i < 3; i++) {
        bool showBall = false;
        bool liftCup = false;

        if ((showInitialPreview || gameOver || showingGoodGuess) && i == ballCupIndex) {
            showBall = true;
            liftCup = true;
        }

        drawCupAndBall(i, cupX[i], cupY, cupZ[i], showBall, liftCup);
    }

    if (gameStarted && !isShuffling && !showInitialPreview && !gameOver && !showingGoodGuess) {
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
    gameStarted = true;
    gameOver = false;
    showingGoodGuess = false;
    winPreviewTimer = 0;
    ballCupIndex = rand() % 3;
    arrowIndex = 0;

    cupX[0] = -3.0f; cupZ[0] = 0.0f;
    cupX[1] = 0.0f;  cupZ[1] = 0.0f;
    cupX[2] = 3.0f;  cupZ[2] = 0.0f;

    showInitialPreview = true;
    previewTimer = 0;
    message = "Perhatikan posisi bola di dalam cup...";
}

void applyLevelSettings(int level) {
    currentLevel = level;
    switch (level) {
    case 1: // Baby
        levelName = "Baby";
        shuffleSpeed = 0.02f;
        levelShuffleSteps = 3;
        break;
    case 2: // Easy
        levelName = "Easy";
        shuffleSpeed = 0.04f;
        levelShuffleSteps = 6;
        break;
    case 3: // Medium
        levelName = "Medium";
        shuffleSpeed = 0.065f;
        levelShuffleSteps = 9;
        break;
    case 4: // Hard
        levelName = "Hard";
        shuffleSpeed = 0.09f;
        levelShuffleSteps = 12;
        break;
    case 5: // Impossible
        levelName = "Impossible";
        shuffleSpeed = 0.14f;
        levelShuffleSteps = 16;
        break;
    }

    choosingLevel = false;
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
        startZ[i] = cupZ[i];
        targetX[i] = cupX[i];
        targetZ[i] = cupZ[i];
    }

    float tempX = targetX[activeCup1];
    targetX[activeCup1] = targetX[activeCup2];
    targetX[activeCup2] = tempX;

    animProgress = 0.0f;
    isShuffling = true;
}

void timer(int value) {
    if (showingGoodGuess) {
        winPreviewTimer++;
        if (winPreviewTimer > 90) {
            resetToInitialState("Tekan 'Enter' untuk mulai, 'PgUp/PgDn' Zoom, 'WASD' Rotasi.");
        }
    }
    else if (showInitialPreview) {
        previewTimer++;
        if (previewTimer > 120) {
            showInitialPreview = false;
            isShuffling = true;
            shuffleStepCount = levelShuffleSteps;
            startNewShuffle();

            if (currentLevel == 1) message = "Level Baby: Sedang memutar cup...";
            else if (currentLevel == 2) message = "Level Easy: Sedang memutar cup...";
            else if (currentLevel == 3) message = "Level Medium: Sedang memutar cup...";
            else if (currentLevel == 4) message = "Level Hard: Sedang memutar cup...";
            else message = "Level Impossible: Sedang memutar cup...";
        }
    }
    else if (isShuffling) {
        animProgress += shuffleSpeed;
        if (animProgress >= 1.0f) {
            animProgress = 1.0f;
            for (int i = 0; i < 3; i++) {
                cupX[i] = targetX[i];
                cupZ[i] = targetZ[i];
            }

            shuffleStepCount--;
            if (shuffleStepCount > 0) {
                startNewShuffle();
            }
            else {
                isShuffling = false;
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
    if (showingGoodGuess) {
        glutPostRedisplay();
        return;
    }

    if (choosingLevel) {
        if (key >= '1' && key <= '5') {
            applyLevelSettings(key - '0');
            glutPostRedisplay();
            return;
        }
    }

    switch (key) {
    case 13: // Enter untuk pilih level (jika belum dipilih) atau mulai ronde baru (jika nyawa masih ada)
        if (!gameStarted && !isShuffling && !showInitialPreview && !choosingLevel && lives > 0) {
            if (!levelSelected) {
                choosingLevel = true;
                gameOver = false;
                cupX[0] = -3.0f; cupZ[0] = 0.0f;
                cupX[1] = 0.0f;  cupZ[1] = 0.0f;
                cupX[2] = 3.0f;  cupZ[2] = 0.0f;
                message = "Pilih Level: [1] Baby | [2] Easy | [3] Medium | [4] Hard | [5] Impossible";
            }
            else {
                startRound();
            }
        }
        break;

    case ' ': // Spasi untuk menjawab
        if (gameStarted && !isShuffling && !showInitialPreview && !gameOver) {
            if (arrowIndex == ballCupIndex) {
                showingGoodGuess = true;
                winPreviewTimer = 0;
                gameStarted = false;
                message = "GOOD GUESS!";
            }
            else {
                lives--;
                if (lives > 0) {
                    message = "SALAH! Nyawa berkurang 1. Tekan 'Enter' untuk ronde baru.";
                }
                else {
                    lives = 0;
                    message = "GAME OVER! Nyawa habis. Tekan 'R' untuk reset.";
                }
                gameOver = true;
                gameStarted = false;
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
        if (gameStarted && !isShuffling && !showInitialPreview && !gameOver && !showingGoodGuess) {
            // Urutkan indeks cup berdasarkan posisi X dari kiri ke kanan di layar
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