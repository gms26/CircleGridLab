# CircleGridLab

Two C++ / OpenGL (GLUT) programs built from the provided `Canvas` skeleton on a 20x20 point grid.

## Project Folders

- `Problem1/` - White window with a 20x20 grid of gray points. Click and drag to draw a circle. On release, the nearest grid points highlight in blue, the original circle renders in thick blue, and the inner and outer bounding circles render in thin red.
- `Problem2/` - White window with a 20x20 grid of gray points. Click points to select them in blue, press `G` to draw the best-fit circle, press `E` to draw the best-fit ellipse (extra credit), and press `C` to reset all points back to gray.

---

## Controls

### Problem 1
- **Left-click and drag**: Draw a circle centered at the initial click position.
- **`C`**: Clear the canvas.
- **`ESC`**: Exit.

### Problem 2
- **Left-click**: Select or deselect the nearest grid point.
- **`G`**: Compute and draw the best-fit circle (red).
- **`E`**: Compute and draw the best-fit ellipse (green, extra credit).
- **`C`**: Reset all selected points and fitted shapes.
- **`ESC`**: Exit.

---

## Algorithm Explanation

### Problem 1: Nearest Grid Points and Inner/Outer Circles

First, screen pixel coordinates `(sx, sy)` are converted into normalized grid coordinates `(gx, gy)` in `[0, 19] x [0, 19]` using the grid origin and uniform point spacing. Doing the geometry in grid units keeps everything independent of window size.

When the user drags out a circle with center `(cx, cy)` and radius `R` (in grid units), we compute the distance from each grid point `(i, j)` to the center:

`d = hypot(i - cx, j - cy)`

Its radial distance to the circle's perimeter is `|d - R|`. Because grid points are 1.0 unit apart horizontally and vertically, any point with `|d - R| <= 0.5` lies within half a grid step of the circle. Those points are collected as the nearest grid points and highlighted in blue. If a tiny circle happens to fall strictly inside a single cell so no point meets `<= 0.5`, we fall back to picking the single closest point.

From the highlighted point set, we take the smallest center distance `R_in = min(d)` and the largest center distance `R_out = max(d)`. Drawing two concentric circles at `(cx, cy)` with radii `R_in` and `R_out` in thin red tightly brackets every highlighted blue point around the thick blue original circle. The red circles are drawn after the thick blue circle so they remain visible even if a point sits directly on `R`.

### Problem 2: Best-Fit Circle (`G`)

Given `N >= 3` selected grid points, the goal is to find `(cx, cy, R)` that minimizes the sum of squared radial errors `sum((d_k - R)^2)`, where `d_k` is the distance from point `k` to `(cx, cy)`.

1. **Centering and Kasa initial guess**: We subtract the centroid `(mx, my)` from every point for numerical stability, then solve the 2x2 algebraic circle-fit normal equations to get a fast initial center and average radius. If the 2x2 determinant is near zero, the selected points lie on a line and we report that no finite circle exists.
2. **Geometric refinement (Levenberg-Marquardt)**: Algebraic fitting can slightly underestimate the radius when points only cover a partial arc. Starting from the Kasa guess, we run damped Gauss-Newton steps on the true radial residual `d_k - R` using a 3x3 linear solver with partial pivoting until the update step converges below `1e-10`.

### Extra Credit: Best-Fit Ellipse (`E`)

Given `N >= 5` selected points, standard unconstrained conic fitting can produce hyperbolas or parabolas when points are sparse. Instead, we use the numerically stable Halir-Flusser direct least-squares ellipse fit:

1. Shift points to their centroid and scale by the largest coordinate spread so values sit in `[-1, 1]`.
2. Fit the general conic `A*u^2 + B*u*v + C*v^2 + D*u + E*v + F = 0` under the ellipse constraint `4*A*C - B^2 = 1`, which guarantees the result is always a closed ellipse.
3. Reduce the scatter matrices into a 3x3 eigensystem, invert the linear block (catching collinear inputs), solve the characteristic cubic for real eigenvalues, and pick the unique eigenvector with `4*A*C - B^2 > 0`.
4. Recover `(D, E, F)` and convert the implicit conic into center `(cx, cy)`, semi-axes `(rx, ry)`, and rotation angle `0.5 * atan2(B, A - C)`.

---

## Building and Running on Windows

Open `Problem1/Assignment.sln` or `Problem2/Assignment.sln` in Visual Studio and build `Debug|Win32` or `Release|Win32`, or build from PowerShell using MSBuild:

```powershell
MSBuild.exe Problem1\Assignment.sln /p:Configuration=Release /p:Platform=Win32
MSBuild.exe Problem2\Assignment.sln /p:Configuration=Release /p:Platform=Win32
```

Run from the `Assignment\` subfolder (where `glut32.dll` is located), or copy `glut32.dll` next to the `.exe`.
