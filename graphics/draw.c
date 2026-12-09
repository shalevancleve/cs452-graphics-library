/*
 * Interactive Drawing Program
 * 
 * Controls:
 * Arrow keys - move cursor
 * t - switch to triangle mode
 * l - switch to line mode  
 * d - switch to dot mode
 * + - increase size
 * - - decrease size
 * Enter - place shape
 * Delete/Backspace - clear screen
 * q - quit
 */

#include "graphics.h"
#include <stdlib.h>
#include <time.h>

#define MIN_SIZE 5
#define MAX_SIZE 100

typedef enum {
    MODE_LINE,
    MODE_TRIANGLE,
    MODE_DOT
} DrawMode;

int cursor_x = 240;
int cursor_y = 240;
int shape_size = 20;
DrawMode current_mode = MODE_LINE;

// Random color generator
color_t random_color() {
    return RGB(rand() % 32, rand() % 64, rand() % 32);
}

// Draw cursor to show current position
void draw_cursor(void *img, int x, int y, color_t c) {
    // Draw a crosshair
    draw_line(img, x - 5, y, x + 5, y, c);
    draw_line(img, x, y - 5, x, y + 5, c);
}

// Draw preview of what will be placed
void draw_preview(void *img, int x, int y, DrawMode mode, int size) {
    color_t preview_color = RGB(15, 31, 15); // Green preview
    
    switch(mode) {
        case MODE_LINE:
            draw_line(img, x - size, y, x + size, y, preview_color);
            break;
            
        case MODE_TRIANGLE:
            draw_line(img, x, y - size, x - size, y + size, preview_color);
            draw_line(img, x - size, y + size, x + size, y + size, preview_color);
            draw_line(img, x + size, y + size, x, y - size, preview_color);
            break;
            
        case MODE_DOT:
            // Draw circle approximation
            for (int angle = 0; angle < 360; angle += 30) {
                int dx = (size * 707) / 1000; // cos/sin approximation
                int dy = (size * 707) / 1000;
                if (angle == 0 || angle == 180) dy = 0;
                if (angle == 90 || angle == 270) dx = 0;
                draw_pixel(img, x + dx, y + dy, preview_color);
            }
            // Fill center
            for (int dy = -size/2; dy <= size/2; dy++) {
                for (int dx = -size/2; dx <= size/2; dx++) {
                    if (dx*dx + dy*dy <= (size*size)/4) {
                        draw_pixel(img, x + dx, y + dy, preview_color);
                    }
                }
            }
            break;
    }
}

// Place the actual shape
void place_shape(void *img, int x, int y, DrawMode mode, int size, color_t c) {
    switch(mode) {
        case MODE_LINE:
            draw_line(img, x - size, y, x + size, y, c);
            break;
            
        case MODE_TRIANGLE:
            fill_triangle(img, 
                         x, y - size,
                         x - size, y + size,
                         x + size, y + size,
                         c);
            break;
            
        case MODE_DOT:
            // Draw filled circle
            for (int dy = -size; dy <= size; dy++) {
                for (int dx = -size; dx <= size; dx++) {
                    if (dx*dx + dy*dy <= size*size) {
                        draw_pixel(img, x + dx, y + dy, c);
                    }
                }
            }
            break;
    }
}

int main(int argc, char **argv)
{
    srand(time(NULL));
    
    init_graphics();
    
    void *buf = new_offscreen_buffer();
    void *canvas = new_offscreen_buffer(); // Permanent canvas
    clear_screen(buf);
    clear_screen(canvas);
    
    char key;
    int needs_redraw = 1;
    
    do {
        if (needs_redraw) {
            // Copy canvas to buffer
            for (long i = 0; i < 640 * 480 * 2; i++) {
                ((char*)buf)[i] = ((char*)canvas)[i];
            }
            
            // Draw preview and cursor
            draw_preview(buf, cursor_x, cursor_y, current_mode, shape_size);
            draw_cursor(buf, cursor_x, cursor_y, RGB(31, 31, 31));
            
            blit(buf);
            needs_redraw = 0;
        }
        
        key = getkey();
        
        if (key == 'q')
            break;
        else if (key == 't') {
            current_mode = MODE_TRIANGLE;
            needs_redraw = 1;
        }
        else if (key == 'l') {
            current_mode = MODE_LINE;
            needs_redraw = 1;
        }
        else if (key == 'd') {
            current_mode = MODE_DOT;
            needs_redraw = 1;
        }
        else if (key == '+' || key == '=') {
            if (shape_size < MAX_SIZE) {
                shape_size += 5;
                needs_redraw = 1;
            }
        }
        else if (key == '-' || key == '_') {
            if (shape_size > MIN_SIZE) {
                shape_size -= 5;
                needs_redraw = 1;
            }
        }
        else if (key == '\n' || key == '\r') {
            // Place shape on canvas
            color_t shape_color = random_color();
            place_shape(canvas, cursor_x, cursor_y, current_mode, shape_size, shape_color);
            needs_redraw = 1;
        }
        else if (key == 127 || key == '\b') {
            // Clear screen (Delete/Backspace)
            clear_screen(canvas);
            needs_redraw = 1;
        }
        else if (key == 27) {
            // Escape sequence for arrow keys
            key = getkey();
            if (key == '[') {
                key = getkey();
                if (key == 'A') { // Up arrow
                    cursor_y -= 10;
                    if (cursor_y < 0) cursor_y = 0;
                    needs_redraw = 1;
                }
                else if (key == 'B') { // Down arrow
                    cursor_y += 10;
                    if (cursor_y > 479) cursor_y = 479;
                    needs_redraw = 1;
                }
                else if (key == 'C') { // Right arrow
                    cursor_x += 10;
                    if (cursor_x > 479) cursor_x = 479;
                    needs_redraw = 1;
                }
                else if (key == 'D') { // Left arrow
                    cursor_x -= 10;
                    if (cursor_x < 0) cursor_x = 0;
                    needs_redraw = 1;
                }
            }
        }
        
        sleep_ms(10);
    } while (1);
    
    exit_graphics();
    return 0;
}
