#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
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
    void onMouseMove(int x, int y) override;

private:
    static constexpr int GRID_SIZE = 20;

    bool _isDrawing;
    bool _hasCircle;
    float _centerGridX;
    float _centerGridY;
    float _radiusGrid;
    float _innerRadiusGrid;
    float _outerRadiusGrid;
    bool _hasInnerCircle;
    bool _hasOuterCircle;
    std::vector<std::pair<int, int>> _nearestPoints;

    void getGridGeometry(float& originX, float& originY, float& spacing) const;
    void screenToGrid(int sx, int sy, float& gx, float& gy) const;
    void gridToScreen(float gx, float gy, float& sx, float& sy) const;
    void updateNearestAndBounds();
    void drawGrid();
    void reset();
};

#endif // MyCanvas_h
