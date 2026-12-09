#define _POSIX_C_SOURCE 199309L //implicit declaration of nanosleep w/out this
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <unistd.h>
#include <time.h>
#include "graphics.h"
#include <linux/fb.h>
#include <termios.h>

/**
* for some reason MAP_ANONYMOUS is not defined without this in the code
* sys/mman.h includes bit/mman.h which defines MAP_ANONYMOUS, 
* but sys/mman.h only makes this inclusion if _SYS_MMAN_H is not defined
* so somehow it must be getting defined elsewhere in this code
*/
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS 0x20
#endif
//hilbert.c uses create_buffer instead of the project specified new_offscreen_buffer to macro just in case
#define create_buffer new_offscreen_buffer

int fd;
void *fbuffer;
struct fb_var_screeninfo vScreenInfo;
struct fb_fix_screeninfo fScreenInfo;
unsigned int screenWidth;
unsigned int screenHeight;
unsigned int bytesPerPixel;
struct termios terminal;

/**
* Initialize graphics: open framebuffer, map memory, configure terminal
*/
void init_graphics()
{
	fd = open("/dev/fb0", O_RDWR);
	
	ioctl(fd, FBIOGET_VSCREENINFO, &vScreenInfo);
	ioctl(fd, FBIOGET_FSCREENINFO, &fScreenInfo);
	screenWidth = vScreenInfo.xres;
	screenHeight = vScreenInfo.yres;
	bytesPerPixel = vScreenInfo.bits_per_pixel / 8;
	
	fbuffer = mmap(NULL, vScreenInfo.yres_virtual * fScreenInfo.line_length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	
	ioctl(STDIN_FILENO, TCGETS, &terminal);
	struct termios newTerminal = terminal;
	newTerminal.c_lflag &= ~ICANON;
	newTerminal.c_lflag &= ~ECHO;
	ioctl(STDIN_FILENO, TCSETS, &newTerminal);
}

/**
* retores terminal settings and clean up graphics resources
*/
void exit_graphics()
{
	ioctl(STDIN_FILENO, TCSETS, &terminal);
	munmap(fbuffer, vScreenInfo.yres_virtual * fScreenInfo.line_length);
	close(fd);
}

/**
* clear graphics bufgfer by setting all bytes to zero
*/
void clear_screen(void *img)
{
	char *buffer = (char *)img;
	size_t totalBytes = fScreenInfo.line_length * vScreenInfo.yres_virtual;
	for (size_t i = 0; i < totalBytes; i++)
	{
		buffer[i] = 0;
	}
}

/**
* non-blocking keyboard input detection -- return char on keypress, or 0 if no keypress
*/
char getkey()
{
	fd_set readfds;
	FD_ZERO(&readfds);
	FD_SET(STDIN_FILENO, &readfds);
	
	struct timeval time;
	time.tv_sec = 0;
	time.tv_usec = 0;
	
	int result = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &time);
	if (result > 0)
	{
		char key;
		read(STDIN_FILENO, &key, 1);
		return key;
	}
	
	return 0;
}

/**
* sleep for argument specified number of milliseconds
*/
void sleep_ms(long ms)
{
	struct timespec time;
	time.tv_sec = ms / 1000;
	time.tv_nsec = (ms % 1000) * 1000000;
	nanosleep(&time, NULL);
}

