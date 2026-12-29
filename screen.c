#include "screen.h"

double screen_pos_x(double value)
{
    return (value * (double)SCREEN_X / 1920.0);
}

double screen_pos_y(double value)
{
    return (value * (double)SCREEN_Y / 1080.0);
}