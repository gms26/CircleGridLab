#include "MyCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for the coding challenge
    MyCanvas* canvas = new MyCanvas();
    canvas->create(600, 600, "Problem 1 - Circle on 20x20 Grid (Drag mouse to draw, C to clear)");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