/**
* allocate a new offscreen buffer using mmap() syscall
*/
void *new_offscreen_buffer()
{
	size_t totalBytes = fScreenInfo.line_length * vScreenInfo.yres_virtual;
	return mmap(NULL, totalBytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
}

/**
* copy offscreen buffer to the framebuffer
*/
void blit(void *src)
{
	char *source = (char *)src;
	char *dest = (char *)fbuffer;
	size_t totalBytes = fScreenInfo.line_length * vScreenInfo.yres_virtual;
	for (size_t i = 0; i < totalBytes; i++)
	{
		dest[i] = source[i];
	}
}

/**
* set pixel at coord (x,y) to color `color` value
*/
void draw_pixel(void *img, int x, int y, color_t color)
{
	char *bytePtr = (char *)img;
	size_t offset = (y * fScreenInfo.line_length) + (x * bytesPerPixel);
	uint16_t *pixelPtr = (uint16_t *)(bytePtr + offset);
	*pixelPtr = color;
}

/**
* draw line between (x1,y1) and (x2, y2) using Bresenham alg.
* Bresenham's algorithm implemntation source: e.wikipedia.org/wiki/Bresenham%27s_line_algorithm#All_cases
* This is the last demonstrated version of the algorithm in the source, which uses integer incremental error to perform all octant line draws
*/
void draw_line(void *img, int x1, int y1, int x2, int y2, color_t c)
{
	int dx = (x2 > x1) ? (x2 - x1) : (x1 - x2);
	int sx = (x1 < x2) ? 1 : -1;
	int dy = (y2 > y1) ? (y1 - y2) : (y2 - y1);
	int sy = (y1 < y2) ? 1 : -1;
	int error = dx + dy;
	
	while (1)
	{
		draw_pixel(img, x1, y1, c);
		int err2 = 2 * error;
		if (err2 >= dy)
		{
			if (x1 == x2)
			{
			break;
			}
			error += dy;
			x1 += sx;
		}
		if (err2 <= dx)
		{
			if (y1 == y2)
			{
				break;
			}
			error += dx;
			y1 += sy;
		}
	}
}


/**
* methods interpolate() and fill_triangle() implementations based on the filled triangles segment of:
* "Computer Graphics from Scratch" by Gabriel Gambetta -- gabrielgambetta.com/computer-graphics-from-scratch/07-filled-triangles.html 
*/

/**
* interpoalte x-coordinates along a line from (x1,y1) to (x2,y2)
* For each y from y1 to y2 (inclusive), calculates the corresponding x coord on the line.
* Stores the results in the xs array and returns the count of points generated
*/
void interpolate(int y1, int x1, int y2, int x2, int *xs, int *count)
{
	if (y1 == y2)
	{
		xs[0] = x1;
		*count = 1;
		return;
	}
	float slope = (float)(x2 - x1)/(y2 - y1);
	float curX = x1;
	
	for(int y = y1; y <= y2; y++)
	{
		xs[y - y1] = (int)curX;
		curX += slope;
	}
	*count = y2 - y1 + 1;
}

/**
* fill triangle defined by three vertices (x1,y1) (x2,y2) and (x3,y3) with the specified color.
* fill the triangle line by line.
* Alg source: gabrielgambetta.com/computer-graphics-from-scratch/07-filled-triangles.html
*/
void fill_triangle(void *img, int x1, int y1, int x2, int y2, int x3, int y3, color_t c)
{
	if (y2 < y1) {int t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t;}
	if (y3 < y1) {int t = x1; x1 = x3; x3 = t; t = y1; y1 = y3; y3 = t;}
	if (y3 < y2) {int t = x2; x2 = x3; x3 = t; t = y2; y2 = y3; y3 = t;}
	
	if (y1 == y2 && y2 == y3) return;
	
	int x01[480], x12[480], x02[480];
	int count01, count12, count02;
	interpolate(y1, x1, y2, x2, x01, &count01);
	interpolate(y2, x2, y3, x3, x12, &count12);
	interpolate(y1, x1, y3, x3, x02, &count02);
	
	int x012[480];
	int count012 = 0;
	for (int i = 0; i < count01; i++) x012[count012++] = x01[i];
	for (int i = 1; i < count12; i++) x012[count012++] = x12[i];
	
	int m = count02 / 2;
	int *x_left, *x_right;
	if (x02[m] < x012[m])
	{
		x_left = x02;
		x_right = x012;
	}
	else
	{
		x_left = x012;
		x_right = x02;
	}
	
	for (int y = y1; y <= y3; y++)
	{
		int idx = y - y1;
		draw_line(img, x_left[idx], y, x_right[idx], y, c);
	}
}
