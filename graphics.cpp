#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include "graphics.h"

float camAngle = 0;     // where the camera is around the ring, in degrees
float camDist = 16;     // how far the camera is from the center
float camY = 12;        // how high the camera is, so it looks down on the arena

// rigged chair effect
const int NUM_CONFETTI = 30; //confetti pieces
float cfX[NUM_CONFETTI], cfY[NUM_CONFETTI], cfZ[NUM_CONFETTI];      // position of each confetti
float cfVX[NUM_CONFETTI], cfVY[NUM_CONFETTI], cfVZ[NUM_CONFETTI];   // velocities of each confetti
float cfR[NUM_CONFETTI], cfG[NUM_CONFETTI], cfB[NUM_CONFETTI];      // random colors for each piece
float cfSpin = 0;          // spin angle shared by all pieces
int confettiTimer = 0;     // frames left to show the confetti, if 0 then hidden
int flashTimer = 0;        // frames left for the red chair flash
float gravity = 0.015;     //Taken off the upward speed every frame, so
//things fall back down.


float launchY = 0;         // player's height while launched
float launchV = 0;         // player's vertical speed

// out animation

bool outActive = false; //if out animation is playing now
float outX, outZ, outFacing, outR, outG, outB; //saved position of every eliminated actor
float outScale = 1;        //size of eliminated actor: shrinks from 1 to 0
float outSpin = 0;         // spins while shrinking

// SETUP
void init3D()
{
    glClearColor(0.05, 0.0, 0.15, 0);       // dark purple disco background
    glEnable(GL_DEPTH_TEST); //nearer objects hide farther ones
    glEnable(GL_LIGHTING); //for lighting
    glEnable(GL_LIGHT0); //turns on light number 0
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE); // lets glcolor3f keep working with lighting on. without it everything turns gray.
    glEnable(GL_NORMALIZE);  //keeps color correct after glScalef

    // light colors: low ambient, full diffuse
    GLfloat ambient[] = {0.3, 0.3, 0.3, 1.0};
    GLfloat diffuse[] = {1.0, 1.0, 1.0, 1.0};
    GLfloat specular[] = {1.0, 1.0, 1.0, 1.0};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    // a little shine on everything
    GLfloat white[] = {1.0, 1.0, 1.0, 1.0};
    glMaterialfv(GL_FRONT, GL_SPECULAR, white);
    glMateriali(GL_FRONT, GL_SHININESS, 50);

//Switch to the "lens" matrix and reset it.

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, 1.0, 1.0, 100.0);
//3D lens: 60° field of view, aspect 1, see
//from distance 1 to 100.

    glMatrixMode(GL_MODELVIEW); //switch back to the matrix that moves objects and camera
}

void reshape(int w, int h)
{
    if (h == 0) h = 1; //avoids dividing by zero if the window is squashed flat
    glViewport(0, 0, w, h); //draw in the whole window
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity(); //reset the lens
    gluPerspective(60.0, (float)w / h, 1.0, 100.0); //same lens with the window shape as the aspect so nth stretches
    glMatrixMode(GL_MODELVIEW); //back to object matrix
}


 // CAMERA AND LIGHTING

void setupCamera(float px, float pz)
{
    glLoadIdentity(); //reset the object matrix at the start of every frame

    // these put the camera on a circle around the arena
    float rad = camAngle * 3.14159 / 180.0;
    float camX = camDist * sin(rad);
    float camZ = camDist * cos(rad);

  //Eye at (camX, camY, camZ). It looks at the
//centre, pulled 30% toward the player so the
//player stays in view. Up is the y axis

    gluLookAt(camX, camY, camZ,
              px * 0.3, 0, pz * 0.3,
              0, 1, 0);

    // light position right after gluLookAt, so it stays put when the camera moves
    GLfloat lightPos[] = {0.0, 15.0, 5.0, 1.0};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
}
//this turns the camera

void rotateCamera(float degrees)
{
    camAngle += degrees;
    if (camAngle >= 360) camAngle -= 360;
    if (camAngle < 0) camAngle += 360;
}



// CHARACTER (sphere head, cube body, 2 cube arms, cone hat)

// draws the character standing at the origin, looking toward +z

