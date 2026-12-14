#include "MyCanvas.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
    bool solveLinear3x3(double a[3][4], double x[3])
    {
        for (int col = 0; col < 3; ++col) {
            int pivot = col;
            double maxVal = std::fabs(a[col][col]);
            for (int r = col + 1; r < 3; ++r) {
                if (std::fabs(a[r][col]) > maxVal) {
                    maxVal = std::fabs(a[r][col]);
                    pivot = r;
                }
            }
            if (maxVal < 1e-14) {
                return false;
            }
            if (pivot != col) {
                for (int c = col; c < 4; ++c) {
                    std::swap(a[col][c], a[pivot][c]);
                }
            }
            for (int r = col + 1; r < 3; ++r) {
                const double factor = a[r][col] / a[col][col];
                for (int c = col; c < 4; ++c) {
                    a[r][c] -= factor * a[col][c];
                }
            }
        }
        for (int i = 2; i >= 0; --i) {
            double sum = a[i][3];
            for (int j = i + 1; j < 3; ++j) {
                sum -= a[i][j] * x[j];
            }
            if (std::fabs(a[i][i]) < 1e-14) {
                return false;
            }
            x[i] = sum / a[i][i];
        }
        return true;
    }

    bool invert3x3(const double m[3][3], double invOut[3][3])
    {
        double aug[3][6] = {};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                aug[i][j] = m[i][j];
                aug[i][j + 3] = (i == j) ? 1.0 : 0.0;
            }
        }
        for (int col = 0; col < 3; ++col) {
            int pivot = col;
            double maxVal = std::fabs(aug[col][col]);
            for (int r = col + 1; r < 3; ++r) {
                if (std::fabs(aug[r][col]) > maxVal) {
                    maxVal = std::fabs(aug[r][col]);
                    pivot = r;
                }
            }
            if (maxVal < 1e-12) {
                return false;
            }
            if (pivot != col) {
                for (int c = 0; c < 6; ++c) {
                    std::swap(aug[col][c], aug[pivot][c]);
                }
            }
            const double diag = aug[col][col];
            for (int c = 0; c < 6; ++c) {
                aug[col][c] /= diag;
            }
            for (int r = 0; r < 3; ++r) {
                if (r == col) {
                    continue;
                }
                const double factor = aug[r][col];
                for (int c = 0; c < 6; ++c) {
                    aug[r][c] -= factor * aug[col][c];
                }
            }
        }
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                invOut[i][j] = aug[i][j + 3];
            }
        }
        return true;
    }

    void mul3x3(const double a[3][3], const double b[3][3], double out[3][3])
    {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                double s = 0.0;
                for (int k = 0; k < 3; ++k) {
                    s += a[i][k] * b[k][j];
                }
                out[i][j] = s;
            }
        }
    }

    int solveCubicRealRoots(double a, double b, double c, double roots[3])
    {
        // Solves t^3 + a*t^2 + b*t + c = 0
        const double p = b - (a * a) / 3.0;
        const double q = (2.0 * a * a * a) / 27.0 - (a * b) / 3.0 + c;
        const double disc = (q * q) / 4.0 + (p * p * p) / 27.0;
        const double shift = -a / 3.0;

        if (disc > 1e-12) {
            const double sd = std::sqrt(disc);
            const double t1 = -0.5 * q + sd;
            const double t2 = -0.5 * q - sd;
            const double u = std::cbrt(t1);
            const double v = std::cbrt(t2);
            roots[0] = u + v + shift;
            return 1;
        }
        if (disc < -1e-12) {
            const double r = std::sqrt(-(p * p * p) / 27.0);
            const double arg = std::max(-1.0, std::min(1.0, -q / (2.0 * r)));
            const double phi = std::acos(arg);
            const double scale = 2.0 * std::sqrt(-p / 3.0);
            const double twoPiOver3 = 2.0 * std::acos(-1.0) / 3.0;
            for (int k = 0; k < 3; ++k) {
                roots[k] = scale * std::cos(phi / 3.0 + k * twoPiOver3) + shift;
            }
            return 3;
        }
        if (std::fabs(q) < 1e-14) {
            roots[0] = shift;
            return 1;
        }
        const double u = std::cbrt(-0.5 * q);
        roots[0] = 2.0 * u + shift;
        roots[1] = -u + shift;
        return 2;
    }

    bool computeNullVector3x3(const double m[3][3], double v[3])
    {
        auto cross = [](const double a[3], const double b[3], double out[3]) {
            out[0] = a[1] * b[2] - a[2] * b[1];
            out[1] = a[2] * b[0] - a[0] * b[2];
            out[2] = a[0] * b[1] - a[1] * b[0];
        };

        double cands[3][3] = {};
        cross(m[0], m[1], cands[0]);
        cross(m[0], m[2], cands[1]);
        cross(m[1], m[2], cands[2]);

        int bestIdx = 0;
        double bestNormSq = -1.0;
        for (int i = 0; i < 3; ++i) {
            const double nsq = cands[i][0] * cands[i][0] + cands[i][1] * cands[i][1] + cands[i][2] * cands[i][2];
            if (nsq > bestNormSq) {
                bestNormSq = nsq;
                bestIdx = i;
            }
        }
        if (bestNormSq < 1e-24) {
            return false;
        }
        const double norm = std::sqrt(bestNormSq);
        for (int j = 0; j < 3; ++j) {
            v[j] = cands[bestIdx][j] / norm;
        }
        return true;
    }
} // namespace

