/*
 * Chair Roulette - Computer Graphics project
 * Names / registration numbers: <Name 1> - <Reg no.>, <Name 2> - <Reg no.>
 * TA: <TA name>
 *
 * game.cpp - Person B: logic, input and UI (tasks B1 - B9)
 * Uses Person A's drawing code: graphics.cpp, graphics.h, common.h
 * Build: g++ graphics.cpp game.cpp -o chair_roulette -lglut -lGLU -lGL
 *
 * Controls: W A S D or arrows = move, SPACE = sit, ESC = quit
 *
 * Music: music.wav must be in the project folder (next to the .cbp file).
 * Code::Blocks: Project -> Build options -> Linker settings -> add "winmm",
 *              and Project -> Properties -> Build targets -> Execution working dir = "."
 *
 * Scoring: sit on a chair = +100, sit on the rigged chair = +50, no chair = out.
 */

#ifdef _WIN32
#include <windows.h>        // PlaySound (must come before glut.h)
#endif
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "graphics.h"

// ---------------- window (like lab 5) ----------------
int phyWidth = 800, phyHeight = 700;    // physical size in pixels
int logWidth = 100, logHeight = 100;    // logical size for 2D text and buttons
int mouseX = 0, mouseY = 0;             // logical mouse position

// ---------------- game data ----------------
State gameState = MENU;

const int NUM_ACTORS = 4;               // actors[0] = player, 1..3 = bots
Actor actors[NUM_ACTORS];
Chair chairs[NUM_ACTORS];
int numChairs = 0;

int score = 0;
int roundNum = 1;
float gameClock = 90;                   // B5: 90 s overall clock
float musicTimer = 0;                   // B5: 4 - 8 s random music phase
float scrambleTimer = 0;                // B5: 3 s scramble
float resultTimer = 0;                  // pause to show the round result
float beatTimer = 0;
int beat = 0;                           // passed to drawFloor
char statusText[80] = "";
int gameOverReason = 0;                 // 1 = win, 2 = out, 3 = time up

// ---------------- player movement (B3) ----------------
bool keyUp = false, keyDown = false, keyLeft = false, keyRight = false;
float playerSpeed = 6;                  // units per second

// ---------------- bots (B6) ----------------
float botAngle[NUM_ACTORS];             // where each bot is on the walking ring
float botSpeed[NUM_ACTORS];             // a bit different for each bot
float botDelay[NUM_ACTORS];             // reaction time when the music stops
float walkRadius = 7;                   // bots walk close around the chairs

// ---------------- no waiting by a chair during the music ----------------
float campTimer = 0;                    // how long the player has stayed near a chair
float campLimit = 2.0;                  // seconds allowed near a chair before you're out
float campRadius = 2.0;                 // "near a chair" distance

// ---------------- buttons (like the lab 5 buttons) ----------------
float btnW = 30, btnH = 8;              // button size in logical units
float btn1X = 50, btn1Y = 52;           // Start / Play Again
float btn2X = 50, btn2Y = 39;           // Exit