void drawCharacterShape(float r, float g, float b)
{
    // body
    glColor3f(r, g, b);
    glPushMatrix();
    glTranslatef(0, 0.9, 0);
    glScalef(0.6, 0.8, 0.4);
    glutSolidCube(1.0);
    glPopMatrix();

    // legs
    glColor3f(0.2, 0.2, 0.3);
    glPushMatrix();
    glTranslatef(-0.15, 0.25, 0);
    glScalef(0.2, 0.5, 0.2);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.15, 0.25, 0);
    glScalef(0.2, 0.5, 0.2);
    glutSolidCube(1.0);
    glPopMatrix();

    // arms
    glColor3f(r * 0.7, g * 0.7, b * 0.7);
    glPushMatrix();
    glTranslatef(-0.42, 0.95, 0);
    glScalef(0.18, 0.65, 0.18);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.42, 0.95, 0);
    glScalef(0.18, 0.65, 0.18);
    glutSolidCube(1.0);
    glPopMatrix();

    // head
    glColor3f(1.0, 0.85, 0.7);
    glPushMatrix();
    glTranslatef(0, 1.6, 0);
    glutSolidSphere(0.3, 20, 20);
    glPopMatrix();

    // eyes (on the +z side, so you can see which way it faces)
    glColor3f(0, 0, 0);
    glPushMatrix();
    glTranslatef(-0.1, 1.65, 0.27);
    glutSolidSphere(0.05, 10, 10);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.1, 1.65, 0.27);
    glutSolidSphere(0.05, 10, 10);
    glPopMatrix();

    // party hat: the cone points along +z, so rotate -90 around x to stand it up
    glColor3f(1.0, 1.0, 0.2);
    glPushMatrix();
    glTranslatef(0, 1.82, 0);
    glRotatef(-90, 1, 0, 0);
    glutSolidCone(0.22, 0.5, 20, 20);
    glPopMatrix();
}

// a flat dark circle under the character (simple shadow)
void drawShadow(float x, float z)
{
    glColor3f(0.05, 0.05, 0.05);
    glPushMatrix();
    glTranslatef(x, 0.02, z);
    glScalef(1.0, 0.01, 1.0);
    glutSolidSphere(0.45, 20, 20);
    glPopMatrix();
}

void drawCharacter(float x, float z, float facing, float r, float g, float b, float y)
{
    drawShadow(x, z); //shadow on floor

    glPushMatrix();
    glTranslatef(x, y, z); //move to actor's spot
    glRotatef(facing, 0, 1, 0); //turn around the up axis to face its direction
    drawCharacterShape(r, g, b);
    glPopMatrix();
}


//  CHAIR (cube seat, 4 legs, flattened back)

void drawChair(const Chair& c)
{
    // pick the color
    if (c.rigged && flashTimer > 0 && (flashTimer / 5) % 2 == 0)
        glColor3f(1.0, 0.0, 0.0);              // flashing red
    else if (c.taken)
        glColor3f(0.2, 0.8, 0.3);              // green when taken
    else
        glColor3f(0.6, 0.35, 0.15);            // wood brown when free

    glPushMatrix();
    glTranslatef(c.x, 0, c.z);

    // turn the chair so its front faces away from the ring center
    float angle = atan2(c.x, c.z) * 180.0 / 3.14159;
    glRotatef(angle, 0, 1, 0);

    // seat
    glPushMatrix();
    glTranslatef(0, 0.6, 0);
    glScalef(1.0, 0.15, 1.0);
    glutSolidCube(1.0);
    glPopMatrix();

    // 4 legs
    glPushMatrix();
    glTranslatef(-0.4, 0.3, -0.4);
    glScalef(0.1, 0.6, 0.1);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.4, 0.3, -0.4);
    glScalef(0.1, 0.6, 0.1);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-0.4, 0.3, 0.4);
    glScalef(0.1, 0.6, 0.1);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.4, 0.3, 0.4);
    glScalef(0.1, 0.6, 0.1);
    glutSolidCube(1.0);
    glPopMatrix();

    // back (a flattened cube behind the seat, toward the center)
    glPushMatrix();
    glTranslatef(0, 1.15, -0.45);
    glScalef(1.0, 1.0, 0.1);
    glutSolidCube(1.0);
    glPopMatrix();

    glPopMatrix();
}



//DISCO FLOOR (nested-loop checkerboard, colors change each beat)