MyCanvas::MyCanvas()
: _hasCircleFit(false)
, _fitCircleX(0.0f)
, _fitCircleY(0.0f)
, _fitCircleRadius(0.0f)
, _hasEllipseFit(false)
, _fitEllipseX(0.0f)
, _fitEllipseY(0.0f)
, _fitEllipseRx(0.0f)
, _fitEllipseRy(0.0f)
, _fitEllipseAngleRad(0.0f)
{
    for (auto& col : _selected) {
        col.fill(false);
    }
    std::cout << "Problem 2: Click grid points on the 20x20 grid to select/deselect.\n"
              << "  G   - Draw best fit circle\n"
              << "  E   - Draw best fit ellipse (extra credit)\n"
              << "  C   - Clear / reset\n"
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

std::vector<std::pair<double, double>> MyCanvas::getSelectedPoints() const
{
    std::vector<std::pair<double, double>> pts;
    for (int col = 0; col < GRID_SIZE; ++col) {
        for (int row = 0; row < GRID_SIZE; ++row) {
            if (_selected[col][row]) {
                pts.emplace_back(static_cast<double>(col), static_cast<double>(row));
            }
        }
    }
    return pts;
}

bool MyCanvas::fitBestCircle()
{
    const auto pts = getSelectedPoints();
    if (pts.size() < 3) {
        std::cout << "Need at least 3 selected points to fit a circle (currently " << pts.size() << ")." << std::endl;
        _hasCircleFit = false;
        return false;
    }

    const double n = static_cast<double>(pts.size());
    double mx = 0.0;
    double my = 0.0;
    for (const auto& p : pts) {
        mx += p.first;
        my += p.second;
    }
    mx /= n;
    my /= n;

    // Kasa algebraic circle fit in centroid-centered coordinates for initial estimate
    double suu = 0.0, svv = 0.0, suv = 0.0;
    double suuu = 0.0, svvv = 0.0, suvv = 0.0, svuu = 0.0;
    for (const auto& p : pts) {
        const double u = p.first - mx;
        const double v = p.second - my;
        const double uu = u * u;
        const double vv = v * v;
        suu += uu;
        svv += vv;
        suv += u * v;
        suuu += uu * u;
        svvv += vv * v;
        suvv += u * vv;
        svuu += v * uu;
    }

    const double det = suu * svv - suv * suv;
    if (std::fabs(det) < 1e-10) {
        std::cout << "Selected points are collinear; cannot fit a finite circle." << std::endl;
        _hasCircleFit = false;
        return false;
    }

    const double rhs1 = 0.5 * (suuu + suvv);
    const double rhs2 = 0.5 * (svvv + svuu);
    const double uc = (rhs1 * svv - rhs2 * suv) / det;
    const double vc = (suu * rhs2 - suv * rhs1) / det;

    double cx = mx + uc;
    double cy = my + vc;
    double r = 0.0;
    for (const auto& p : pts) {
        r += std::hypot(p.first - cx, p.second - cy);
    }
    r /= n;

    // Levenberg-Marquardt refinement for exact geometric least squares sum((d_i - R)^2)
    auto computeCost = [&](double testCx, double testCy, double testR) {
        double cost = 0.0;
        for (const auto& p : pts) {
            const double res = std::hypot(p.first - testCx, p.second - testCy) - testR;
            cost += res * res;
        }
        return cost;
    };

    double lambda = 1e-6;
    double currentCost = computeCost(cx, cy, r);
    for (int iter = 0; iter < 40; ++iter) {
        double jtj[3][3] = {};
        double jtr[3] = {};

        for (const auto& p : pts) {
            const double dx = p.first - cx;
            const double dy = p.second - cy;
            const double d = std::hypot(dx, dy);
            if (d < 1e-12) {
                continue;
            }
            const double res = d - r;
            const double j[3] = { -dx / d, -dy / d, -1.0 };
            for (int a = 0; a < 3; ++a) {
                jtr[a] += j[a] * res;
                for (int b = 0; b < 3; ++b) {
                    jtj[a][b] += j[a] * j[b];
                }
            }
        }

        double aug[3][4] = {};
        for (int a = 0; a < 3; ++a) {
            for (int b = 0; b < 3; ++b) {
                aug[a][b] = jtj[a][b] + ((a == b) ? lambda : 0.0);
            }
            aug[a][3] = -jtr[a];
        }

        double delta[3] = {};
        if (!solveLinear3x3(aug, delta)) {
            break;
        }

        const double ncx = cx + delta[0];
        const double ncy = cy + delta[1];
        const double nr = r + delta[2];
        const double nextCost = computeCost(ncx, ncy, nr);

        if (nextCost < currentCost) {
            cx = ncx;
            cy = ncy;
            r = nr;
            currentCost = nextCost;
            lambda = std::max(lambda * 0.3, 1e-12);
            if (std::hypot(delta[0], delta[1]) + std::fabs(delta[2]) < 1e-10) {
                break;
            }
        } else {
            lambda *= 10.0;
            if (lambda > 1e8) {
                break;
            }
        }
    }

    r = std::fabs(r);
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(r) || r > 1e4) {
        std::cout << "Could not fit a valid finite circle to the selected points." << std::endl;
        _hasCircleFit = false;
        return false;
    }

    _fitCircleX = static_cast<float>(cx);
    _fitCircleY = static_cast<float>(cy);
    _fitCircleRadius = static_cast<float>(r);
    _hasCircleFit = true;

    std::cout << "Best Fit Circle (" << pts.size() << " pts): center=(" << cx << ", " << cy
              << "), R=" << r << ", RMSE=" << std::sqrt(currentCost / n) << std::endl;
    return true;
}

