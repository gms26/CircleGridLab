#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include <array>
#include <utility>
#include <vector>

class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    static constexpr int GRID_SIZE = 20;

    std::array<std::array<bool, GRID_SIZE>, GRID_SIZE> _selected;

    // Best fit circle (grid coordinates)
    bool _hasCircleFit;
    float _fitCircleX;
    float _fitCircleY;
    float _fitCircleRadius;

    // Best fit ellipse (grid coordinates, extra credit)
    bool _hasEllipseFit;
    float _fitEllipseX;
    float _fitEllipseY;
    float _fitEllipseRx;
    float _fitEllipseRy;
    float _fitEllipseAngleRad;

    void getGridGeometry(float& originX, float& originY, float& spacing) const;
    void screenToGrid(int sx, int sy, float& gx, float& gy) const;
    void gridToScreen(float gx, float gy, float& sx, float& sy) const;
    std::vector<std::pair<double, double>> getSelectedPoints() const;
    bool fitBestCircle();
    bool fitBestEllipse();
    void drawGrid();
    void reset();
};

#endif // MyCanvas_h
