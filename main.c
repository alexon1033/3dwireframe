#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <math.h>
#include <unistd.h>

// Set to 1 to enable debug messages
#define DEBUG_LINE 0
#define DEBUG_POINT 0

#define PI 3.14159265359
#define CURSOR_WIDTH_SCALE 1.666666667


// Makes a custom type for x,y coords on screen
typedef struct{
	int x;
	int y;
} Screen_Point;

// Makes a custom type for x,y,z coords in 3d space
typedef struct{
	double x;
	double y;
	double z;
} World_Point;

// Takes two screen points and draws the line to the FB
void draw_line(Screen_Point p1, Screen_Point p2, char * frame_buffer, int cols, int rows) {
	// This alogrithm steps across the 'major' axis, x or y depending on which changes more.
	// The algorithm adds pixels to FB for each step on the major axis.
	// Tracks how far the line deviates on the minor axis using gradient m (adjusted to keep things as int and not float for speed)
	// When deviation is too much it increments the minor axis.
	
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
		for (int y = y1, x = x1; sy > 0 ? y <= y2 : y >= y2; y+=sy) {
			slope_offset += m;
			if (slope_offset > abs(dx)) {
				if (DEBUG_POINT) {printf("slope_offset > dx. Reducing by %d\n and advancing y", 2*dx);}
				slope_offset -= 2*abs(dy);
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

// Render function
void render(char * char_buffer, char * frame_buffer, int cols, int rows) {
	// Runs through numerical frame buffer and writes literal whitespace for 0 and # for 1 in char_buffer.
	// Adds newlines at end of each row. 
	// Feeds this string directly to terminal.
	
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

	// Append ANSI escape code "\033[H" to return cursor to home position.
	char_buffer[(cols+1)*rows] = '\033';
	char_buffer[(cols+1)*rows + 1] = '[';
	char_buffer[(cols+1)*rows + 2] = 'H';

	// Send string to terminal
	fwrite(char_buffer, 1, (cols+1)*rows+3, stdout);
	fflush(stdout);
}

// Creates a point at an angle and radius from center of screen.
Screen_Point point_on_origin_circle(double radius, double angle, int cols, int rows) {
	Screen_Point p;
	
	p.x = cols/2 + CURSOR_WIDTH_SCALE * radius * cos(angle);
	p.y = rows/2 + radius * sin(angle);
	
	return p;
}

// Projects 3d point to screen pixel point.
Screen_Point project(World_Point three_point, int cols, int rows) {
	double f = (cols < rows ? cols : rows) * 1.2;

	double cam_z = 5;

	double z = three_point.z + cam_z;
	if (z < 0.1) {z = 0.1;}

	int x = (int)(f * three_point.x / z * CURSOR_WIDTH_SCALE + cols/2);
	int y = (int)(f * three_point.y / z + rows/2);

	Screen_Point two_point = {x, y};

	return two_point;
}

World_Point rotate(World_Point point, double angle) {
	double x = point.x * cos(angle) + point.z * sin(angle);
	double y = point.y;
	double z = point.z * cos(angle) - point.x * sin(angle);

	World_Point rotated_point = {x, y, z};

	return rotated_point;
}

void get_terminal_size(int *cols, int *rows) {
    struct winsize w;
    ioctl(0, TIOCGWINSZ, &w);
    *rows = w.ws_row;
    *cols = w.ws_col;
}


int main() {

	// Get terminal size.
	int cols, rows;
	get_terminal_size(&cols, &rows);

	if (DEBUG_LINE) {printf("Screen size: %d cols, %d rows\n\n", cols, rows);}

	// Allocate memory for buffers.
	char *frame_buffer = calloc(sizeof(char), cols*rows);
	char *char_buffer = calloc(sizeof(char), (cols+1)*rows+3);

	// Define all 8 vertices of a cube
	World_Point vertices[8] = {
		{ 1,  1,  1},  // 0
		{ 1,  1, -1},  // 1
		{ 1, -1,  1},  // 2
		{-1,  1,  1},  // 3
		{-1, -1, -1},  // 4
		{ 1, -1, -1},  // 5
		{-1,  1, -1},  // 6
		{-1, -1,  1}   // 7
	};

	double angle = 0;

	while (1) {

		int prev_cols = cols;
		int prev_rows = rows;
		get_terminal_size(&cols, &rows);

		if (cols != prev_cols || rows != prev_rows) {
			// Reallocate buffers for new size
			free(frame_buffer);
		    	free(char_buffer);
		    	frame_buffer = calloc(sizeof(char), cols*rows);
		    	char_buffer = calloc(sizeof(char), (cols+1)*rows+3);
		    
		    	prev_cols = cols;
		    	prev_rows = rows;
		    
		    	// Clear screen on resize
		    	printf("\033[2J\033[H");
		}


		World_Point rotated_vertices[8];
		for (int i =0; i < 8; i++) {
			rotated_vertices[i] = rotate(vertices[i], angle);
		}

		angle += 2*PI/(5*60);

		// Project all vertices
		Screen_Point projected[8];
		for (int i = 0; i < 8; i++) {
			projected[i] = project(rotated_vertices[i], cols, rows);
		}

		// Draw all 12 edges of the cube
		// Front face (z = 1)
		draw_line(projected[0], projected[2], frame_buffer, cols, rows);
		draw_line(projected[2], projected[7], frame_buffer, cols, rows);
		draw_line(projected[7], projected[3], frame_buffer, cols, rows);
		draw_line(projected[3], projected[0], frame_buffer, cols, rows);

		// Back face (z = -1)
		draw_line(projected[1], projected[5], frame_buffer, cols, rows);
		draw_line(projected[5], projected[4], frame_buffer, cols, rows);
		draw_line(projected[4], projected[6], frame_buffer, cols, rows);
		draw_line(projected[6], projected[1], frame_buffer, cols, rows);

		// Connecting edges
		draw_line(projected[0], projected[1], frame_buffer, cols, rows);
		draw_line(projected[2], projected[5], frame_buffer, cols, rows);
		draw_line(projected[7], projected[4], frame_buffer, cols, rows);
		draw_line(projected[3], projected[6], frame_buffer, cols, rows);

		render(char_buffer, frame_buffer, cols, rows);
		
		memset(frame_buffer, 0, cols * rows);
		memset(char_buffer, 0, (cols+1)*rows+3);

		usleep(16667);
	}


	free(frame_buffer);
	free(char_buffer);

	return 0;
}



	