bool MyCanvas::fitBestEllipse()
{
    const auto pts = getSelectedPoints();
    if (pts.size() < 5) {
        std::cout << "Need at least 5 selected points to fit an ellipse (currently " << pts.size() << ")." << std::endl;
        _hasEllipseFit = false;
        return false;
    }

    // Halir & Flusser (1998) numerically stable direct least squares ellipse fit
    const double n = static_cast<double>(pts.size());
    double mx = 0.0;
    double my = 0.0;
    for (const auto& p : pts) {
        mx += p.first;
        my += p.second;
    }
    mx /= n;
    my /= n;

    double scale = 1.0;
    for (const auto& p : pts) {
        scale = std::max(scale, std::fabs(p.first - mx));
        scale = std::max(scale, std::fabs(p.second - my));
    }

    double s1[3][3] = {};
    double s2[3][3] = {};
    double s3[3][3] = {};
    for (const auto& p : pts) {
        const double u = (p.first - mx) / scale;
        const double v = (p.second - my) / scale;
        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                s1[i][j] += d1[i] * d1[j];
                s2[i][j] += d1[i] * d2[j];
                s3[i][j] += d2[i] * d2[j];
            }
        }
    }

    double s3Inv[3][3] = {};
    if (!invert3x3(s3, s3Inv)) {
        std::cout << "Selected points are collinear; cannot fit an ellipse." << std::endl;
        _hasEllipseFit = false;
        return false;
    }

    double s2T[3][3] = {};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            s2T[i][j] = s2[j][i];
        }
    }

    double s3InvS2T[3][3] = {};
    mul3x3(s3Inv, s2T, s3InvS2T);
    double tMat[3][3] = {};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            tMat[i][j] = -s3InvS2T[i][j];
        }
    }

    double s2TMat[3][3] = {};
    mul3x3(s2, tMat, s2TMat);
    double mMat[3][3] = {};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            mMat[i][j] = s1[i][j] + s2TMat[i][j];
        }
    }

    // Reduced matrix M' = C1^{-1} * M
    double mp[3][3] = {
        {  0.5 * mMat[2][0],  0.5 * mMat[2][1],  0.5 * mMat[2][2] },
        { -mMat[1][0],       -mMat[1][1],       -mMat[1][2]       },
        {  0.5 * mMat[0][0],  0.5 * mMat[0][1],  0.5 * mMat[0][2] }
    };

    const double tr = mp[0][0] + mp[1][1] + mp[2][2];
    const double c2 = (mp[0][0] * mp[1][1] - mp[0][1] * mp[1][0])
                    + (mp[0][0] * mp[2][2] - mp[0][2] * mp[2][0])
                    + (mp[1][1] * mp[2][2] - mp[1][2] * mp[2][1]);
    const double det = mp[0][0] * (mp[1][1] * mp[2][2] - mp[1][2] * mp[2][1])
                     - mp[0][1] * (mp[1][0] * mp[2][2] - mp[1][2] * mp[2][0])
                     + mp[0][2] * (mp[1][0] * mp[2][1] - mp[1][1] * mp[2][0]);

    double roots[3] = {};
    const int numRoots = solveCubicRealRoots(-tr, c2, -det, roots);

    double bestA1[3] = {};
    double bestCond = -1.0;
    for (int rIdx = 0; rIdx < numRoots; ++rIdx) {
        double kMat[3][3] = {};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                kMat[i][j] = mp[i][j] - ((i == j) ? roots[rIdx] : 0.0);
            }
        }
        double vec[3] = {};
        if (!computeNullVector3x3(kMat, vec)) {
            continue;
        }
        const double cond = 4.0 * vec[0] * vec[2] - vec[1] * vec[1];
        if (cond > 1e-12 && cond > bestCond) {
            bestCond = cond;
            bestA1[0] = vec[0];
            bestA1[1] = vec[1];
            bestA1[2] = vec[2];
        }
    }

    if (bestCond <= 1e-12) {
        std::cout << "Could not extract a valid ellipse for the selected points." << std::endl;
        _hasEllipseFit = false;
        return false;
    }

    const double a = bestA1[0];
    const double b = bestA1[1];
    const double c = bestA1[2];
    const double d = tMat[0][0] * a + tMat[0][1] * b + tMat[0][2] * c;
    const double e = tMat[1][0] * a + tMat[1][1] * b + tMat[1][2] * c;
    const double f = tMat[2][0] * a + tMat[2][1] * b + tMat[2][2] * c;

    const double delta = b * b - 4.0 * a * c;
    if (delta >= -1e-12) {
        _hasEllipseFit = false;
        return false;
    }

    const double u0 = (2.0 * c * d - b * e) / delta;
    const double v0 = (2.0 * a * e - b * d) / delta;
    const double theta = 0.5 * std::atan2(b, a - c);
    const double ct = std::cos(theta);
    const double st = std::sin(theta);

    const double ap = a * ct * ct + b * ct * st + c * st * st;
    const double cp = a * st * st - b * ct * st + c * ct * ct;
    const double fc = a * u0 * u0 + b * u0 * v0 + c * v0 * v0 + d * u0 + e * v0 + f;

    if (std::fabs(ap) < 1e-14 || std::fabs(cp) < 1e-14 || (-fc / ap) <= 0.0 || (-fc / cp) <= 0.0) {
        std::cout << "Degenerate ellipse parameters for the selected points." << std::endl;
        _hasEllipseFit = false;
        return false;
    }

    const double rx = std::sqrt(-fc / ap) * scale;
    const double ry = std::sqrt(-fc / cp) * scale;
    const double cx = mx + scale * u0;
    const double cy = my + scale * v0;

    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(rx) || !std::isfinite(ry) || rx > 1e4 || ry > 1e4) {
        std::cout << "Fitted ellipse exceeded finite bounds." << std::endl;
        _hasEllipseFit = false;
        return false;
    }

    _fitEllipseX = static_cast<float>(cx);
    _fitEllipseY = static_cast<float>(cy);
    _fitEllipseRx = static_cast<float>(rx);
    _fitEllipseRy = static_cast<float>(ry);
    _fitEllipseAngleRad = static_cast<float>(theta);
    _hasEllipseFit = true;

    const double deg = theta * 180.0 / std::acos(-1.0);
    std::cout << "Best Fit Ellipse (" << pts.size() << " pts): center=(" << cx << ", " << cy
              << "), rx=" << rx << ", ry=" << ry << ", angle=" << deg << " deg" << std::endl;
    return true;
}

