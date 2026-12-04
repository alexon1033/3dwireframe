#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <math.h>

#define DEBUG_LINE 1
#define DEBUG_POINT 0

#define PI 3.14159265359
#define CURSOR_WIDTH_SCALE 1.666666667

typedef struct{
	int x;
	int y;
} Point;


void draw_line(Point p1, Point p2, char * frame_buffer, int cols, int rows) {

	int x1, y1, x2, y2;
	
	// Always sets x1 < x2. Draws from left to right always.
	if (p1.x > p2.x) {
		x1 = p2.x;
		x2 = p1.x;
		y1 = p2.y;
		y2 = p1.y;
	} else {
		x1 = p1.x;
		x2 = p2.x;
		y1 = p1.y;
		y2 = p2.y;
	}
	
	if (DEBUG_LINE) {printf("Drawing Line:\nStart at %d, %d\nEnd at %d, %d\n\n", x1, y1, x2, y2);} 
	
	// Total diffs
	int dx = (x2-x1);
	int dy = (y2-y1);

	// y step direction
	int sy = (y2>y1) ? 1 : -1;

	if (DEBUG_POINT) {printf("dx: %d\ndy: %d\nStep y direction: %d\n\n", dx, dy, sy);}

	int slope_offset = 0;

	// Step over x or y? Based on slope.
	if (abs(dy)<abs(dx)) {
		if (DEBUG_POINT) {printf("Stepping over x\n\n");}
		int m = 2*abs(dy);
		for (int x = x1, y = y1; x<=x2; x++, slope_offset += m) {
			if (slope_offset > dx) {
				if (DEBUG_POINT) {printf("slope_offset > dx. Reducing by %d and advancing y\n", 2*dx);}
				slope_offset -= 2*dx;
				y+=sy;
			}
			if (DEBUG_POINT) {printf("slope_offset: %d\n", slope_offset);}
			
			// Check for valid pixel. Only attempt to add to FB if it's within range.
			if ((x >= 0 && x < cols) && (y >= 0 && y < rows)) {
				frame_buffer[cols*y+x] = 1;
				if (DEBUG_POINT) {printf("Pixel Put at %d, %d\n", x, y);}

			} else if (DEBUG_POINT) {
				printf("Dropping pixel outside of screen at %d, %d\n", x, y);
			}
		}
	} else {
		if (DEBUG_POINT) {printf("Stepping over y\n\n");}
		int m = 2*dx;
		for (int y = y1, x = x1; y!=y2; y+=sy) {
			slope_offset += m;
			if (slope_offset > abs(dy)) {
				if (DEBUG_POINT) {printf("slope_offset > dx. Reducing by %d\n and advancing y", 2*dx);}
				slope_offset -= 2*dy;
				x++;
			}
			if (DEBUG_POINT) {printf("slope_offset: %d\n", slope_offset);}

			// Check for valid pixel. Only attempt to add to FB if it's within range.
			if ((x >= 0 && x < cols) && (y >= 0 && y < rows)) {
				frame_buffer[cols*y+x] = 1;
				if (DEBUG_POINT) {printf("Pixel Put at %d, %d\n", x, y);}

			} else if (DEBUG_POINT) {
				printf("Dropping pixel outside of screen at %d, %d\n", x, y);
			}

		}
	}	
}

void render(char * char_buffer, char * frame_buffer, int cols, int rows) {
	if (DEBUG_LINE) {printf("Rendering frame...\n\n");}
	for (int j = 0; j<rows; j++) {
		for (int i = 0; i<cols; i++) {
			if (frame_buffer[cols*j+i] == 1) {
				char_buffer[(cols+1)*j+i] = '#';
			} else {
				char_buffer[(cols+1)*j+i] = ' ';
			}
		}
		// add newlines for printf
		char_buffer[(cols+1)*j + cols] = '\n';
	}

	fwrite(char_buffer, 1, (cols+1)*rows, stdout);
}

Point point_on_origin_circle(double radius, double angle, int cols, int rows) {
	Point p;
	
	p.x = cols/2 + CURSOR_WIDTH_SCALE * radius * cos(angle);
	p.y = rows/2 + radius * sin(angle);
	
	return p;
}



int main() {

	struct winsize w;
    	ioctl(0, TIOCGWINSZ, &w);
	
	int rows = w.ws_row;
	int cols = w.ws_col;

	if (DEBUG_LINE) {printf("Screen size: %d cols, %d rows\n\n", cols, rows);}

	char *frame_buffer = calloc(sizeof(char), cols*rows);
	char *char_buffer = calloc(sizeof(char), (cols+1)*rows);
	
	Point p0 = {0.5*cols, 0.5*rows};

	for (int i=0; i<10; i++) {
		Point p = point_on_origin_circle(rows/4, i*PI/5, cols, rows);
		draw_line(p0, p, frame_buffer, cols, rows);
	}

	render(char_buffer, frame_buffer, cols, rows);

	free(frame_buffer);
	free(char_buffer);

	return 0;
}



	
