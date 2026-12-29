#ifndef SCREEN_H
#define SCREEN_H

# define SCREEN_X 1280
# define SCREEN_Y 720

# define GROUND_HEIGHT 200
# define GROUND_Y (SCREEN_Y - screen_pos_y(GROUND_HEIGHT))

double  screen_pos_x(double value);
double  screen_pos_y(double value);

#endif