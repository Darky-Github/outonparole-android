#ifndef TOUCH_H
#define TOUCH_H

// on-screen controls for phones and tablets (compiled on every platform, used on Android)
//
//   left side:  a floating stick appears under the thumb. walk, jog (about 60%), sprint (pushed to the edge).
//               in a car it steers (left/right) and drives (up) / brakes and reverses (down)
//   right side: drag anywhere that is not a button to look. the FIRE button also looks while it is held,
//               so one thumb can shoot and aim
//   buttons:    FIRE AIM RELOAD JUMP < > CAR CROUCH (on foot), HORN CAM JUMP=handbrake CAR (in a car), MAP PAUSE
//
// the Android back key pauses.

#include "game.h"

// call once per frame before the game reads input. fills in.mx/my (stick) and in.lx/ly (look, radians for
// this frame) and returns the BTN_* bits currently held
uint16_t touch_read(int w, int h, Input *in);

// call at the end of the HUD
void touch_draw(int w, int h);

#endif
