#include "MyCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for the coding challenge
    MyCanvas* canvas = new MyCanvas();
    canvas->create(600, 600, "Problem 2 - Best Fit Circle & Ellipse (Click points, G=Circle, E=Ellipse, C=Reset)");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