void drawFloor(int beat)
{
    // 4 disco colors
    float colors[4][3] = {
        {1.0, 0.2, 0.6},    // pink
        {0.2, 0.8, 1.0},    // cyan
        {1.0, 0.9, 0.2},    // yellow
        {0.5, 0.3, 1.0}     // purple
    };

    float tile = 2.0;       // 10 x 10 tiles cover the 20 x 20 arena

    glNormal3f(0, 1, 0);    // the floor looks straight up
    glBegin(GL_QUADS);
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            float x = -10 + i * tile;
            float z = -10 + j * tile;

            if ((i + j) % 2 == 0) {
                int k = (beat + i + j / 2) % 4;     // color moves with the beat
                glColor3f(colors[k][0], colors[k][1], colors[k][2]);
            } else {
                glColor3f(0.1, 0.1, 0.15);          // dark tile
            }

            glVertex3f(x, 0, z);
            glVertex3f(x, 0, z + tile);
            glVertex3f(x + tile, 0, z + tile);
            glVertex3f(x + tile, 0, z);
        }
    }
    glEnd();
}


//  RIGGED CHAIR EFFECT (red flash + confetti + launch)
// random number between a and b
float randRange(float a, float b)
{
    return a + (b - a) * (rand() % 1000) / 1000.0;
}

void startRiggedEffect(float x, float z)
{
    flashTimer = 60;        // about 1 second at 16 ms per frame
    confettiTimer = 120;    // about 2 seconds

    for (int i = 0; i < NUM_CONFETTI; i++) {
        cfX[i] = x;
        cfY[i] = 1.0;
        cfZ[i] = z;
        cfVX[i] = randRange(-0.12, 0.12);
        cfVY[i] = randRange(0.2, 0.35);
        cfVZ[i] = randRange(-0.12, 0.12);
        cfR[i] = randRange(0.3, 1.0);
        cfG[i] = randRange(0.3, 1.0);
        cfB[i] = randRange(0.3, 1.0);
    }

    // launch the player up
    launchY = 0;
    launchV = 0.3;
}

float getLaunchHeight()
{
    return launchY;
}

void drawConfetti()
{
    if (confettiTimer <= 0) return;

    for (int i = 0; i < NUM_CONFETTI; i++) {
        glColor3f(cfR[i], cfG[i], cfB[i]);
        glPushMatrix();
        glTranslatef(cfX[i], cfY[i], cfZ[i]);
        glRotatef(cfSpin + i * 25, 1, 1, 0);
        glutSolidCube(0.15);
        glPopMatrix();
    }
}


//  (out animation)

void startOutAnimation(float x, float z, float facing, float r, float g, float b)
{
    outActive = true;
    outX = x; outZ = z; outFacing = facing;
    outR = r; outG = g; outB = b;
    outScale = 1;
    outSpin = 0;
}

void drawOutCharacter()
{
    if (!outActive) return;

    glPushMatrix();
    glTranslatef(outX, 0, outZ);
    glRotatef(outFacing + outSpin, 0, 1, 0);   // spin
    glScalef(outScale, outScale, outScale);    // shrink
    drawCharacterShape(outR, outG, outB);
    glPopMatrix();
}


void drawEffects()
{
    drawConfetti();
    drawOutCharacter();
}


// =====================================================================
// called every timer tick: move everything one frame forward
// =====================================================================
void updateEffects()
{
    // flash
    if (flashTimer > 0) flashTimer--;

    // confetti: move, then gravity
    if (confettiTimer > 0) {
        confettiTimer--;
        cfSpin += 10;
        for (int i = 0; i < NUM_CONFETTI; i++) {
            cfX[i] += cfVX[i];
            cfY[i] += cfVY[i];
            cfZ[i] += cfVZ[i];
            cfVY[i] -= gravity;
            if (cfY[i] < 0.05) {            // landed on the floor
                cfY[i] = 0.05;
                cfVX[i] = 0; cfVY[i] = 0; cfVZ[i] = 0;
            }
        }
    }

    // player launch
    if (launchY > 0 || launchV > 0) {
        launchY += launchV;
        launchV -= gravity;
        if (launchY <= 0) { launchY = 0; launchV = 0; }
    }

    // out animation
    if (outActive) {
        outScale -= 0.02;
        outSpin += 15;
        if (outScale <= 0) outActive = false;
    }

}
