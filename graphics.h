#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "common.h" //in order to call chair and actor


void init3D();
void reshape(int w, int h);    //keeps shapes from stretching when window is resized.


// facing is in degrees around the y axis. facing = 0 means looking toward +z.
// From a movement direction (dx, dz): facing = atan2(dx, dz) * 180 / 3.14159
// y is optional: pass getLaunchHeight() for the player so the rigged launch shows.
void drawCharacter(float x, float z, float facing, float r, float g, float b, float y = 0);
void drawChair(const Chair& c);
void drawFloor(int beat); //beat decides which colours show
void setupCamera(float px, float pz);   // first thing in display(), after glClear

//  camera control ( on Q / E keys)
void rotateCamera(float degrees);

//  effects

void startRiggedEffect(float x, float z);   // B calls this when someone sits on the rigged chair, Starts the red flash,
//the confetti and the
//launch at (x, z).

void startOutAnimation(float x, float z, float facing, float r, float g, float b); // B calls when an actor is out, Starts the shrink-and-spin for an
//eliminated actor.

float getLaunchHeight();                    // extra y for the launched player (0 when not launched)
void updateEffects();                       // call once every timer tick (16 ms), Moves every effect forward one frame.
//called once per timer tick.

void drawEffects();                         // call in display() after drawing the actors

#endif
