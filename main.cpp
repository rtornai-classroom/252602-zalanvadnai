
#include <GL/freeglut.h>
#include <cmath>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// --- TEXTÚRA BETÖLTŐ FÜGGVÉNY ---
GLuint loadTexture(const char* filename) {
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    stbi_set_flip_vertically_on_load(true);

    int width, height, channels;
    unsigned char* data = stbi_load(filename, &width, &height, &channels, 0);

    if (data) {
        // Textúra simítási paraméterek (hogy ne legyen pixeles, ha közelről nézed)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Képformátum meghatározása (RGB ha nincs átlátszóság, RGBA ha van)
        GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;

        // Kép áttöltése a RAM-ból a videókártyára (VRAM)
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        // RAM felszabadítása, mert a videókártyán már ott van
        stbi_image_free(data);
        std::cout << "Sikeres textúra betöltés: " << filename << "\n";
    }
    else {
        std::cout << "HIBA: Nem talalom a texturat: " << filename << "\n";
        std::cout << "Ellenorizd, hogy a kep a projekt mappajaban van-e!\n";
    }

    return textureID;
}

// -- KAMERA PARAMÉTEREK --
const float r = 9.0f;            // A henger sugara (8 és 10 között)
float camAngle = 0.0f;           // Forgásszög a Z tengely körül
float camHeight = 0.0f;          // Kamera magassága (Z tengely mentén)

// -- FÉNYFORRÁS PARAMÉTEREK --
float sunAngle = 0.0f;           // A Nap keringési szöge
bool lightEnabled = false;       // Világítás állapota
const float sunRadius = 18.0f;   // 2 * r

// Textúra azonosító (opcionális a pluszponthoz)
GLuint sunTexture;

void init() {
    // Z-buffer (mélységteszt) bekapcsolása a helyes takaráshoz
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Alap háttérszín (sötétszürke)
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);

    // Fényforrás beállításai (sárgás diffúz fény)
    GLfloat diffuseLight[] = { 1.0f, 0.9f, 0.5f, 1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);

    // Alapértelmezett globális ambient fény, hogy ne legyen minden koromsötét
    GLfloat ambientModel[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambientModel);

    // Színanyagok követése
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    glEnable(GL_TEXTURE_2D);

    // Betöltjük a nap textúráját
    sunTexture = loadTexture("sun.jpg");
}

void display() {
    // Képernyő és Z-buffer törlése
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Mátrix visszaállítása
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // -- 1. KAMERA BEÁLLÍTÁSA --
    // Pozíció hengerkoordinátákkal
    float camX = r * cos(camAngle);
    float camY = r * sin(camAngle);
    float camZ = camHeight;

    // gluLookAt(SzemX, SzemY, SzemZ, CélX, CélY, CélZ, FelX, FelY, FelZ)
    // Az UP vektor (0, 0, 1), ahogy a feladat kéri.
    gluLookAt(camX, camY, camZ,
        0.0, 0.0, 0.0,
        0.0, 0.0, 1.0);

    // -- 2. FÉNYFORRÁS ÉS NAP MEGJELENÍTÉSE --
    if (lightEnabled) {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
    }
    else {
        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT0);
    }

    // Nap pozíciójának kiszámítása (Z=0 síkon)
    float sunX = sunRadius * cos(sunAngle);
    float sunY = sunRadius * sin(sunAngle);
    float sunZ = 0.0f;
    GLfloat lightPos[] = { sunX, sunY, sunZ, 1.0f };

    glPushMatrix();
    // Fényforrás pozicionálása
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Ugrás a Nap helyére
    glTranslatef(sunX, sunY, sunZ);

    // A feladat kéri: a gömb anyaga egyezzen meg a fényforráséval (sárgás diffúz)
    GLfloat sunMaterial[] = { 1.0f, 0.9f, 0.5f, 1.0f };
    glColor3fv(sunMaterial); // Mivel a GL_COLOR_MATERIAL be van kapcsolva, ez állítja az anyagot

    // Emisszió beállítása, ha van világítás (ettől fog "világítani" a Nap)
    GLfloat no_emission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    if (lightEnabled) {
        glMaterialfv(GL_FRONT, GL_EMISSION, sunMaterial);
    }

    // --- Textúrázott gömb (Quadric) ---
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sunTexture);

    // Ez a parancs biztosítja, hogy az OpenGL "összekombinálja" (összeszorozza) 
    // az imént beállított anyag színét a letöltött Nap textúrával.
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluSphere(quad, 0.25, 32, 32);
    gluDeleteQuadric(quad);

    glDisable(GL_TEXTURE_2D);
    // -----------------------------------

    // Emisszió kikapcsolása, hogy a sima kockák ne világítsanak a sötétben
    glMaterialfv(GL_FRONT, GL_EMISSION, no_emission);
    glPopMatrix();

    // -- 3. KOCKÁK KIRAJZOLÁSA --
    glColor3f(1.0f, 1.0f, 1.0f); // Fehér szín

    // Középső kocka (Origó)
    glPushMatrix();
    glutSolidCube(1.0);
    glPopMatrix();

    // Felső kocka (Z = 2, így 1 egység marad a Z=0.5 és Z=1.5 között)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 2.0f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Alsó kocka (Z = -2)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -2.0f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Dupla puffer cseréje (animációhoz)
    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float ratio = w * 1.0f / h;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    // Perspektíva beállítása: 55 fokos látószög
    gluPerspective(55.0f, ratio, 0.1f, 100.0f);
    glViewport(0, 0, w, h);
}

void specialKeys(int key, int x, int y) {
    // Jobb-bal nyíl: Z-tengely körüli forgás az r sugarú körön
    if (key == GLUT_KEY_RIGHT) camAngle += 0.1f;
    if (key == GLUT_KEY_LEFT)  camAngle -= 0.1f;

    // Fel-le nyíl: Z-tengely menti mozgás
    if (key == GLUT_KEY_UP)    camHeight += 0.5f;
    if (key == GLUT_KEY_DOWN)  camHeight -= 0.5f;

    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y) {
    // 'L' gombbal kapcsoljuk a világítást
    if (key == 'l' || key == 'L') {
        lightEnabled = !lightEnabled;
        if (lightEnabled) std::cout << "Vilagitas: BE\n";
        else std::cout << "Vilagitas: KI\n";
    }
    // Kilépés ESC gombra
    if (key == 27) exit(0);
}

void idle() {
    // Nap animációja: folyamatosan növeljük a szöget
    sunAngle += 0.001f;
    if (sunAngle > 2 * 3.14159f) {
        sunAngle -= 2 * 3.14159f;
    }
    glutPostRedisplay();
}


int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Beadando3 - Vadnai László Zalán");

    init();

    std::cout << "Irányítás:\n";
    std::cout << "Nyilak (Jobb/Bal): Kamera forgatása a hengerpaláston\n";
    std::cout << "Nyilak (Fel/Le): Kamera mozgatása a Z tengely mentén\n";
    std::cout << "'L' betű: Világítás Ki/Be kapcsolása\n";

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}