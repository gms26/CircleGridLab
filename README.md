# CircleGridLab

Two interactive C++ / OpenGL (GLUT) programs built on the `Canvas` skeleton for discrete circle analysis and least-squares geometric fitting on a 20×20 grid.

## Repository Structure

- **Problem 1 (`Problem1/`)**: White window with a 20×20 grid of gray points. Click and drag to draw a circle; on release, the nearest grid points turn blue, the original circle renders in thick blue, and the inner and outer bounding circles render in thin red.
- **Problem 2 (`Problem2/`)**: White window with a 20×20 grid of gray points. Click points to select them (turning blue), press `G` to draw the best-fit circle, press `E` to draw the best-fit ellipse (extra credit), and press `C` to reset all points back to gray and clear fitted shapes.

---

## Controls

### Problem 1
- **Left-click and drag**: Draw a circle centered at the press point with radius stretching to the cursor.
- **`C`**: Clear the current circle.
- **`ESC`**: Exit.

### Problem 2
- **Left-click**: Toggle selection of the nearest grid point (selected points turn blue).
- **`G`**: Compute and draw the best-fit circle (red) through the selected points.
- **`E`**: Compute and draw the best-fit ellipse (green, extra credit) through the selected points.
- **`C`**: Reset all selected points and fitted shapes.
- **`ESC`**: Exit.

---

## Algorithm Explanations

### 1. Problem 1 — Nearest Grid Points & Inner/Outer Circles

#### Coordinate Mapping
The 20×20 grid uses integer grid coordinates $(i, j) \in \{0, 1, \dots, 19\}^2$. Screen pixel coordinates $(s_x, s_y)$ are mapped linearly to grid coordinates $(g_x, g_y)$ using the grid origin $(o_x, o_y)$ and uniform cell spacing $\Delta$:
$$g_x = \frac{s_x - o_x}{\Delta}, \qquad g_y = \frac{s_y - o_y}{\Delta}.$$
Working in normalized grid coordinates keeps all distance thresholds and geometric fitting independent of window size.

#### Finding the Nearest Grid Points
When the user drags out a circle with center $(c_x, c_y)$ and radius $R$ (in grid units), every grid point $(i, j)$ has Euclidean distance from the circle center:
$$d_{i,j} = \sqrt{(i - c_x)^2 + (j - c_y)^2}.$$
The radial distance from grid point $(i, j)$ to the circle's perimeter is $|d_{i,j} - R|$. We mark $(i, j)$ as one of the **nearest grid points** whenever:
$$|d_{i,j} - R| \le 0.5.$$
Because adjacent grid points are separated by $1.0$ grid unit horizontally and vertically, the half-unit band $|d_{i,j} - R| \le 0.5$ captures the grid points closest to the perimeter all the way around the circle without bloating into thick multi-point staircases. If a very small circle falls entirely inside a single grid cell and no point satisfies $|d_{i,j} - R| \le 0.5$, the algorithm falls back to selecting the single grid point with minimum $|d_{i,j} - R|$.

#### Inner and Outer Bounding Circles
Once the nearest grid point set $S$ is collected, the **inner** and **outer** circles are computed concentrically around $(c_x, c_y)$:
$$R_{\text{inner}} = \min_{(i,j) \in S} d_{i,j}, \qquad R_{\text{outer}} = \max_{(i,j) \in S} d_{i,j}.$$
Every highlighted grid point lies in the annular zone $R_{\text{inner}} \le d_{i,j} \le R_{\text{outer}}$, with the inner red thin circle touching the closest highlighted point(s) to the center and the outer red thin circle touching the farthest highlighted point(s). The original circle is drawn first in thick blue, and the inner and outer circles are drawn afterward in thin red so they remain visible even if a grid point lies directly on the original circle ($R_{\text{inner}} = R$ or $R_{\text{outer}} = R$).

---

### 2. Problem 2 — Best-Fit Circle

Given $N \ge 3$ non-collinear selected grid points $\{(x_k, y_k)\}_{k=1}^N$, we want the circle $(c_x, c_y, R)$ that minimizes the sum of squared **geometric (radial) distances**:
$$E(c_x, c_y, R) = \sum_{k=1}^{N} \left(\sqrt{(x_k - c_x)^2 + (y_k - c_y)^2} - R\right)^2.$$

