#include <GL/glut.h>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>

// PM2.5 data (Average AQI values for Delhi and Mumbai - realistic estimates)
float delhiPM25[] = {153, 98, 76, 89, 145, 178, 156, 134, 167, 289, 412, 368};
float mumbaiPM25[] = {89, 76, 65, 54, 67, 78, 82, 76, 89, 112, 134, 98};

const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char* cities[] = {"Delhi", "Mumbai"};

// Camera and interaction variables
float angleX = 25.0f;
float angleY = 35.0f;
float zoom = -25.0f;
int mouseX = 0, mouseY = 0;
bool isRotating = false;

// Get color based on PM2.5 level (Green -> Yellow -> Orange -> Red)
void getPM25Color(float pm25, float& r, float& g, float& b) {
    if (pm25 <= 50) {  // Good (Green)
        r = 0.0f + (pm25 / 50.0f) * 0.5f;
        g = 0.8f;
        b = 0.0f;
    } else if (pm25 <= 100) {  // Moderate (Yellow)
        float t = (pm25 - 50.0f) / 50.0f;
        r = 0.5f + t * 0.5f;
        g = 0.8f - t * 0.3f;
        b = 0.0f;
    } else if (pm25 <= 200) {  // Unhealthy (Orange)
        float t = (pm25 - 100.0f) / 100.0f;
        r = 1.0f;
        g = 0.5f - t * 0.3f;
        b = 0.0f;
    } else {  // Very Unhealthy (Red)
        float t = fmin((pm25 - 200.0f) / 200.0f, 1.0f);
        r = 1.0f;
        g = 0.2f * (1.0f - t);
        b = 0.0f;
    }
}

// Draw a 3D bar with lighting
void drawBar(float x, float z, float height, float r, float g, float b) {
    float barWidth = 0.4f;

    glPushMatrix();
    glTranslatef(x, height / 2.0f, z);

    // Set material properties for lighting
    GLfloat mat_ambient[] = {r * 0.3f, g * 0.3f, b * 0.3f, 1.0f};
    GLfloat mat_diffuse[] = {r, g, b, 1.0f};
    GLfloat mat_specular[] = {0.6f, 0.6f, 0.6f, 1.0f};
    GLfloat mat_shininess[] = {50.0f};

    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);

    glScalef(barWidth, height, barWidth);
    glutSolidCube(1.0);

    glPopMatrix();
}

// Draw text in 3D space
void drawText(float x, float y, float z, const char* text) {
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 1.0f);
    glRasterPos3f(x, y, z);

    for (const char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }
    glEnable(GL_LIGHTING);
}

// Draw grid and axes
void drawGrid() {
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);

    // Grid lines
    glColor3f(0.3f, 0.3f, 0.3f);
    glBegin(GL_LINES);
    for (int i = 0; i <= 12; i++) {
        glVertex3f(i - 6.0f, 0.0f, -1.5f);
        glVertex3f(i - 6.0f, 0.0f, 1.5f);
    }
    for (int i = -2; i <= 2; i++) {
        glVertex3f(-6.0f, 0.0f, i * 1.5f);
        glVertex3f(6.0f, 0.0f, i * 1.5f);
    }
    glEnd();

    // Axes
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    // X-axis (Red)
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(8.0f, 0.0f, 0.0f);

    // Y-axis (Green)
    glColor3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 10.0f, 0.0f);

    // Z-axis (Blue)
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 4.0f);
    glEnd();

    glEnable(GL_LIGHTING);
}

