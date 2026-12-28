"""Stage the non-impacting stream for the wide tracking shot, in metres.

Solve a physical size and launch point once, before animation. Keep the
stone's world velocity and never rescale an object while it is in shot.
The seven hull strikes are directed separately in Breakup.py.
"""
# SPDX-License-Identifier: MIT
import numpy as np


def passing_stone(p, velocity, crossing, radius, camera, duration):
    a = np.array(p, dtype=float)
    v = np.array(velocity, dtype=float)
    eye = np.array(camera(0.)[0])
    drift = (np.asarray(camera(duration)[0]) - eye) / duration
    dv = v - drift

    def closest(origin):
        rel = origin - v * crossing - eye
        t = np.clip(-np.dot(rel, dv) / max(1.e-12, np.dot(dv, dv)), 0., duration)
        return float(np.linalg.norm(rel + t * dv))

    distance = closest(a)
    if radius <= .035 * distance:
        return tuple(a), radius, False

    # Consider a crossing of the tracking rail in world X. A large stone
    # passing *behind* the observer does not need a place in the composition.
    hero = False
    if abs(dv[0]) > 1.e-6 and radius > .1 * distance:
        t = (eye[0] - a[0] + v[0] * crossing) / dv[0]
        if 0 < t < duration:
            viewpoint, aim, focal, _ = camera(t)
            rel = a + v * (t - crossing) - viewpoint
            axis = np.asarray(aim) - viewpoint
            axis /= np.linalg.norm(axis)
            side = np.cross(axis, (0., 0., 1.))
            side /= np.linalg.norm(side)
            up = np.cross(side, axis)
            depth = float(np.dot(axis, rel))
            if depth > 0 and abs(np.dot(up, rel)) < depth * .5:
                # Pass high in the top third, clear of the pressure spine.
                # Derive elevation from a 36 mm gate and 2.39:1 picture.
                slope = .70 * 18. / focal * 804 / 1920
                plane = up - slope * axis
                a[2] -= np.dot(plane, rel) / plane[2]
                distance = closest(a)
                hero = True
    return tuple(a), min(radius, .026 * distance), hero
