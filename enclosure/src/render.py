"""Check renders: small numpy z-buffer rasterizer (no graphics dependency). License CC BY-SA 4.0."""
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def _hex(h):
    return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float) / 255


def view(meshes, direction, up_dir=(0, 0, 1), size=600, margin=1.08, background=(0.07, 0.08, 0.12)):
    """meshes: list of (V, F, hex). direction: where the camera looks."""
    d = np.asarray(direction, float); d /= np.linalg.norm(d)
    up = np.asarray(up_dir, float); up = up - d * up.dot(d); up /= np.linalg.norm(up)
    right = np.cross(d, up)
    allV = np.vstack([m[0] for m in meshes])
    P = np.c_[allV @ right, allV @ up]
    lo, hi = P.min(0), P.max(0)
    c = (lo + hi) / 2
    s = size / (margin * max(hi - lo))
    img = np.zeros((size, size, 3)); img[:] = background
    zb = np.full((size, size), np.inf)
    light = -d * 0.6 + up * 0.6 - right * 0.4; light /= np.linalg.norm(light)
    for V, F, col in meshes:
        col = _hex(col)
        X = (V @ right - c[0]) * s + size / 2
        Y = size / 2 - (V @ up - c[1]) * s
        Z = V @ d
        A, B, C = V[F[:, 0]], V[F[:, 1]], V[F[:, 2]]
        N = np.cross(B - A, C - A)
        nl = np.linalg.norm(N, axis=1); nl[nl == 0] = 1; N /= nl[:, None]
        sh = np.clip(N @ light, 0, 1) * 0.65 + 0.35
        vis = (N @ d) < 0.05
        for t in np.nonzero(vis)[0]:
            i, j, k = F[t]
            xs = np.array([X[i], X[j], X[k]]); ys = np.array([Y[i], Y[j], Y[k]]); zs = np.array([Z[i], Z[j], Z[k]])
            x0, x1 = int(max(xs.min(), 0)), int(min(xs.max() + 1, size))
            y0, y1 = int(max(ys.min(), 0)), int(min(ys.max() + 1, size))
            if x1 <= x0 or y1 <= y0:
                continue
            gx, gy = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
            den = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
            if abs(den) < 1e-12:
                continue
            w0 = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / den
            w1 = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / den
            w2 = 1 - w0 - w1
            m = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6)
            if not m.any():
                continue
            z = w0 * zs[0] + w1 * zs[1] + w2 * zs[2]
            sub = zb[y0:y1, x0:x1]
            m &= z < sub
            sub[m] = z[m]
            img[y0:y1, x0:x1][m] = col * sh[t]
    return img


def sheet(views, titles, path, title=""):
    n = len(views)
    fig, ax = plt.subplots(1, n, figsize=(5 * n, 5.4), facecolor=(0.07, 0.08, 0.12))
    if n == 1:
        ax = [ax]
    for a, im, t in zip(ax, views, titles):
        a.imshow(im); a.set_axis_off(); a.set_title(t, color="w", fontsize=12)
    if title:
        fig.suptitle(title, color="w", fontsize=14)
    fig.tight_layout()
    fig.savefig(path, dpi=110, facecolor=fig.get_facecolor())
    plt.close(fig)
