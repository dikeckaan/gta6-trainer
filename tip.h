/* Pure sums, tested on the Mac by tiptest.c. M: right, forward, up, place; 4 floats each. */
static int upright(const float *M) { /* three unit vectors square to each other? */
    float a = dot(M, M), b = dot(M + 4, M + 4), c = dot(M + 8, M + 8), x = dot(M, M + 4), y = dot(M + 4, M + 8), z = dot(M, M + 8);
    return a > .97f && a < 1.03f && b > .97f && b < 1.03f && c > .97f && c < 1.03f && x * x < 1e-3f && y * y < 1e-3f && z * z < 1e-3f;
}
static void tip(float *M, float a, int over) { /* one step of at most a rad towards wheels down (over: roof down) */
    float *f = M + 4, *u = M + 8, ax[3] = {u[1], -u[0], 0.f}, s = root(dot(ax, ax)), sn = a - a * a * a / 6.f, cs = 1.f - a * a / 2.f, n;
    if (over || (u[2] < 0.3f && f[2] * f[2] < 0.6f)) { /* roll about its own length, the short way: the nose keeps its heading */
        float way = (M[2] < 0.f) != (over != 0) ? -1.f : 1.f; for (int i = 0; i < 3; i++) ax[i] = f[i] * way; s = 1.f;
    }
    else if (u[2] > 0.f && s <= sn) { sn = s; cs = u[2]; }
    if (s < 1e-5f) return;
    for (int i = 0; i < 3; i++) ax[i] /= s;
    for (int r = 4; r <= 8; r += 4) {
        float *p = M + r, k = dot(ax, p) * (1.f - cs), c[3] = {ax[1] * p[2] - ax[2] * p[1], ax[2] * p[0] - ax[0] * p[2], ax[0] * p[1] - ax[1] * p[0]};
        for (int i = 0; i < 3; i++) p[i] = p[i] * cs + c[i] * sn + ax[i] * k;
    }
    n = 1.f / root(dot(u, u)); for (int i = 0; i < 3; i++) u[i] *= n;
    n = dot(f, u); for (int i = 0; i < 3; i++) f[i] -= n * u[i];
    n = 1.f / root(dot(f, f)); for (int i = 0; i < 3; i++) f[i] *= n;
    M[0] = f[1] * u[2] - f[2] * u[1]; M[1] = f[2] * u[0] - f[0] * u[2]; M[2] = f[0] * u[1] - f[1] * u[0];
}