// =====================================================================
// MUSIC (Windows PlaySound, plays music.wav in a loop)
// =====================================================================
void startMusic()
{
#ifdef _WIN32
    PlaySound(TEXT("music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
#endif
}

void stopMusic()
{
#ifdef _WIN32
    PlaySound(NULL, NULL, 0);
#endif
}


// =====================================================================
// 2D HELPERS: text and buttons on top of the 3D scene
// =====================================================================
void printSome(const char *str, float x, float y)
{
    glRasterPos2f(x, y);
    for (int i = 0; i < (int)strlen(str); i++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, str[i]);
}

void begin2D()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();                         // save the 3D lens
    glLoadIdentity();
    gluOrtho2D(0, logWidth, 0, logHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void end2D()
{
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();                          // 3D lens back
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// is the mouse inside the button centered at (cx, cy)? (lab 5 hit test)
bool mouseInside(float cx, float cy)
{
    return mouseX >= cx - btnW / 2 && mouseX <= cx + btnW / 2 &&
           mouseY >= cy - btnH / 2 && mouseY <= cy + btnH / 2;
}

void drawButton(float cx, float cy, const char *label, float textX)
{
    if (mouseInside(cx, cy))
        glColor3f(1.0, 0.4, 0.7);           // hover color
    else
        glColor3f(0.4, 0.2, 0.6);

    glBegin(GL_POLYGON);
    glVertex2f(cx - btnW / 2, cy - btnH / 2);
    glVertex2f(cx + btnW / 2, cy - btnH / 2);
    glVertex2f(cx + btnW / 2, cy + btnH / 2);
    glVertex2f(cx - btnW / 2, cy + btnH / 2);
    glEnd();

    glColor3f(1, 1, 1);
    printSome(label, textX, cy - 1);
}


// =====================================================================
// B2: MAIN MENU
// =====================================================================
void drawMenu()
{
    begin2D();

    // small dark panel in the middle of the screen
    glColor3f(0.1, 0.05, 0.2);
    glBegin(GL_POLYGON);
    glVertex2f(30, 29);
    glVertex2f(70, 29);
    glVertex2f(70, 71);
    glVertex2f(30, 71);
    glEnd();

    glColor3f(1.0, 0.9, 0.2);
    printSome("CHAIR ROULETTE", 41, 63);

    drawButton(btn1X, btn1Y, "Start Game", 43);
    drawButton(btn2X, btn2Y, "Exit", 47);

    end2D();
}


// =====================================================================
// B4: HUD
// =====================================================================
void drawHUD()
{
    char text[80];
    begin2D();

    glColor3f(1, 1, 1);
    sprintf(text, "Time: %d", (int)ceil(gameClock));
    printSome(text, 2, 95);
    sprintf(text, "Score: %d", score);
    printSome(text, 2, 91);
    sprintf(text, "Round: %d", roundNum);
    printSome(text, 2, 87);

    // status line at the bottom (not on the game over screen)
    if (gameState != GAME_OVER) {
        glColor3f(1.0, 0.9, 0.2);
        printSome(statusText, 25, 6);
    }

    // warning while the player waits next to a chair during the music
    if (gameState == MUSIC && campTimer > 0) {
        glColor3f(1.0, 0.3, 0.3);
        sprintf(text, "Keep moving!  %.1f", campLimit - campTimer);
        printSome(text, 41, 90);
    }

    // big countdown during the scramble
    if (gameState == SCRAMBLE) {
        glColor3f(1.0, 0.3, 0.3);
        sprintf(text, "GRAB A CHAIR!  %.1f", scrambleTimer);
        printSome(text, 38, 90);
    }

    end2D();
}


// =====================================================================
// B9: GAME OVER SCREEN
// =====================================================================
void drawGameOver()
{
    char text[80];
    begin2D();

    // dark panel
    glColor3f(0.1, 0.05, 0.2);
    glBegin(GL_POLYGON);
    glVertex2f(25, 29);
    glVertex2f(75, 29);
    glVertex2f(75, 80);
    glVertex2f(25, 80);
    glEnd();

    glColor3f(1.0, 0.9, 0.2);
    if (gameOverReason == 1) printSome("YOU WIN! Last one standing!", 35, 74);
    if (gameOverReason == 2) printSome("YOU'RE OUT!", 44, 74);
    if (gameOverReason == 3) printSome("TIME UP!", 46, 74);

    glColor3f(1, 1, 1);
    sprintf(text, "Final score: %d", score);
    printSome(text, 42, 67);
    sprintf(text, "Rounds played: %d", roundNum);
    printSome(text, 41, 61);

    drawButton(btn1X, btn1Y, "Play Again", 43);
    drawButton(btn2X, btn2Y, "Exit", 47);

    end2D();
}


// =====================================================================
// B1: ROUNDS AND RESTART
// =====================================================================
int countAlive()
{
    int n = 0;
    for (int i = 0; i < NUM_ACTORS; i++)
        if (actors[i].alive) n++;
    return n;
}

// chairs on a ring of radius 6 at angles i * 360 / n, one chair secretly rigged (B8)
// the whole ring is turned by a random angle each round, so the chairs move
void placeChairs()
{
    float offset = rand() % 360;
    for (int i = 0; i < numChairs; i++) {
        float rad = (offset + i * 360.0 / numChairs) * 3.14159 / 180.0;
        chairs[i].x = 6 * sin(rad);
        chairs[i].z = 6 * cos(rad);
        chairs[i].taken = false;
        chairs[i].owner = -1;
        chairs[i].rigged = false;
    }
    chairs[rand() % numChairs].rigged = true;
}

void setupRound()
{
    numChairs = countAlive() - 1;           // B7: one chair fewer than players
    placeChairs();

    for (int i = 0; i < NUM_ACTORS; i++) {
        actors[i].chair = -1;
        if (i > 0) {
            botAngle[i] = atan2(actors[i].x, actors[i].z) * 180 / 3.14159;
            botSpeed[i] = 4.5 + (rand() % 100) / 100.0 * 1.5;   // 4.5 to 6 (player is 6)
            botDelay[i] = 0.1 + (rand() % 30) / 100.0;          // 0.1 to 0.4 s
        }
    }

    musicTimer = 4 + rand() % 5;            // 4 to 8 seconds
    campTimer = 0;
    gameState = MUSIC;
    startMusic();
    strcpy(statusText, "Music! Walk around the chairs...");
}

void startGame()
{
    score = 0;
    roundNum = 1;
    gameClock = 90;
    beat = 0;

    float colors[NUM_ACTORS][3] = {
        {1.0, 0.2, 0.2},    // player: red
        {0.2, 0.4, 1.0},    // bot: blue
        {0.2, 0.9, 0.3},    // bot: green
        {1.0, 0.6, 0.1}     // bot: orange
    };

    for (int i = 0; i < NUM_ACTORS; i++) {
        float rad = i * 90 * 3.14159 / 180.0;     // spread around the ring
        actors[i].x = walkRadius * sin(rad);
        actors[i].z = walkRadius * cos(rad);
        actors[i].facing = 0;
        actors[i].r = colors[i][0];
        actors[i].g = colors[i][1];
        actors[i].b = colors[i][2];
        actors[i].alive = true;
        actors[i].chair = -1;
    }

    keyUp = keyDown = keyLeft = keyRight = false;
    setupRound();
}


// =====================================================================
// B7 + B8: SITTING, ELIMINATION, SCORING
// =====================================================================
void claimChair(int a, int c)
{
    if (chairs[c].taken) return;            // first claim wins

    chairs[c].taken = true;
    chairs[c].owner = a;
    actors[a].chair = c;
    actors[a].x = chairs[c].x;              // snap onto the chair
    actors[a].z = chairs[c].z;

    if (chairs[c].rigged) {
        startRiggedEffect(chairs[c].x, chairs[c].z);   // confetti for anyone
    }

    // B8: scoring (only the player has a score)
    if (a == 0) {
        if (chairs[c].rigged) {
            score += 50;
            strcpy(statusText, "RIGGED CHAIR! Only +50");
        } else {
            score += 100;
            strcpy(statusText, "Seated! +100");
        }
    }
}

bool allChairsTaken()
{
    for (int i = 0; i < numChairs; i++)
        if (!chairs[i].taken) return false;
    return true;
}

void endRound()
{
    for (int i = 0; i < NUM_ACTORS; i++) {
        if (actors[i].alive && actors[i].chair == -1) {
            actors[i].alive = false;
            startOutAnimation(actors[i].x, actors[i].z, actors[i].facing,
                              actors[i].r, actors[i].g, actors[i].b);
        }
    }

    if (!actors[0].alive)
        strcpy(statusText, "No chair for you... you're out!");

    gameState = ROUND_RESULT;
    resultTimer = 2.5;
}

// SPACE: sit on the nearest free chair if it is close enough
void trySit()
{
    if (gameState != SCRAMBLE) return;
    if (!actors[0].alive || actors[0].chair != -1) return;

    int best = -1;
    float bestDist = 1.5;                   // must be within this radius
    for (int i = 0; i < numChairs; i++) {
        if (chairs[i].taken) continue;
        float dx = chairs[i].x - actors[0].x;
        float dz = chairs[i].z - actors[0].z;
        float d = sqrt(dx * dx + dz * dz);
        if (d < bestDist) { bestDist = d; best = i; }
    }
    if (best != -1) claimChair(0, best);
}


// =====================================================================
// B3 + B6: MOVEMENT
// =====================================================================
// move actor a toward (tx, tz); returns the distance left
float moveToward(int a, float tx, float tz, float speed, float dt)
{
    float dx = tx - actors[a].x;
    float dz = tz - actors[a].z;
    float dist = sqrt(dx * dx + dz * dz);
    if (dist < 0.01) return dist;

    float step = speed * dt;
    if (step > dist) step = dist;
    actors[a].x += dx / dist * step;
    actors[a].z += dz / dist * step;
    actors[a].facing = atan2(dx, dz) * 180 / 3.14159;
    return dist - step;
}

void movePlayer(float dt)
{
    if (!actors[0].alive || actors[0].chair != -1) return;

    // camera looks from +z, so "up" on the screen is -z
    float dx = 0, dz = 0;
    if (keyUp)    dz -= 1;
    if (keyDown)  dz += 1;
    if (keyLeft)  dx -= 1;
    if (keyRight) dx += 1;
    if (dx == 0 && dz == 0) return;

    float len = sqrt(dx * dx + dz * dz);    // same speed diagonally
    actors[0].x += dx / len * playerSpeed * dt;
    actors[0].z += dz / len * playerSpeed * dt;
    actors[0].facing = atan2(dx, dz) * 180 / 3.14159;

    // stay inside the 20 x 20 arena
    if (actors[0].x > 9.5)  actors[0].x = 9.5;
    if (actors[0].x < -9.5) actors[0].x = -9.5;
    if (actors[0].z > 9.5)  actors[0].z = 9.5;
    if (actors[0].z < -9.5) actors[0].z = -9.5;

    // the player can walk anywhere in the arena;
    // waiting next to a chair during the music is handled by checkCamping()
}

// MUSIC: bots walk around the ring
void moveBotsMusic(float dt)
{
    for (int i = 1; i < NUM_ACTORS; i++) {
        if (!actors[i].alive) continue;
        botAngle[i] += 40 * dt;             // degrees per second
        float rad = botAngle[i] * 3.14159 / 180.0;
        moveToward(i, walkRadius * sin(rad), walkRadius * cos(rad), botSpeed[i], dt);
    }
}

// SCRAMBLE: bots run to the nearest free chair
void moveBotsScramble(float dt)
{
    for (int i = 1; i < NUM_ACTORS; i++) {
        if (!actors[i].alive || actors[i].chair != -1) continue;

        if (botDelay[i] > 0) {              // still reacting
            botDelay[i] -= dt;
            continue;
        }

        int best = -1;
        float bestDist = 1000;
        for (int c = 0; c < numChairs; c++) {
            if (chairs[c].taken) continue;
            float dx = chairs[c].x - actors[i].x;
            float dz = chairs[c].z - actors[i].z;
            float d = sqrt(dx * dx + dz * dz);
            if (d < bestDist) { bestDist = d; best = c; }
        }
        if (best == -1) continue;

        float left = moveToward(i, chairs[best].x, chairs[best].z, botSpeed[i], dt);
        if (left < 0.3) claimChair(i, best);
    }
}


// =====================================================================
// NO WAITING BY A CHAIR: during the music, staying near a chair
// starts a timer; if it runs out, the player is out
// =====================================================================
void checkCamping(float dt)
{
    if (!actors[0].alive) return;

    bool nearChair = false;
    for (int c = 0; c < numChairs; c++) {
        float dx = chairs[c].x - actors[0].x;
        float dz = chairs[c].z - actors[0].z;
        if (sqrt(dx * dx + dz * dz) < campRadius) nearChair = true;
    }

    if (!nearChair) {
        campTimer = 0;                      // moved away: timer resets
        return;
    }

    campTimer += dt;
    if (campTimer >= campLimit) {
        actors[0].alive = false;
        startOutAnimation(actors[0].x, actors[0].z, actors[0].facing,
                          actors[0].r, actors[0].g, actors[0].b);
        stopMusic();
        strcpy(statusText, "You waited by a chair... you're out!");
        gameState = ROUND_RESULT;           // then GAME_OVER, since the player is out
        resultTimer = 2.5;
    }
}


// =====================================================================
// B1 + B5: UPDATE (called every timer tick)
// =====================================================================
void updateGame(float dt)
{
    // the floor keeps the beat on the menu and during the music
    if (gameState == MENU || gameState == MUSIC) {
        beatTimer += dt;
        if (beatTimer >= 0.5) { beat++; beatTimer = 0; }
    }

    if (gameState == MENU || gameState == GAME_OVER) return;

    // B5: overall clock
    gameClock -= dt;
    if (gameClock <= 0) {
        gameClock = 0;
        gameOverReason = 3;
        gameState = GAME_OVER;
        stopMusic();
        return;
    }

    if (gameState == MUSIC) {
        movePlayer(dt);
        checkCamping(dt);
        if (gameState != MUSIC) return;     // player was caught waiting
        moveBotsMusic(dt);
        musicTimer -= dt;
        if (musicTimer <= 0) {
            gameState = SCRAMBLE;
            scrambleTimer = 3;
            stopMusic();                    // the music stops!
            strcpy(statusText, "The music stopped! Press SPACE near a free chair!");
        }
    }
    else if (gameState == SCRAMBLE) {
        movePlayer(dt);
        moveBotsScramble(dt);
        scrambleTimer -= dt;
        if (scrambleTimer <= 0 || allChairsTaken()) {
            if (scrambleTimer < 0) scrambleTimer = 0;
            endRound();
        }
    }
    else if (gameState == ROUND_RESULT) {
        resultTimer -= dt;
        if (resultTimer <= 0) {
            if (!actors[0].alive) {
                gameOverReason = 2;
                gameState = GAME_OVER;
            } else if (countAlive() == 1) {
                gameOverReason = 1;
                gameState = GAME_OVER;
            } else {
                roundNum++;
                setupRound();
            }
        }
    }
}


// =====================================================================
// INPUT (B2, B3)
// =====================================================================
void handleKeys(unsigned char key, int x, int y)
{
    switch (key) {
    case 'w': case 'W': keyUp = true; break;
    case 's': case 'S': keyDown = true; break;
    case 'a': case 'A': keyLeft = true; break;
    case 'd': case 'D': keyRight = true; break;
    case ' ': trySit(); break;
    case 27: stopMusic(); exit(0);          // ESC
    }
}

void handleKeysUp(unsigned char key, int x, int y)
{
    switch (key) {
    case 'w': case 'W': keyUp = false; break;
    case 's': case 'S': keyDown = false; break;
    case 'a': case 'A': keyLeft = false; break;
    case 'd': case 'D': keyRight = false; break;
    }
}

void handleSpecial(int key, int x, int y)
{
    if (key == GLUT_KEY_UP)    keyUp = true;
    if (key == GLUT_KEY_DOWN)  keyDown = true;
    if (key == GLUT_KEY_LEFT)  keyLeft = true;
    if (key == GLUT_KEY_RIGHT) keyRight = true;
}

void handleSpecialUp(int key, int x, int y)
{
    if (key == GLUT_KEY_UP)    keyUp = false;
    if (key == GLUT_KEY_DOWN)  keyDown = false;
    if (key == GLUT_KEY_LEFT)  keyLeft = false;
    if (key == GLUT_KEY_RIGHT) keyRight = false;
}

// physical pixels -> logical units, y flipped (lab 5)
void toLogical(int x, int y)
{
    mouseX = 0.5 + 1.0 * x * logWidth / phyWidth;
    mouseY = 0.5 + 1.0 * (phyHeight - y) * logHeight / phyHeight;
}

void handleMouse(int btn, int btnState, int x, int y)
{
    if (btn == GLUT_LEFT_BUTTON && btnState == GLUT_DOWN) {
        toLogical(x, y);
        if (gameState == MENU || gameState == GAME_OVER) {
            if (mouseInside(btn1X, btn1Y)) startGame();     // Start / Play Again
            if (mouseInside(btn2X, btn2Y)) { stopMusic(); exit(0); }   // Exit
        }
    }
    glutPostRedisplay();
}

void passiveMouse(int x, int y)            // hover colors on the buttons
{
    toLogical(x, y);
}


// =====================================================================
// DRAWING
// =====================================================================
void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (gameState == MENU) {
        setupCamera(0, 0);
        drawFloor(beat);
        drawMenu();
        glutSwapBuffers();
        return;
    }

    setupCamera(actors[0].x, actors[0].z);
    drawFloor(beat);

    for (int i = 0; i < numChairs; i++)
        drawChair(chairs[i]);

    for (int i = 0; i < NUM_ACTORS; i++) {
        if (!actors[i].alive) continue;
        float y = 0;
        if (actors[i].chair != -1) y = 0.35;        // sitting on the seat
        if (i == 0) y += getLaunchHeight();         // rigged chair launch
        drawCharacter(actors[i].x, actors[i].z, actors[i].facing,
                      actors[i].r, actors[i].g, actors[i].b, y);
    }

    drawEffects();
    drawHUD();
    if (gameState == GAME_OVER) drawGameOver();

    glutSwapBuffers();
}

void gameReshape(int w, int h)
{
    phyWidth = w;                           // keep the mouse conversion right
    phyHeight = (h == 0) ? 1 : h;
    reshape(w, h);                          // Person A's 3D projection
}

void timer(int value)
{
    updateGame(0.016);
    updateEffects();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

int main(int argc, char *argv[])
{
    srand(time(0));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(phyWidth, phyHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Chair Roulette");

    init3D();

    glutDisplayFunc(display);
    glutReshapeFunc(gameReshape);
    glutKeyboardFunc(handleKeys);
    glutKeyboardUpFunc(handleKeysUp);
    glutSpecialFunc(handleSpecial);
    glutSpecialUpFunc(handleSpecialUp);
    glutIgnoreKeyRepeat(1);                 // holding a key = one press, smooth movement
    glutMouseFunc(handleMouse);
    glutPassiveMotionFunc(passiveMouse);
    glutTimerFunc(0, timer, 0);

    glutMainLoop();
    return 0;
}
