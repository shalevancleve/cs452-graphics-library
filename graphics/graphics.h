#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdint.h>

typedef uint16_t color_t;
#define RGB(r,g,b) (((r&0x1F)<<11)|((g&0x3F)<<5)|(b&0x1F))

extern unsigned int screenWidth;
extern unsigned int screenHeight;
extern unsigned int bytesPerPixel;
extern void *fbuffer;

void init_graphics();
void exit_graphics();
char getkey();
void sleep_ms(long ms);
void clear_screen(void *img);
void draw_pixel(void *img, int x, int y, color_t color);
void draw_line(void *img, int x1, int y1, int x2, int y2, color_t c);
void fill_triangle(void *img, int x1, int y1, int x2, int y2, int x3, int y3, color_t c);
void *new_offscreen_buffer();
void blit(void *src);

#endif