// Draw legend
void drawLegend() {
    glDisable(GL_LIGHTING);

    float legendData[] = {25, 75, 150, 300};
    const char* legendLabels[] = {"Good (0-50)", "Moderate (51-100)",
                                  "Unhealthy (101-200)", "Very Unhealthy (200+)"};

    for (int i = 0; i < 4; i++) {
        float r, g, b;
        getPM25Color(legendData[i], r, g, b);

        glColor3f(r, g, b);
        glBegin(GL_QUADS);
        glVertex3f(7.0f, 8.0f - i * 1.5f, 0.0f);
        glVertex3f(7.5f, 8.0f - i * 1.5f, 0.0f);
        glVertex3f(7.5f, 7.5f - i * 1.5f, 0.0f);
        glVertex3f(7.0f, 7.5f - i * 1.5f, 0.0f);
        glEnd();

        drawText(7.7f, 7.6f - i * 1.5f, 0.0f, legendLabels[i]);
    }

    glEnable(GL_LIGHTING);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // Camera positioning
    glTranslatef(0.0f, -2.0f, zoom);
    glRotatef(angleX, 1.0f, 0.0f, 0.0f);
    glRotatef(angleY, 0.0f, 1.0f, 0.0f);

    // Draw grid and axes
    drawGrid();

    // Draw bars for each month and city
    float maxPM25 = 450.0f;  // Maximum for scaling
    float heightScale = 10.0f / maxPM25;

    for (int month = 0; month < 12; month++) {
        // Delhi bars
        float delhiHeight = delhiPM25[month] * heightScale;
        float r1, g1, b1;
        getPM25Color(delhiPM25[month], r1, g1, b1);
        drawBar(month - 5.5f, -0.75f, delhiHeight, r1, g1, b1);

        // Mumbai bars
        float mumbaiHeight = mumbaiPM25[month] * heightScale;
        float r2, g2, b2;
        getPM25Color(mumbaiPM25[month], r2, g2, b2);
        drawBar(month - 5.5f, 0.75f, mumbaiHeight, r2, g2, b2);

        // Month labels
        drawText(month - 5.7f, -0.5f, -1.8f, months[month]);
    }

    // City labels
    drawText(-6.5f, -0.5f, -0.75f, cities[0]);
    drawText(-6.5f, -0.5f, 0.75f, cities[1]);

    // Title
    drawText(-3.0f, 11.0f, 0.0f, "PM2.5 Air Pollution - Delhi vs Mumbai (Monthly Average)");

    // Legend
    drawLegend();

    // Y-axis labels
    for (int i = 0; i <= 4; i++) {
        std::stringstream ss;
        ss << (i * 100);
        drawText(-7.0f, i * 2.5f, 0.0f, ss.str().c_str());
    }

    // Instructions
    glDisable(GL_LIGHTING);
    glColor3f(0.8f, 0.8f, 0.8f);
    glRasterPos3f(-6.0f, -2.0f, 2.0f);
    const char* instructions = "Controls: Arrow Keys=Rotate | +/-=Zoom | Mouse Drag=Rotate";
    for (const char* c = instructions; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    }
    glEnable(GL_LIGHTING);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / (float)h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, aspect, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int x, int y) {
    switch(key) {
        case '+': case '=':
            zoom += 1.0f;
            break;
        case '-': case '_':
            zoom -= 1.0f;
            break;
        case 27:  // ESC
            exit(0);
            break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    switch(key) {
        case GLUT_KEY_LEFT:
            angleY -= 5.0f;
            break;
        case GLUT_KEY_RIGHT:
            angleY += 5.0f;
            break;
        case GLUT_KEY_UP:
            angleX -= 5.0f;
            break;
        case GLUT_KEY_DOWN:
            angleX += 5.0f;
            break;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            isRotating = true;
            mouseX = x;
            mouseY = y;
        } else {
            isRotating = false;
        }
    }
}

void motion(int x, int y) {
    if (isRotating) {
        angleY += (x - mouseX) * 0.5f;
        angleX += (y - mouseY) * 0.5f;
        mouseX = x;
        mouseY = y;
        glutPostRedisplay();
    }
}

void initLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    GLfloat light_position[] = {10.0f, 10.0f, 10.0f, 1.0f};
    GLfloat light_ambient[] = {0.3f, 0.3f, 0.3f, 1.0f};
    GLfloat light_diffuse[] = {0.8f, 0.8f, 0.8f, 1.0f};
    GLfloat light_specular[] = {1.0f, 1.0f, 1.0f, 1.0f};

    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    glShadeModel(GL_SMOOTH);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1200, 800);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("3D Air Pollution Visualization - PM2.5 Levels");

    glClearColor(0.05f, 0.05f, 0.15f, 1.0f);
    initLighting();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);

    glutMainLoop();
    return 0;
}
