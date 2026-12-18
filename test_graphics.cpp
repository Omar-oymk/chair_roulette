// test_graphics.cpp - Person A test program (hardcoded positions, no game logic)
// Build: g++ graphics.cpp test_graphics.cpp -o test_graphics -lglut -lGLU -lGL
//
// Keys:
//   R       trigger the rigged chair effect on chair 0
//   O       play the "out" animation on the blue bot
//   T       toggle chair 1 taken / free
//   M       show / hide the music notes
//   Q / E   rotate the camera around the ring
//   ESC     quit

#include <GL/glut.h>
#include <stdlib.h>
#include <math.h>
#include "graphics.h"

const int NUM_CHAIRS = 4;
Chair chairs[NUM_CHAIRS];
Actor actors[3];

int beat = 0;
int frameCount = 0;

void setupTestScene()
{
    // chairs on a ring of radius 6 at angles i * 360 / n
    for (int i = 0; i < NUM_CHAIRS; i++) {
        float rad = i * 360.0 / NUM_CHAIRS * 3.14159 / 180.0;
        chairs[i].x = 6 * sin(rad);
        chairs[i].z = 6 * cos(rad);
        chairs[i].taken = false;
        chairs[i].owner = -1;
        chairs[i].rigged = false;
    }
    chairs[0].rigged = true;

    // player (red) and 2 bots (blue, green)
    actors[0].x = 0;  actors[0].z = 3;  actors[0].facing = 0;
    actors[0].r = 1;  actors[0].g = 0.2; actors[0].b = 0.2;
    actors[1].x = -3; actors[1].z = 0;  actors[1].facing = 90;
    actors[1].r = 0.2; actors[1].g = 0.4; actors[1].b = 1;
    actors[2].x = 3;  actors[2].z = 0;  actors[2].facing = -90;
    actors[2].r = 0.2; actors[2].g = 0.9; actors[2].b = 0.3;
    for (int i = 0; i < 3; i++) actors[i].alive = true;
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    setupCamera(actors[0].x, actors[0].z);

    drawFloor(beat);
    for (int i = 0; i < NUM_CHAIRS; i++)
        drawChair(chairs[i]);

    // player gets the launch height, bots don't
    drawCharacter(actors[0].x, actors[0].z, actors[0].facing,
                  actors[0].r, actors[0].g, actors[0].b, getLaunchHeight());
    for (int i = 1; i < 3; i++)
        if (actors[i].alive)
            drawCharacter(actors[i].x, actors[i].z, actors[i].facing,
                          actors[i].r, actors[i].g, actors[i].b);

    drawEffects();

    glutSwapBuffers();
}

void timer(int value)
{
    frameCount++;
    if (frameCount % 30 == 0) beat++;     // a "beat" about every half second
    updateEffects();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void keyboard(unsigned char key, int x, int y)
{
    switch (key) {
    case 'r': case 'R':
        // put the player on chair 0 (the rigged one) and fire the effect
        actors[0].x = chairs[0].x;
        actors[0].z = chairs[0].z;
        startRiggedEffect(chairs[0].x, chairs[0].z);
        break;
    case 'o': case 'O':
        if (actors[1].alive) {
            actors[1].alive = false;
            startOutAnimation(actors[1].x, actors[1].z, actors[1].facing,
                              actors[1].r, actors[1].g, actors[1].b);
        } else {
            actors[1].alive = true;     // press again to bring it back
        }
        break;
    case 't': case 'T': chairs[1].taken = !chairs[1].taken; break;
    case 'q': case 'Q': rotateCamera(-5); break;
    case 'e': case 'E': rotateCamera(5); break;
    case 27: exit(0);
    }
    glutPostRedisplay();
}

int main(int argc, char *argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(800, 700);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Chair Roulette - graphics test");

    init3D();
    setupTestScene();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, timer, 0);
    glutMainLoop();
    return 0;
}
