// cs452 prog1 driver
#include "graphics.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

#define CURSOR_SIZE 8
#define CURSOR_STEP 10

// generate random color
color_t random_color()
{
    return RGB(rand() % 32, rand() % 64, rand() % 32);
}

int main()
{
    srand(time(NULL));

    init_graphics();

    void *buffer = new_offscreen_buffer();
    if (!buffer)
    {
        exit_graphics();
        return 1;
    }

    clear_screen(buffer);
    blit(buffer);

    // initial cursor position
    int cursor_x = screenWidth / 2;
    int cursor_y = screenHeight / 2;

    // previous cursor position to erase later
    int prev_cursor_x = cursor_x;
    int prev_cursor_y = cursor_y;
    int cursor_visible = 0;

    int line_start_x = -1, line_start_y = -1;
    int triangle_points[3][2];
    int triangle_point_count = 0;

    printf("Drawing Program Started!\n");
    printf("Controls:\n");
    printf("  Arrow Keys: Move cursor (10px steps)\n");
    printf("  1: Draw pixel at cursor\n");
    printf("  2: Start/end line (press twice)\n");
    printf("  3: Add triangle point (press 3 times)\n");
    printf("  c: Clear screen\n");
    printf("  q: Quit\n");
    printf("Screen size: %dx%d\n", screenWidth, screenHeight);
	printf("Press an arrow key to move to the canvas\n");

    char key = 0;

    while (1)
    {
        key = getkey();

        if (key != 0)
        {
            // erase old cursor afterimage
            if (cursor_visible)
            {
                blit(buffer);
                cursor_visible = 0;
            }

            switch (key)
            {
            case 'q': // quit
                clear_screen(buffer);
                blit(buffer);
                sleep_ms(100);
                exit_graphics();
                return 0;

            case 65: // up arrow key
                cursor_y -= CURSOR_STEP;
                if (cursor_y < 0)
                    cursor_y = 0;
                break;

            case 66: // down arrow key
                cursor_y += CURSOR_STEP;
                if (cursor_y >= screenHeight)
                    cursor_y = screenHeight - 1;
                break;

            case 68: // left arrow key
                cursor_x -= CURSOR_STEP;
                if (cursor_x < 0)
                    cursor_x = 0;
                break;

            case 67: // right arrow key
                cursor_x += CURSOR_STEP;
                if (cursor_x >= screenWidth)
                    cursor_x = screenWidth - 1;
                break;

            case '1': // single pixel
                draw_pixel(buffer, cursor_x, cursor_y, random_color());
                blit(buffer); // Update screen
                break;

            case '2': // line
                if (line_start_x == -1)
                {
                    // first point
                    line_start_x = cursor_x;
                    line_start_y = cursor_y;
                }
                else
                {
                    // second point
                    draw_line(buffer, line_start_x, line_start_y,
                              cursor_x, cursor_y, random_color());
                    line_start_x = -1; // reset for next line
                    blit(buffer);
                }
                break;

            case '3': // triangle
                triangle_points[triangle_point_count][0] = cursor_x;
                triangle_points[triangle_point_count][1] = cursor_y;
                triangle_point_count++;

                if (triangle_point_count == 3)
                {
                    fill_triangle(buffer,
                                  triangle_points[0][0], triangle_points[0][1],
                                  triangle_points[1][0], triangle_points[1][1],
                                  triangle_points[2][0], triangle_points[2][1],
                                  random_color());
                    triangle_point_count = 0;
                    blit(buffer);
                }
                break;

            case 'c': // clear screen
                clear_screen(buffer);
                triangle_point_count = 0;
                line_start_x = -1;
                blit(buffer);
                break;

            default:
                break;
            }

            prev_cursor_x = cursor_x;
            prev_cursor_y = cursor_y;
        }

        // draw cursor if arrow key pressed
        if (key == 65 || key == 66 || key == 67 || key == 68)
        {
            // Vertical line
            for (int i = -CURSOR_SIZE / 2; i <= CURSOR_SIZE / 2; i++)
            {
                if (cursor_y + i >= 0 && cursor_y + i < screenHeight)
                {
                    draw_pixel(fbuffer, cursor_x, cursor_y + i, RGB(31, 63, 31));
                }
            }
            // Horizontal line
            for (int i = -CURSOR_SIZE / 2; i <= CURSOR_SIZE / 2; i++)
            {
                if (cursor_x + i >= 0 && cursor_x + i < screenWidth)
                {
                    draw_pixel(fbuffer, cursor_x + i, cursor_y, RGB(31, 63, 31));
                }
            }
            cursor_visible = 1;
        }

        sleep_ms(16);
    }

    exit_graphics();
    return 0;
}