void MyCanvas::drawGrid()
{
    float originX = 0.0f;
    float originY = 0.0f;
    float spacing = 1.0f;
    getGridGeometry(originX, originY, spacing);

    // Unselected 20x20 grid points in gray on white background
    setPointSize(6.5f);
    for (int col = 0; col < GRID_SIZE; ++col) {
        for (int row = 0; row < GRID_SIZE; ++row) {
            if (!_selected[col][row]) {
                const float sx = originX + static_cast<float>(col) * spacing;
                const float sy = originY + static_cast<float>(row) * spacing;
                drawPointF(sx, sy, 150, 150, 150);
            }
        }
    }

    // Selected grid points highlighted in blue
    setPointSize(10.5f);
    for (int col = 0; col < GRID_SIZE; ++col) {
        for (int row = 0; row < GRID_SIZE; ++row) {
            if (_selected[col][row]) {
                const float sx = originX + static_cast<float>(col) * spacing;
                const float sy = originY + static_cast<float>(row) * spacing;
                drawPointF(sx, sy, 0, 90, 255);
            }
        }
    }
}

void MyCanvas::reset()
{
    for (auto& col : _selected) {
        col.fill(false);
    }
    _hasCircleFit = false;
    _fitCircleX = 0.0f;
    _fitCircleY = 0.0f;
    _fitCircleRadius = 0.0f;
    _hasEllipseFit = false;
    _fitEllipseX = 0.0f;
    _fitEllipseY = 0.0f;
    _fitEllipseRx = 0.0f;
    _fitEllipseRy = 0.0f;
    _fitEllipseAngleRad = 0.0f;
}

