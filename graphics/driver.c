// cs452 prog1 driver
#include "graphics.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

#define CURSOR_SIZE 8

// generate random color
color_t random_color()
{
    return RGB(rand() % 32, rand() % 64, rand() % 32);
}

// draw a simple cursor
void draw_cursor(void *img, int x, int y, color_t color)
{
    // vertical line
    for (int i = -CURSOR_SIZE / 2; i <= CURSOR_SIZE / 2; i++)
    {
        if (y + i >= 0 && y + i < screenHeight)
        {
            draw_pixel(img, x, y + i, color);
        }
    }
    // horizontal line
    for (int i = -CURSOR_SIZE / 2; i <= CURSOR_SIZE / 2; i++)
    {
        if (x + i >= 0 && x + i < screenWidth)
        {
            draw_pixel(img, x + i, y, color);
        }
    }
}

int main()
{
    srand(time(NULL));

    init_graphics();

    void *buffer = new_offscreen_buffer();
    if (!buffer)
    {
        printf("Failed to create offscreen buffer\n");
        exit_graphics();
        return 1;
    }

    clear_screen(buffer);
    blit(buffer);

    // initial cursor position
    int cursor_x = screenWidth / 2;
    int cursor_y = screenHeight / 2;

    int line_start_x = -1, line_start_y = -1;
    int triangle_points[3][2];
    int triangle_point_count = 0;

    printf("Drawing Program Started!\n");
    printf("Controls:\n");
    printf("  Arrow Keys: Move cursor\n");
    printf("  1: Draw pixel at cursor\n");
    printf("  2: Start/end line (press twice)\n");
    printf("  3: Add triangle point (press 3 times)\n");
    printf("  c: Clear screen\n");
    printf("  q: Quit\n");
    printf("Screen size: %dx%d\n", screenWidth, screenHeight);

    char key = 0;
    int needs_redraw = 1;

    while (1)
    {
        // Handle input
        key = getkey();

        if (key != 0)
        {
            switch (key)
            {
            case 'q': // quit
                clear_screen(buffer);
                blit(buffer);
                sleep_ms(100);
                exit_graphics();
                printf("Exiting program.\n");
                return 0;

            case 65: // up arrow key -- moves cursor up
                if (cursor_y > 0)
                    cursor_y--;
                needs_redraw = 1;
                break;

            case 66: // down arrow key -- moves cursor down
                if (cursor_y < screenHeight - 1)
                    cursor_y++;
                needs_redraw = 1;
                break;

            case 68: // left arrow key -- moves cursor left
                if (cursor_x > 0)
                    cursor_x--;
                needs_redraw = 1;
                break;

            case 67: // right arrow key -- moves cursor right
                if (cursor_x < screenWidth - 1)
                    cursor_x++;
                needs_redraw = 1;
                break;

            case '1': // single pixel
                draw_pixel(buffer, cursor_x, cursor_y, random_color());
                needs_redraw = 1;
                printf("Drew pixel at (%d, %d)\n", cursor_x, cursor_y);
                break;

            case '2': // line
                if (line_start_x == -1)
                {
                    // first point
                    line_start_x = cursor_x;
                    line_start_y = cursor_y;
                    printf("Line: Start point set at (%d, %d)\n", cursor_x, cursor_y);
                }
                else
                {
                    // second point
                    draw_line(buffer, line_start_x, line_start_y,
                              cursor_x, cursor_y, random_color());
                    line_start_x = -1; // reset for next line
                    needs_redraw = 1;
                    printf("Line: End point at (%d, %d) - line drawn\n", cursor_x, cursor_y);
                }
                break;

            case '3': // triangle
                triangle_points[triangle_point_count][0] = cursor_x;
                triangle_points[triangle_point_count][1] = cursor_y;
                triangle_point_count++;

                printf("Triangle: Point %d at (%d, %d)\n",
                       triangle_point_count, cursor_x, cursor_y);

                if (triangle_point_count == 3)
                {
                    fill_triangle(buffer,
                                  triangle_points[0][0], triangle_points[0][1],
                                  triangle_points[1][0], triangle_points[1][1],
                                  triangle_points[2][0], triangle_points[2][1],
                                  random_color());
                    triangle_point_count = 0;
                    needs_redraw = 1;
                    printf("Triangle: Drawn with 3 points\n");
                }
                break;

            case 'c': // clear screen
                clear_screen(buffer);
                triangle_point_count = 0;
                line_start_x = -1;
                needs_redraw = 1;
                printf("Screen cleared\n");
                break;

            default:
                break;
            }
        }

        if (needs_redraw)
        {
            void *temp_buffer = new_offscreen_buffer();
            if (temp_buffer)
            {
                clear_screen(temp_buffer);
                draw_cursor(temp_buffer, cursor_x, cursor_y, RGB(31, 63, 31));
                color_t cursor_color = RGB(31, 63, 31);
                draw_cursor(buffer, cursor_x, cursor_y, cursor_color);
                blit(buffer);
                needs_redraw = 0;
            }
        }

        sleep_ms(16);
    }

    // should never reach here
    exit_graphics();
    return 0;
}