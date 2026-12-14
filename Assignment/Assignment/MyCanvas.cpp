#include "MyCanvas.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

MyCanvas::MyCanvas()
: _isDrawing(false)
, _hasCircle(false)
, _centerGridX(0.0f)
, _centerGridY(0.0f)
, _radiusGrid(0.0f)
, _innerRadiusGrid(0.0f)
, _outerRadiusGrid(0.0f)
, _hasInnerCircle(false)
, _hasOuterCircle(false)
{
    std::cout << "Problem 1: Click and drag on the 20x20 grid to draw a circle.\n"
              << "  C   - Clear\n"
              << "  ESC - Exit\n";
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::getGridGeometry(float& originX, float& originY, float& spacing) const
{
    const float minDim = static_cast<float>((_width < _height) ? _width : _height);
    const float margin = (minDim > 120.0f) ? 43.5f : minDim * 0.1f;
    spacing = (minDim - 2.0f * margin) / static_cast<float>(GRID_SIZE - 1);
    if (spacing < 1.0f) {
        spacing = 1.0f;
    }
    const float span = spacing * static_cast<float>(GRID_SIZE - 1);
    originX = (static_cast<float>(_width) - span) * 0.5f;
    originY = (static_cast<float>(_height) - span) * 0.5f;
}

void MyCanvas::screenToGrid(int sx, int sy, float& gx, float& gy) const
{
    float originX = 0.0f;
    float originY = 0.0f;
    float spacing = 1.0f;
    getGridGeometry(originX, originY, spacing);
    gx = (static_cast<float>(sx) - originX) / spacing;
    gy = (static_cast<float>(sy) - originY) / spacing;
}

void MyCanvas::gridToScreen(float gx, float gy, float& sx, float& sy) const
{
    float originX = 0.0f;
    float originY = 0.0f;
    float spacing = 1.0f;
    getGridGeometry(originX, originY, spacing);
    sx = originX + gx * spacing;
    sy = originY + gy * spacing;
}

void MyCanvas::updateNearestAndBounds()
{
    _nearestPoints.clear();
    _hasInnerCircle = false;
    _hasOuterCircle = false;

    if (!_hasCircle || _radiusGrid <= 0.0f) {
        return;
    }

    // Select all grid points whose radial distance to the circle perimeter is <= 0.5 grid units.
    constexpr float threshold = 0.5f;
    int bestCol = -1;
    int bestRow = -1;
    float bestError = (std::numeric_limits<float>::max)();

    for (int col = 0; col < GRID_SIZE; ++col) {
        for (int row = 0; row < GRID_SIZE; ++row) {
            const float dx = static_cast<float>(col) - _centerGridX;
            const float dy = static_cast<float>(row) - _centerGridY;
            const float dist = std::hypot(dx, dy);
            const float err = std::fabs(dist - _radiusGrid);
            if (err < bestError) {
                bestError = err;
                bestCol = col;
                bestRow = row;
            }
            if (err <= threshold) {
                _nearestPoints.emplace_back(col, row);
            }
        }
    }

    // Fallback to the single closest grid point if a tiny circle fell inside a cell.
    if (_nearestPoints.empty() && bestCol >= 0) {
        _nearestPoints.emplace_back(bestCol, bestRow);
    }

    if (_nearestPoints.empty()) {
        return;
    }

    float minDist = (std::numeric_limits<float>::max)();
    float maxDist = 0.0f;
    for (const auto& pt : _nearestPoints) {
        const float dx = static_cast<float>(pt.first) - _centerGridX;
        const float dy = static_cast<float>(pt.second) - _centerGridY;
        const float dist = std::hypot(dx, dy);
        minDist = std::min(minDist, dist);
        maxDist = std::max(maxDist, dist);
    }

    _innerRadiusGrid = minDist;
    _outerRadiusGrid = maxDist;
    _hasInnerCircle = (_innerRadiusGrid > 0.0f);
    _hasOuterCircle = (_outerRadiusGrid > 0.0f);
}

void MyCanvas::drawGrid()
{
    float originX = 0.0f;
    float originY = 0.0f;
    float spacing = 1.0f;
    getGridGeometry(originX, originY, spacing);

    // 20x20 grid points in gray on white background
    setPointSize(6.5f);
    for (int col = 0; col < GRID_SIZE; ++col) {
        for (int row = 0; row < GRID_SIZE; ++row) {
            const float sx = originX + static_cast<float>(col) * spacing;
            const float sy = originY + static_cast<float>(row) * spacing;
            drawPointF(sx, sy, 150, 150, 150);
        }
    }
}

void MyCanvas::reset()
{
    _isDrawing = false;
    _hasCircle = false;
    _centerGridX = 0.0f;
    _centerGridY = 0.0f;
    _radiusGrid = 0.0f;
    _innerRadiusGrid = 0.0f;
    _outerRadiusGrid = 0.0f;
    _hasInnerCircle = false;
    _hasOuterCircle = false;
    _nearestPoints.clear();
}

void MyCanvas::display()
{
    clear();

    drawGrid();

    if (_hasCircle) {
        float originX = 0.0f;
        float originY = 0.0f;
        float spacing = 1.0f;
        getGridGeometry(originX, originY, spacing);

        float cx = 0.0f;
        float cy = 0.0f;
        gridToScreen(_centerGridX, _centerGridY, cx, cy);

        // Highlight nearest grid points in blue
        setPointSize(10.5f);
        for (const auto& pt : _nearestPoints) {
            float px = 0.0f;
            float py = 0.0f;
            gridToScreen(static_cast<float>(pt.first), static_cast<float>(pt.second), px, py);
            drawPointF(px, py, 0, 90, 255);
        }

        // Draw original circle center marker
        setPointSize(5.0f);
        drawPointF(cx, cy, 0, 60, 180);

        // Draw original circle blue thick
        if (_radiusGrid > 0.0f) {
            setLineWidth(3.5f);
            drawCircleF(cx, cy, _radiusGrid * spacing, 0, 90, 255);
        }

        // Draw inner and outer circles red thin (drawn after blue thick so coincidence stays visible)
        setLineWidth(1.2f);
        if (_hasInnerCircle) {
            drawCircleF(cx, cy, _innerRadiusGrid * spacing, 225, 25, 25);
        }
        if (_hasOuterCircle) {
            drawCircleF(cx, cy, _outerRadiusGrid * spacing, 225, 25, 25);
        }
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            screenToGrid(x, y, _centerGridX, _centerGridY);
            _radiusGrid = 0.0f;
            _isDrawing = true;
            _hasCircle = true;
            _nearestPoints.clear();
            _hasInnerCircle = false;
            _hasOuterCircle = false;
        } else if (state == GLUT_UP && _isDrawing) {
            float gx = 0.0f;
            float gy = 0.0f;
            screenToGrid(x, y, gx, gy);
            _radiusGrid = std::hypot(gx - _centerGridX, gy - _centerGridY);
            _isDrawing = false;

            float originX = 0.0f;
            float originY = 0.0f;
            float spacing = 1.0f;
            getGridGeometry(originX, originY, spacing);

            if (_radiusGrid * spacing < 3.0f) {
                reset();
            } else {
                updateNearestAndBounds();
                std::cout << "Circle: center=(" << _centerGridX << ", " << _centerGridY
                          << "), R=" << _radiusGrid
                          << ", nearest=" << _nearestPoints.size()
                          << ", R_in=" << _innerRadiusGrid
                          << ", R_out=" << _outerRadiusGrid << std::endl;
            }
        }
        refresh();
    }
}

void MyCanvas::onMouseMove(int x, int y)
{
    if (!_isDrawing) {
        return;
    }
    float gx = 0.0f;
    float gy = 0.0f;
    screenToGrid(x, y, gx, gy);
    _radiusGrid = std::hypot(gx - _centerGridX, gy - _centerGridY);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'c':
    case 'C':
        reset();
        std::cout << "Canvas cleared." << std::endl;
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
    refresh();
}