void MyCanvas::display()
{
    clear();

    drawGrid();

    float originX = 0.0f;
    float originY = 0.0f;
    float spacing = 1.0f;
    getGridGeometry(originX, originY, spacing);

    if (_hasCircleFit) {
        float cx = 0.0f;
        float cy = 0.0f;
        gridToScreen(_fitCircleX, _fitCircleY, cx, cy);
        setLineWidth(2.5f);
        drawCircleF(cx, cy, _fitCircleRadius * spacing, 225, 25, 25);
        setPointSize(6.0f);
        drawPointF(cx, cy, 225, 25, 25);
    }

    if (_hasEllipseFit) {
        float cx = 0.0f;
        float cy = 0.0f;
        gridToScreen(_fitEllipseX, _fitEllipseY, cx, cy);
        setLineWidth(2.5f);
        drawEllipse(cx, cy, _fitEllipseRx * spacing, _fitEllipseRy * spacing, _fitEllipseAngleRad, 15, 155, 65);
        setPointSize(6.0f);
        drawPointF(cx, cy, 15, 155, 65);
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float gx = 0.0f;
        float gy = 0.0f;
        screenToGrid(x, y, gx, gy);

        const int col = static_cast<int>(std::lround(gx));
        const int row = static_cast<int>(std::lround(gy));
        if (col >= 0 && col < GRID_SIZE && row >= 0 && row < GRID_SIZE) {
            const float dist = std::hypot(gx - static_cast<float>(col), gy - static_cast<float>(row));
            if (dist <= 0.6f) {
                _selected[col][row] = !_selected[col][row];
                _hasCircleFit = false;
                _hasEllipseFit = false;
                std::cout << (_selected[col][row] ? "Selected" : "Deselected")
                          << " grid point (" << col << ", " << row << ")" << std::endl;
                refresh();
            }
        }
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g':
    case 'G':
        fitBestCircle();
        break;
    case 'e':
    case 'E':
        fitBestEllipse();
        break;
    case 'c':
    case 'C':
        reset();
        std::cout << "Reset all selected points and fits." << std::endl;
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
    refresh();
}