#### Step 1: Coordinate Centering & Kåsa Algebraic Initial Guess
To improve numerical conditioning, we shift all points by their centroid $(\bar{x}, \bar{y})$:
$$u_k = x_k - \bar{x}, \qquad v_k = y_k - \bar{y}.$$
Expanding $(u_k - u_c)^2 + (v_k - v_c)^2 = R^2$ yields a linear equation in $u_c, v_c,$ and $C = R^2 - u_c^2 - v_c^2$. Minimizing the algebraic residual produces a symmetric $2 \times 2$ system:
$$\begin{pmatrix} \sum u_k^2 & \sum u_k v_k \\ \sum u_k v_k & \sum v_k^2 \end{pmatrix} \begin{pmatrix} u_c \\ v_c \end{pmatrix} = \frac{1}{2} \begin{pmatrix} \sum (u_k^3 + u_k v_k^2) \\ \sum (v_k^3 + v_k u_k^2) \end{pmatrix}.$$
If the determinant is near zero, the points are collinear and no finite circle exists. Otherwise, $(c_x^{(0)}, c_y^{(0)}) = (\bar{x} + u_c, \bar{y} + v_c)$ and $R^{(0)} = \frac{1}{N} \sum_k \sqrt{(x_k - c_x^{(0)})^2 + (y_k - c_y^{(0)})^2}$ provide a fast, accurate starting guess.

#### Step 2: Levenberg–Marquardt Geometric Refinement
Algebraic fitting alone is slightly biased toward smaller radii when the selected points only span a short arc. To obtain the true geometric least-squares circle, we refine $(c_x, c_y, R)$ using damped Gauss–Newton (Levenberg–Marquardt). For each point $k$ at distance $d_k = \sqrt{(x_k - c_x)^2 + (y_k - c_y)^2}$, the residual is $r_k = d_k - R$ and its Jacobian row with respect to $(c_x, c_y, R)$ is:
$$J_k = \begin{bmatrix} -\dfrac{x_k - c_x}{d_k}, & -\dfrac{y_k - c_y}{d_k}, & -1 \end{bmatrix}.$$
At each iteration we solve $(J^T J + \lambda I)\,\delta = -J^T r$ using Gaussian elimination with partial pivoting, accept steps that reduce $E$, and stop once the step size drops below $10^{-10}$.

---

### 3. Extra Credit — Best-Fit Ellipse

Given $N \ge 5$ selected points, naive unconstrained conic least squares can easily return a hyperbola or parabola when points are sparse or quantized to a grid. Instead, we use the **Halíř–Flusser numerically stable Direct Least Squares Ellipse Fit** (building on Fitzgibbon, Pilu & Fisher):

1. **Center and Scale**: Shift points to the centroid $(\bar{x}, \bar{y})$ and divide by the maximum coordinate spread $s$ so all values lie in $[-1, 1]$.
2. **Constrained Conic Formulation**: Represent the ellipse as $A u^2 + B u v + C v^2 + D u + E v + F = 0$ subject to the strict ellipse constraint $4AC - B^2 = 1$, which guarantees the fitted conic is always an ellipse.
3. **Block Matrix Reduction**: Split the design matrix into quadratic terms $D_1 = [u^2, uv, v^2]$ and linear terms $D_2 = [u, v, 1]$, forming scatter matrices $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, and $S_3 = D_2^T D_2$. Inverting $S_3$ (which also detects collinear point sets) reduces the constrained problem to a $3 \times 3$ eigensystem:
   $$M' \mathbf{a}_1 = \lambda \mathbf{a}_1, \qquad M' = C_1^{-1}\left(S_1 - S_2 S_3^{-1} S_2^T\right),$$
   where $\mathbf{a}_1 = (A, B, C)^T$.
4. **Eigenvalue Selection & Parameter Recovery**: Solve the $3 \times 3$ characteristic cubic for real eigenvalues $\lambda$, compute the corresponding null vector $\mathbf{a}_1$ of $M' - \lambda I$, and pick the unique solution satisfying $4AC - B^2 > 0$. Recover $(D, E, F)^T = -S_3^{-1} S_2^T \mathbf{a}_1$, then convert the implicit conic coefficients into center $(c_x, c_y)$, semi-axes $(r_x, r_y)$, and rotation angle $\theta = \frac{1}{2}\operatorname{atan2}(B, A - C)$.

---

## Building on Windows (Visual Studio / MSBuild)

Open `Problem1/Assignment.sln` (Problem 1) or `Problem2/Assignment.sln` (Problem 2) in Visual Studio and build `Debug|Win32` or `Release|Win32`, or build from command line with `MSBuild.exe`:

```powershell
MSBuild.exe Problem1\Assignment.sln /p:Configuration=Release /p:Platform=Win32
MSBuild.exe Problem2\Assignment.sln /p:Configuration=Release /p:Platform=Win32
```

Run from the project subfolder containing `glut32.dll` (e.g., `Problem1\Assignment\` or `Problem2\Assignment\`) so Windows locates `glut32.dll` at startup.
