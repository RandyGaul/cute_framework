/*
	Cute Framework
	Copyright (C) 2024 Randy Gaul https://randygaul.github.io/

	This software is dual-licensed with zlib or Unlicense, check LICENSE.txt for more info
*/

#ifndef CF_DRAW_H
#define CF_DRAW_H

#include "cute_defines.h"
#include "cute_math.h"
#include "cute_result.h"
#include "cute_graphics.h"
#include "cute_sprite.h"

//--------------------------------------------------------------------------------------------------
// C API

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * @function cf_draw_sprite
 * @category draw
 * @brief    Draws a sprite.
 * @param    sprite     The sprite.
 * @related  cf_draw_sprite cf_draw_quad cf_render_to cf_app_draw_onto_screen
 */
CF_API void CF_CALL cf_draw_sprite(const CF_Sprite* sprite);


/**
 * @function cf_draw_sprite_9_slice
 * @category draw
 * @brief    Draws a sprite using 9-slice; the top, left, right and bottom sides are stretched.
 * @param    sprite  The sprite. Works with aseprite sprites (center from .ase slices), easy sprites, and premade sprites.
 * @remarks  If no center patch is defined this falls back to `cf_draw_sprite`. For easy sprites set the center patch with `cf_sprite_set_center_patch`.
 * @related  cf_draw_sprite cf_draw_sprite_9_slice cf_draw_sprite_9_slice_tiled cf_sprite_set_center_patch cf_draw_quad cf_render_to cf_app_draw_onto_screen
 */
CF_API void CF_CALL cf_draw_sprite_9_slice(const CF_Sprite* sprite);

/**
 * @function cf_draw_sprite_9_slice_tiled
 * @category draw
 * @brief    Draws a sprite using 9-slice; the top, left, right and bottom sides are tiled.
 * @param    sprite  The sprite. Works with aseprite sprites (center from .ase slices), easy sprites, and premade sprites.
 * @remarks  If no center patch is defined this falls back to `cf_draw_sprite`. For easy sprites set the center patch with `cf_sprite_set_center_patch`.
 * @related  cf_draw_sprite cf_draw_sprite_9_slice cf_draw_sprite_9_slice_tiled cf_sprite_set_center_patch cf_draw_quad cf_render_to cf_app_draw_onto_screen
 */
CF_API void CF_CALL cf_draw_sprite_9_slice_tiled(const CF_Sprite* sprite);

/**
 * @function cf_draw_prefetch
 * @category draw
 * @brief    Prefetches a sprite.
 * @param    sprite     The sprite.
 * @remarks  This function ensures the sprite is fully loaded into memory without actually rendering anything.
 *           This is a good way to avoid disk io at inconvenient times.
 * @related  cf_draw_sprite cf_draw_quad cf_render_to cf_app_draw_onto_screen
 */
CF_API void CF_CALL cf_draw_prefetch(const CF_Sprite* sprite);

/**
 * @function cf_draw_quad
 * @category draw
 * @brief    Draws a quad wireframe.
 * @param    bb         The AABB (Axis-Aligned Bounding Box) to draw a quad over.
 * @param    thickness  The thickness of each line to draw.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  Shapes keep the extent you ask for: a 100x40 box with rounding 8 stays 100x40 with rounded
 *           corners, and rounding is clamped to half the shortest side (where a square becomes a circle).
 *           The line runs inward from the edge, so the whole stroke lies within `bb`.
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_API void CF_CALL cf_draw_quad(CF_Aabb bb, float thickness, float rounding);

/**
 * @function cf_draw_quad2
 * @category draw
 * @brief    Draws a quad wireframe.
 * @param    p0         A corner of the quad.
 * @param    p1         A corner of the quad.
 * @param    p2         A corner of the quad.
 * @param    p3         A corner of the quad.
 * @param    thickness  The thickness of each line to draw.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  All points `p0` through `p3` are encouraged to be in counter-clockwise order.
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_API void CF_CALL cf_draw_quad2(CF_V2 p0, CF_V2 p1, CF_V2 p2, CF_V2 p3, float thickness, float rounding);

/**
 * @function cf_draw_quad_fill
 * @category draw
 * @brief    Draws a quad.
 * @param    bb         The AABB (Axis-Aligned Bounding Box) to draw a quad over.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_API void CF_CALL cf_draw_quad_fill(CF_Aabb bb, float rounding);

/**
 * @function cf_draw_quad_fill2
 * @category draw
 * @brief    Draws a quad.
 * @param    p0         A corner of the quad.
 * @param    p1         A corner of the quad.
 * @param    p2         A corner of the quad.
 * @param    p3         A corner of the quad.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  All points `p0` through `p3` are encouraged to be in counter-clockwise order.
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_API void CF_CALL cf_draw_quad_fill2(CF_V2 p0, CF_V2 p1, CF_V2 p2, CF_V2 p3, float rounding);

/**
 * @function cf_draw_box
 * @category draw
 * @brief    Draws a quad wireframe.
 * @param    bb         The AABB (Axis-Aligned Bounding Box) to draw a quad over.
 * @param    thickness  The thickness of each line to draw.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  This is an alias for `cf_draw_quad`
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_INLINE void cf_draw_box(CF_Aabb bb, float thickness, float rounding) { cf_draw_quad(bb, thickness, rounding); }

/**
 * @function cf_draw_box_rounded
 * @category draw
 * @brief    Draws a quad wireframe with rounded corners.
 * @param    bb         The AABB (Axis-Aligned Bounding Box) to draw a quad over.
 * @param    thickness  The thickness of each line to draw.
 * @param    radius     The radius to use for rounding.
 * @deprecated Use cf_draw_box instead.
 * @related  cf_draw_box cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_INLINE void cf_draw_box_rounded(CF_Aabb bb, float thickness, float radius) { cf_draw_box(bb, thickness, radius); }

/**
 * @function cf_draw_box2
 * @category draw
 * @brief    Draws a quad wireframe.
 * @param    p0         A corner of the quad.
 * @param    p1         A corner of the quad.
 * @param    p2         A corner of the quad.
 * @param    p3         A corner of the quad.
 * @param    thickness  The thickness of each line to draw.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  All points `p0` through `p3` are encouraged to be in counter-clockwise order. This is an alias for `cf_draw_quad2`
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_INLINE void cf_draw_box2(CF_V2 p0, CF_V2 p1, CF_V2 p2, CF_V2 p3, float thickness, float rounding) { cf_draw_quad2(p0, p1, p2, p3, thickness,  rounding); }

/**
 * @function cf_draw_box_fill
 * @category draw
 * @brief    Draws a quad.
 * @param    bb         The AABB (Axis-Aligned Bounding Box) to draw a quad over.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  This is an alias for `cf_draw_quad_fill`
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_INLINE void cf_draw_box_fill(CF_Aabb bb, float rounding) { cf_draw_quad_fill(bb, rounding); }

/**
 * @function cf_draw_box_fill2
 * @category draw
 * @brief    Draws a quad.
 * @param    p0         A corner of the quad.
 * @param    p1         A corner of the quad.
 * @param    p2         A corner of the quad.
 * @param    p3         A corner of the quad.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  All points `p0` through `p3` are encouraged to be in counter-clockwise order. This is an alias for `cf_draw_quad_fill2`
 * @related  cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_INLINE void cf_draw_box_fill2(CF_V2 p0, CF_V2 p1, CF_V2 p2, CF_V2 p3, float rounding) { cf_draw_quad_fill2(p0, p1, p2, p3, rounding); }

/**
 * @function cf_draw_box_rounded_fill
 * @category draw
 * @brief    Draws a quad with rounded corners.
 * @param    bb         The AABB (Axis-Aligned Bounding Box) to draw a quad over.
 * @param    radius     The radius to use for rounding.
 * @deprecated Use cf_draw_box_fill instead.
 * @related  cf_draw_box_fill cf_draw_quad cf_draw_quad2 cf_draw_quad_fill cf_draw_quad_fill2
 */
CF_INLINE void cf_draw_box_rounded_fill(CF_Aabb bb, float radius) { cf_draw_box_fill(bb, radius); }

/**
 * @function cf_draw_circle
 * @category draw
 * @brief    Draws a circle wireframe.
 * @param    circle     The circle.
 * @param    thickness  The thickness of each line to draw.
 * @remarks  The ring runs inward from the radius, so the whole stroke lies within the circle.
 * @related  cf_draw_circle cf_draw_circle2 cf_draw_circle_fill cf_draw_circle_fill2
 */
CF_API void CF_CALL cf_draw_circle(CF_Circle circle, float thickness);

/**
 * @function cf_draw_circle2
 * @category draw
 * @brief    Draws a circle wireframe.
 * @param    p          Center of the circle.
 * @param    r          Radius of the circle.
 * @param    thickness  The thickness of each line to draw.
 * @remarks  The ring runs inward from the radius, so the whole stroke lies within the circle.
 * @related  cf_draw_circle cf_draw_circle2 cf_draw_circle_fill cf_draw_circle_fill2
 */
CF_API void CF_CALL cf_draw_circle2(CF_V2 p, float r, float thickness);

/**
 * @function cf_draw_circle_fill
 * @category draw
 * @brief    Draws a circle.
 * @param    circle     The circle.
 * @related  cf_draw_circle cf_draw_circle2 cf_draw_circle_fill cf_draw_circle_fill2
 */
CF_API void CF_CALL cf_draw_circle_fill(CF_Circle circle);

/**
 * @function cf_draw_circle_fill2
 * @category draw
 * @brief    Draws a circle.
 * @param    p          Center of the circle.
 * @param    r          Radius of the circle.
 * @related  cf_draw_circle cf_draw_circle2 cf_draw_circle_fill cf_draw_circle_fill2
 */
CF_API void CF_CALL cf_draw_circle_fill2(CF_V2 p, float r);

/**
 * @function cf_draw_capsule
 * @category draw
 * @brief    Draws a capsule wireframe.
 * @param    capsule    The capsule.
 * @param    thickness  The thickness of each line to draw.
 * @related  cf_draw_capsule cf_draw_capsule2 cf_draw_capsule_fill cf_draw_capsule_fill2
 */
CF_API void CF_CALL cf_draw_capsule(CF_Capsule capsule, float thickness);

/**
 * @function cf_draw_capsule2
 * @category draw
 * @brief    Draws a capsule wireframe.
 * @param    p0         An endpoint of the interior line-segment of the capsule (the center of one end-cap).
 * @param    p1         An endpoint of the interior line-segment of the capsule (the center of one end-cap).
 * @param    r          Radius of the capsule.
 * @param    thickness  The thickness of each line to draw.
 * @related  cf_draw_capsule cf_draw_capsule2 cf_draw_capsule_fill cf_draw_capsule_fill2
 */
CF_API void CF_CALL cf_draw_capsule2(CF_V2 p0, CF_V2 p1, float r, float thickness);

/**
 * @function cf_draw_capsule_fill
 * @category draw
 * @brief    Draws a capsule.
 * @param    capsule    The capsule.
 * @related  cf_draw_capsule cf_draw_capsule2 cf_draw_capsule_fill cf_draw_capsule_fill2
 */
CF_API void CF_CALL cf_draw_capsule_fill(CF_Capsule capsule);

/**
 * @function cf_draw_capsule_fill2
 * @category draw
 * @brief    Draws a capsule.
 * @param    p0         An endpoint of the interior line-segment of the capsule (the center of one end-cap).
 * @param    p1         An endpoint of the interior line-segment of the capsule (the center of one end-cap).
 * @param    r          Radius of the capsule.
 * @related  cf_draw_capsule cf_draw_capsule2 cf_draw_capsule_fill cf_draw_capsule_fill2
 */
CF_API void CF_CALL cf_draw_capsule_fill2(CF_V2 p0, CF_V2 p1, float r);

/**
 * @function cf_draw_tri
 * @category draw
 * @brief    Draws a triangle wireframe.
 * @param    p0         A corner of the triangle.
 * @param    p1         A corner of the triangle.
 * @param    p2         A corner of the triangle.
 * @param    thickness  The thickness of each line to draw.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  Rounding is clamped to the inscribed circle's radius, where the triangle becomes that circle.
 *           The line runs inward from the edges, so the whole stroke lies within the triangle.
 * @related  cf_draw_tri cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_tri(CF_V2 p0, CF_V2 p1, CF_V2 p2, float thickness, float rounding);

/**
 * @function cf_draw_tri_fill
 * @category draw
 * @brief    Draws a triangle.
 * @param    p0         A corner of the triangle.
 * @param    p1         A corner of the triangle.
 * @param    p2         A corner of the triangle.
 * @param    rounding   Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  Rounding is clamped to the inscribed circle's radius, where the triangle becomes that circle.
 * @related  cf_draw_tri cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_tri_fill(CF_V2 p0, CF_V2 p1, CF_V2 p2, float rounding);

/**
 * @function cf_draw_line
 * @category draw
 * @brief    Draws a line.
 * @param    p0         An endpoint of the line.
 * @param    p1         An endpoint of the line.
 * @param    thickness  The thickness of the line to draw.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow cf_draw_polygon_fill
 */
CF_API void CF_CALL cf_draw_line(CF_V2 p0, CF_V2 p1, float thickness);

/**
 * @function cf_draw_polyline
 * @category draw
 * @brief    Draws a chain of connected line segments.
 * @param    points       An array of line segment endpoints.
 * @param    count        The number of points in the polyline.
 * @param    thickness    The thickness of the line to draw.
 * @param    loop         True to connect the first and last point to form a loop. False otherwise.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow cf_draw_polygon_fill
 */
CF_API void CF_CALL cf_draw_polyline(const CF_V2* points, int count, float thickness, bool loop);

/**
 * @function cf_draw_polygon_fill
 * @category draw
 * @brief    Draws a filled polygon.
 * @param    points       An array of points to define the polygon surface.
 * @param    count        The number of points in the polygon.
 * @param    rounding     Corner radius in world units. The shape keeps its extent, clamped to what it can hold.
 * @remarks  This function has a hard-limit of up to 8 points. On a convex polygon rounding is clamped to the
 *           inscribed circle's radius; at that limit the polygon becomes a circle or, for an elongated shape,
 *           a capsule. On a concave polygon only the outward-pointing corners round -- inward-pointing ones
 *           stay sharp -- and rounding is clamped where the shortest edge would vanish, so large values are
 *           approximate.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow cf_draw_polygon_fill cf_draw_polygon_fill_simple
 */
CF_API void CF_CALL cf_draw_polygon_fill(const CF_V2* points, int count, float rounding);

/**
 * @function cf_draw_polygon_fill_simple
 * @category draw
 * @brief    Draws a filled polygon.
 * @param    points       An array of points to define the polygon surface.
 * @param    count        The number of points in the polygon.
 * @remarks  Unlike `cf_draw_polygon_fill`, this function can render a higher number of vertices than 8. However, the polygon
 *           must be a _simple polygon_, meaning no self-intersections are allowed, no duplicate or overlapping vertices are
 *           allowed, and other features like rounding or antialias can not be applied. This function simply converts your
 *           polygon and renders a series of triangles under the hood. Please be sure to submit your vertices in CCW order.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow cf_draw_polygon_fill cf_draw_polygon_fill_simple
 */
CF_API void CF_CALL cf_draw_polygon_fill_simple(const CF_V2* points, int count);

/**
 * @function cf_draw_bezier_line
 * @category draw
 * @brief    Draws line segments over a quadratic bezier line.
 * @param    a          The starting point.
 * @param    c0         A bezier control point.
 * @param    b          The end point.
 * @param    thickness  The thickness of the line to draw.
 * @param    iters      The number of lines used to draw the bezier spline.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow
 */
CF_API void CF_CALL cf_draw_bezier_line(CF_V2 a, CF_V2 c0, CF_V2 b, int iters, float thickness);

/**
 * @function cf_draw_bezier_line2
 * @category draw
 * @brief    Draws line segments over a cubic bezier line.
 * @param    a          The starting point.
 * @param    c0         A bezier control point.
 * @param    c1         A bezier control point.
 * @param    b          The end point.
 * @param    thickness  The thickness of the line to draw.
 * @param    iters      The number of lines used to draw the bezier spline.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow
 */
CF_API void CF_CALL cf_draw_bezier_line2(CF_V2 a, CF_V2 c0, CF_V2 c1, CF_V2 b, int iters, float thickness);

/**
 * @struct   CF_DrawPath
 * @category draw
 * @brief    A baked vector path of Bezier curves, for filled or stroked rendering.
 * @remarks  Built once with `cf_draw_path_begin` + `cf_draw_path_end`, then drawn any number of
 *           times with `cf_draw_path_fill` or `cf_draw_path`. Paths render per-pixel from their
 *           curves (the same machinery as curve text): resolution-independent under any zoom or
 *           rotation, exact antialiasing, and true curved strokes. Multiple contours are supported;
 *           holes follow the nonzero winding rule (wind inner contours opposite the outer).
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_end cf_draw_path_fill cf_draw_path cf_destroy_path
 */
typedef struct CF_DrawPath { uint64_t id; } CF_DrawPath;
// @end

/**
 * @function cf_draw_path_begin
 * @category draw
 * @brief    Begins building a vector path.
 * @remarks  Follow with `cf_draw_path_move_to`, `cf_draw_path_line_to`, `cf_draw_path_quad_to`,
 *           `cf_draw_path_cubic_to`, and `cf_draw_path_close`, then bake with `cf_draw_path_end`.
 *           Contours close automatically at `cf_draw_path_move_to`/`cf_draw_path_end` (fills
 *           require closed contours).
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_move_to cf_draw_path_line_to cf_draw_path_quad_to cf_draw_path_cubic_to cf_draw_path_close cf_draw_path_end
 */
CF_API void CF_CALL cf_draw_path_begin(void);

/**
 * @function cf_draw_path_move_to
 * @category draw
 * @brief    Starts a new contour at `p`, closing any open contour.
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_move_to cf_draw_path_line_to cf_draw_path_quad_to cf_draw_path_cubic_to cf_draw_path_close cf_draw_path_end
 */
CF_API void CF_CALL cf_draw_path_move_to(CF_V2 p);

/**
 * @function cf_draw_path_line_to
 * @category draw
 * @brief    Adds a straight line from the pen to `p`.
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_move_to cf_draw_path_line_to cf_draw_path_quad_to cf_draw_path_cubic_to cf_draw_path_close cf_draw_path_end
 */
CF_API void CF_CALL cf_draw_path_line_to(CF_V2 p);

/**
 * @function cf_draw_path_quad_to
 * @category draw
 * @brief    Adds a quadratic Bezier from the pen to `p` with control point `c`.
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_move_to cf_draw_path_line_to cf_draw_path_quad_to cf_draw_path_cubic_to cf_draw_path_close cf_draw_path_end
 */
CF_API void CF_CALL cf_draw_path_quad_to(CF_V2 c, CF_V2 p);

/**
 * @function cf_draw_path_cubic_to
 * @category draw
 * @brief    Adds a cubic Bezier from the pen to `p` with control points `c0` and `c1`.
 * @remarks  Cubics are approximated by quadratics internally (visually exact at any sane zoom).
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_move_to cf_draw_path_line_to cf_draw_path_quad_to cf_draw_path_cubic_to cf_draw_path_close cf_draw_path_end
 */
CF_API void CF_CALL cf_draw_path_cubic_to(CF_V2 c0, CF_V2 c1, CF_V2 p);

/**
 * @function cf_draw_path_close
 * @category draw
 * @brief    Closes the current contour with a straight line back to its start.
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_move_to cf_draw_path_line_to cf_draw_path_quad_to cf_draw_path_cubic_to cf_draw_path_close cf_draw_path_end
 */
CF_API void CF_CALL cf_draw_path_close(void);

/**
 * @function cf_draw_path_end
 * @category draw
 * @brief    Bakes the path built since `cf_draw_path_begin` and returns its handle.
 * @remarks  Baking encodes the curves into a small texture block cached for the path's lifetime.
 *           An empty path returns id 0 (drawing it is a no-op). Free with `cf_destroy_path`.
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_end cf_draw_path_fill cf_draw_path cf_destroy_path
 */
CF_API CF_DrawPath CF_CALL cf_draw_path_end(void);

/**
 * @function cf_draw_path_fill
 * @category draw
 * @brief    Draws a filled vector path under the current draw transform and color.
 * @remarks  Fills by the nonzero winding rule; holes come from opposite-wound inner contours.
 * @related  CF_DrawPath cf_draw_path_fill cf_draw_path cf_destroy_path
 */
CF_API void CF_CALL cf_draw_path_fill(CF_DrawPath path);

/**
 * @function cf_draw_path
 * @category draw
 * @brief    Draws a vector path as a stroked outline of the given thickness.
 * @related  CF_DrawPath cf_draw_path_fill cf_draw_path cf_destroy_path
 */
CF_API void CF_CALL cf_draw_path(CF_DrawPath path, float thickness);

/**
 * @function cf_destroy_path
 * @category draw
 * @brief    Frees a baked vector path.
 * @related  CF_DrawPath cf_draw_path_begin cf_draw_path_end cf_draw_path_fill cf_draw_path
 */
CF_API void CF_CALL cf_destroy_path(CF_DrawPath path);

/**
 * @struct   CF_DrawList
 * @category draw
 * @brief    A retained list of recorded draw calls, replayable each frame for ~zero CPU cost.
 * @remarks  CF is immediate-mode: every frame normally re-records everything. A draw list captures
 *           a static snapshot once -- shapes, sprites, text, paths, along with their layers,
 *           colors, and transforms -- and replays it under the current camera with a single call.
 *           Static content (tilemaps, level geometry, UI chrome, backgrounds) skips all of its
 *           per-frame record cost: no transform math, no text layout, no per-object draw calls.
 * @related  CF_DrawList cf_make_draw_list cf_draw_list_begin cf_draw_list_end cf_draw_list cf_destroy_draw_list
 */
typedef struct CF_DrawList { uint64_t id; } CF_DrawList;
// @end

/**
 * @function cf_make_draw_list
 * @category draw
 * @brief    Creates an empty draw list. Fill it with `cf_draw_list_begin`/`cf_draw_list_end`.
 * @remarks  Draw lists record 3d mesh submissions (`cf_draw3d_mesh`) alongside 2d drawing; mesh recordings additionally bake into instanced draws -- see the DRAW LISTS section of cute_draw3d.h.
 * @related  CF_DrawList cf_make_draw_list cf_draw_list_begin cf_draw_list_end cf_draw_list cf_destroy_draw_list cf_draw3d_mesh
 */
CF_API CF_DrawList CF_CALL cf_make_draw_list(void);

/**
 * @function cf_draw_list_begin
 * @category draw
 * @brief    Starts recording draw calls into a list, replacing its previous contents.
 * @remarks  Recording happens in list-local space: the camera resets to identity for the duration,
 *           and `cf_draw_list` composes the then-current transform onto the recording at replay.
 *           Layers are list-local too: they record relative to the layer that is current when
 *           recording begins, and replay offsets them onto the then-current layer.
 *           The render state follows closure rules: one pushed inside the recording
 *           (`cf_draw_push_render_state`, or `cf_draw3d_push_render_state` for meshes) records
 *           frozen, even when equal to the current one; draws recorded without one bind the render
 *           state that is pushed when `cf_draw_list` replays them.
 *           Text records a static snapshot (animated text effects freeze at record time). Canvas
 *           blits (`cf_draw_canvas`) cannot be recorded. End with `cf_draw_list_end`.
 * @related  CF_DrawList cf_make_draw_list cf_draw_list_begin cf_draw_list_end cf_draw_list cf_destroy_draw_list
 */
CF_API void CF_CALL cf_draw_list_begin(CF_DrawList list);

/**
 * @function cf_draw_list_end
 * @category draw
 * @brief    Stops recording and bakes the recorded draw calls into the list.
 * @remarks  The bake snapshots every captured UNIFORM's bytes -- replays rebind the frozen
 *           values. The visible consequence: uniform-driven skinning recorded into a list
 *           replays one frozen pose forever. Animated skinning inside lists uses the
 *           storage-buffer pattern instead (`cf_draw3d_set_vs_storage_buffers`): the bake
 *           captures the buffer HANDLE while its contents stay live, so updating the palette
 *           each frame animates replayed characters normally.
 * @related  CF_DrawList cf_make_draw_list cf_draw_list_begin cf_draw_list_end cf_draw_list cf_destroy_draw_list
 */
CF_API void CF_CALL cf_draw_list_end(void);

/**
 * @function cf_draw_list
 * @category draw
 * @brief    Replays a recorded draw list under the current draw transform.
 * @remarks  May be called any number of times per frame (each replay is independent), and lists
 *           may replay inside another list's recording to compose them. The recording replays
 *           relative to the current layer. Wrap `cf_draw_list` in `cf_draw_push_layer`/`cf_draw_pop_layer`
 *           to send the same recording to different layers. Do not destroy a list
 *           before the frame that replays it finishes rendering. Known limitation: a 3d mesh
 *           replay recorded INSIDE another list keeps its own baked instance data but folds the
 *           recording-time transform into the captured camera rather than the instances, so the
 *           outer list's bake grouping sees the inner meshes in their original local space --
 *           compose nested 3d lists with the same transform they were recorded under.
 * @related  CF_DrawList cf_make_draw_list cf_draw_list_begin cf_draw_list_end cf_draw_list cf_destroy_draw_list cf_draw_push_layer cf_render_layers_to
 */
CF_API void CF_CALL cf_draw_list(CF_DrawList list);

/**
 * @function cf_destroy_draw_list
 * @category draw
 * @brief    Frees a draw list.
 * @related  CF_DrawList cf_make_draw_list cf_draw_list_begin cf_draw_list_end cf_draw_list cf_destroy_draw_list
 */
CF_API void CF_CALL cf_destroy_draw_list(CF_DrawList list);

/**
 * @function cf_draw_arrow
 * @category draw
 * @brief    Draws an arrow.
 * @param    a            The starting point.
 * @param    b            The end point.
 * @param    thickness    The thickness of the line to draw.
 * @param    arrow_width  The width of the arrow to draw.
 * @remarks  The arrow renders as a single SDF (shaft and head unioned together), so it blends
 *           correctly even when drawn with transparency.
 * @related  cf_draw_line cf_draw_polyline cf_draw_bezier_line cf_draw_bezier_line2 cf_draw_arrow
 */
CF_API void CF_CALL cf_draw_arrow(CF_V2 a, CF_V2 b, float thickness, float arrow_width);

/**
 * @struct   CF_CustomShape
 * @category draw
 * @brief    An opaque handle to a user-registered SDF shape. See `cf_make_custom_shape`.
 * @related  cf_make_custom_shape cf_draw_custom_shape cf_draw_custom_shape_fill
 */
typedef struct CF_CustomShape { uint32_t id; } CF_CustomShape;
// @end

/**
 * @function cf_make_custom_shape
 * @category draw
 * @brief    Registers a custom SDF shape with the renderer.
 * @param    sdf_src  GLSL snippet defining `float sdf(vec2 p, ShapeParams s)`.
 * @return   A handle to draw with via `cf_draw_custom_shape` or `cf_draw_custom_shape_fill`.
 *           A zero id means registration failed (compile error, or unsupported backend).
 * @remarks  The snippet defines a signed field over world-space point `p`: negative inside, positive
 *           outside, and zero on the shape's surface. A true distance is the natural choice, but any
 *           field whose zero crossing is the shape works -- warped, scaled, smoothly blended, or
 *           metaball-style fields included. `ShapeParams` carries
 *           the 16 floats passed at draw time as eight `vec2`s named `a` through `h`, plus a
 *           `vec4 attributes` from `cf_draw_push_vertex_attributes`. The builtin distance helpers
 *           (`distance_box`, `distance_segment`, `distance_triangle`, `distance_polygon`,
 *           `distance_arrow`) are available, so most shapes are a few `min`/`max` combinators:
 *
 *           ```glsl
 *           // params: a = center, b.x = radius
 *           float sdf(vec2 p, ShapeParams s)
 *           {
 *               return length(p - s.a) - s.b.x;
 *           }
 *           ```
 *
 *           The edge is antialiased from the field's local slope, so it stays one aa width wide
 *           whatever the field's scale. Stroke thickness is measured the same way, which is accurate
 *           for strokes thin relative to the field's curvature. The renderer culls custom shapes only by the bounds passed
 *           at draw time, which must contain the whole shape. All registered shapes batch together
 *           with builtin shapes, sprites, and text -- no extra draw calls or pipeline switches.
 *           Antialiasing, stroked outlines, colors, and all draw state apply automatically.
 *
 *           Register shapes once at init time (each registration recompiles the renderer's
 *           internal shaders), and before creating any custom draw shaders. Requires runtime
 *           shader compilation and a compute-capable backend.
 * @related  CF_CustomShape cf_draw_custom_shape cf_draw_custom_shape_fill cf_draw_push_vertex_attributes
 */
CF_API CF_CustomShape CF_CALL cf_make_custom_shape(const char* sdf_src);

/**
 * @function cf_draw_custom_shape
 * @category draw
 * @brief    Draws the outline of a registered custom SDF shape.
 * @param    shape        The shape from `cf_make_custom_shape`.
 * @param    bounds       World-space bounds containing the whole shape (the renderer pads for
 *                        stroke and antialias). Nothing outside them is drawn.
 * @param    thickness    The thickness of the outline stroke.
 * @param    params       Up to 16 floats delivered to the sdf as `ShapeParams` (a.x, a.y, b.x, ...).
 * @param    param_count  Number of floats in `params`.
 * @remarks  Unlike the built-in closed shapes, the stroke straddles the sdf's zero isoline (half the
 *           thickness on each side): a user sdf may be unsigned, with no inside for the stroke to run into.
 * @related  CF_CustomShape cf_make_custom_shape cf_draw_custom_shape_fill
 */
CF_API void CF_CALL cf_draw_custom_shape(CF_CustomShape shape, CF_Aabb bounds, float thickness, const float* params, int param_count);

/**
 * @function cf_draw_custom_shape_fill
 * @category draw
 * @brief    Draws a filled registered custom SDF shape.
 * @param    shape        The shape from `cf_make_custom_shape`.
 * @param    bounds       World-space bounds containing the whole shape (the renderer pads for
 *                        antialias). Nothing outside them is drawn.
 * @param    params       Up to 16 floats delivered to the sdf as `ShapeParams` (a.x, a.y, b.x, ...).
 * @param    param_count  Number of floats in `params`.
 * @remarks  The shape is the region where the sdf is negative; its edge is antialiased from the
 *           field's local slope, so the field need not be a true distance.
 * @related  CF_CustomShape cf_make_custom_shape cf_draw_custom_shape
 */
CF_API void CF_CALL cf_draw_custom_shape_fill(CF_CustomShape shape, CF_Aabb bounds, const float* params, int param_count);

/**
 * @enum     CF_ShapeOp
 * @category draw
 * @brief    Boolean operators for composing shapes inside a shape group. See `cf_draw_shape_group_begin`.
 * @related  CF_ShapeOp cf_draw_shape_group_begin cf_draw_shape_group_op cf_draw_shape_group_end
 */
#define CF_SHAPE_OP_DEFS \
	/* @entry Add the shape to the composite (SDF min). */                    \
	CF_ENUM(SHAPE_OP_UNION,     0)                                            \
	/* @entry Carve the shape out of the composite (SDF max(a, -b)). */       \
	CF_ENUM(SHAPE_OP_SUBTRACT,  1)                                            \
	/* @entry Keep only the overlap with the composite (SDF max). */          \
	CF_ENUM(SHAPE_OP_INTERSECT, 2)                                            \
	/* @end */

typedef enum CF_ShapeOp
{
#define CF_ENUM(K, V) CF_##K = V,
	CF_SHAPE_OP_DEFS
#undef CF_ENUM
} CF_ShapeOp;

/**
 * @function cf_draw_shape_group_begin
 * @category draw
 * @brief    Begins a shape group: subsequent SDF shape calls compose with boolean ops into ONE shape.
 * @remarks  Between begin and `cf_draw_shape_group_end` (or `cf_draw_shape_group_end_stroked`), calls like
 *           `cf_draw_circle_fill`, `cf_draw_quad_fill`, `cf_draw_tri_fill`, `cf_draw_polygon_fill`,
 *           `cf_draw_capsule_fill`, `cf_draw_line`, `cf_draw_arrow`, and `cf_draw_custom_shape_fill` record
 *           operands instead of drawing. The first operand is the base; each following operand folds in with
 *           the op set by `cf_draw_shape_group_op` (union by default). The composite renders as a single
 *           command with a single distance field, which means: translucent composites blend exactly once (no
 *           double-blend at overlaps), and the *whole composite* can be outlined via
 *           `cf_draw_shape_group_end_stroked` -- impossible with stacked separate draws.
 *
 *           A crescent moon in three lines:
 *
 *           ```cpp
 *           cf_draw_shape_group_begin();
 *           cf_draw_circle_fill2(cf_v2(0, 0), 70);
 *           cf_draw_shape_group_op(CF_SHAPE_OP_SUBTRACT, 0);
 *           cf_draw_circle_fill2(cf_v2(-32, 18), 62);
 *           cf_draw_shape_group_end();
 *           ```
 *
 *           Colors and per-operand strokes of the operand calls are ignored -- the composite takes the draw
 *           state (color, antialias, layer) at end() time. Sprites, text, and polylines do not join groups
 *           (they have no single distance function) and draw normally. Do not change the camera between
 *           begin and end. Bounds are computed automatically from the operands.
 * @related  CF_ShapeOp cf_draw_shape_group_op cf_draw_shape_group_end cf_draw_shape_group_end_stroked
 */
CF_API void CF_CALL cf_draw_shape_group_begin(void);

/**
 * @function cf_draw_shape_group_op
 * @category draw
 * @brief    Sets the boolean op (and optional smoothing) applied to subsequent operands in the current shape group.
 * @param    op         How following shapes fold into the composite. See `CF_ShapeOp`.
 * @param    smoothing  0 for hard edges, or a distance (world units) for smooth polynomial blending -- surfaces
 *                      within `smoothing` of each other melt together (great for organic/metaball looks).
 * @related  CF_ShapeOp cf_draw_shape_group_begin cf_draw_shape_group_end
 */
CF_API void CF_CALL cf_draw_shape_group_op(CF_ShapeOp op, float smoothing);

/**
 * @function cf_draw_shape_group_end
 * @category draw
 * @brief    Ends the current shape group and draws the filled composite as one shape.
 * @related  CF_ShapeOp cf_draw_shape_group_begin cf_draw_shape_group_op cf_draw_shape_group_end_stroked
 */
CF_API void CF_CALL cf_draw_shape_group_end(void);

/**
 * @function cf_draw_shape_group_end_stroked
 * @category draw
 * @brief    Ends the current shape group and draws the composite's outline at the given thickness.
 * @param    thickness  The stroke thickness.
 * @remarks  The outline traces the boundary of the boolean result itself -- e.g. the outline of a crescent,
 *           or of two smoothly-blended blobs, as one continuous stroke. Like every closed shape's stroke it
 *           runs inward from that boundary, so it never grows the composite.
 * @related  CF_ShapeOp cf_draw_shape_group_begin cf_draw_shape_group_op cf_draw_shape_group_end
 */
CF_API void CF_CALL cf_draw_shape_group_end_stroked(float thickness);

/**
 * @function cf_draw_push_layer
 * @category draw
 * @brief    Pushes a draw layer.
 * @param    layer      The layer.
 * @remarks  Draw layers are sorted before rendering. Lower numbers are rendered first, while larger numbers are rendered last.
 *           This can be used to pick which sprites/shapes should draw on top of each other.
 *           Layers are stream-structural state, so they also order 3d mesh submissions (`cf_draw3d_mesh`) against 2d drawing and each other.
 *           Each layer keeps its own command queue, so switching layers is cheap: draws recorded on the same layer batch
 *           together no matter how many times other layers were visited in between.
 * @related  cf_draw_push_layer cf_draw_pop_layer cf_draw_peek_layer cf_draw3d_mesh cf_draw_push_z
 */
CF_API void CF_CALL cf_draw_push_layer(int layer);

/**
 * @function cf_draw_pop_layer
 * @category draw
 * @brief    Pops and returns the last draw layer.
 * @remarks  Draw layers are sorted before rendering. Lower numbers are rendered first, while larger numbers are rendered last.
 *           This can be used to pick which sprites/shapes should draw on top of each other.
 * @related  cf_draw_push_layer cf_draw_pop_layer cf_draw_peek_layer
 */
CF_API int CF_CALL cf_draw_pop_layer(void);

/**
 * @function cf_draw_peek_layer
 * @category draw
 * @brief    Returns the last draw layer.
 * @remarks  Draw layers are sorted before rendering. Lower numbers are rendered first, while larger numbers are rendered last.
 *           This can be used to pick which sprites/shapes should draw on top of each other.
 * @related  cf_draw_push_layer cf_draw_pop_layer cf_draw_peek_layer
 */
CF_API int CF_CALL cf_draw_peek_layer(void);

/**
 * @function cf_draw_push_z
 * @category draw
 * @brief    Pushes a Z for subsequent 2d drawing, in world units, like positions.
 * @param    z          The world z. Higher is nearer the viewer, like higher layers draw on top.
 * @remarks  Z is the third axis of the 2d world: a 2d draw at (x, y) with Z pushed sits at world point (x, y, z).
 *           The 2d world is the 3d world's xy plane, so a 2d sprite at z = 3 and a 3d mesh at z = 3 sit at the
 *           same depth and occlude each other through the depth buffer. Z is view-aligned: it never moves or
 *           resizes a shape (the 2d camera doesn't change Z), it only sets the depth the shape tests and writes.
 *
 *           Depth comes from the 3d camera (`cf_draw3d_push_projection` and `cf_draw3d_push_view`) at the time
 *           of the draw, exactly as meshes are projected, so draw 2d with Z while the 3d camera is pushed. While no
 *           3d projection is pushed, Z maps onto a default range of -10000 to 10000 world units (clamped) and
 *           still orders 2d against 2d.
 *
 *           With no Z pushed, 2d drawing doesn't touch the depth buffer at all. Pushing any Z, even 0, opts
 *           sprites, shapes, text, custom shapes, shape groups, and draw lists into depth: they test with
 *           `CF_COMPARE_FUNCTION_LESS_THAN_OR_EQUAL` (or a depth test from `cf_draw_push_render_state`), and opaque
 *           draws also write depth. Opaque means full color and opacity under `CF_DRAW_BLEND_NORMAL` with no glow;
 *           opaque draws write depth only where their coverage is at least half (sprites cut at half alpha, shapes
 *           drop the outer half of their anti-aliased fringe), so an edge never punches a halo into what's drawn
 *           behind it later. Translucent draws test without writing, and keep layer and submission order among
 *           themselves -- draw them back to front. Layers still order draws as usual; depth decides occlusion among
 *           depth-tested draws.
 *
 *           Depth only exists on canvases made with `depth_stencil_enable`; elsewhere Z does nothing. Draws with Z
 *           always take the instanced path (the tiled path can't depth test). Draw lists record Z relative to the
 *           Z current at `cf_draw_list_begin` and add the Z current at `cf_draw_list` on replay, like layers, under
 *           the 3d camera live at replay. A custom draw shader (`cf_draw_push_shader`) has the last word on alpha,
 *           so its draws only test depth unless the pushed render state enables `depth_write_enabled`; then
 *           opaque draws write depth with the same half-coverage cut, applied to the shader's output. A draw
 *           shader that writes `gl_FragDepth` replaces the Z depth; read `gl_FragCoord.z` for the Z depth to
 *           offset from. Canvas blits (`cf_draw_canvas`) ignore Z.
 * @related  cf_draw_push_z cf_draw_pop_z cf_draw_peek_z cf_draw_push_layer cf_draw3d_push_projection cf_draw3d_push_view
 */
CF_API void CF_CALL cf_draw_push_z(float z);

/**
 * @function cf_draw_pop_z
 * @category draw
 * @brief    Pops and returns the last Z, in world units, like positions.
 * @remarks  Popping the last pushed Z returns 2d drawing to no depth at all. See `cf_draw_push_z`.
 * @related  cf_draw_push_z cf_draw_pop_z cf_draw_peek_z
 */
CF_API float CF_CALL cf_draw_pop_z(void);

/**
 * @function cf_draw_peek_z
 * @category draw
 * @brief    Returns the last Z, in world units, like positions. 0 when no Z is pushed.
 * @remarks  See `cf_draw_push_z`.
 * @related  cf_draw_push_z cf_draw_pop_z cf_draw_peek_z
 */
CF_API float CF_CALL cf_draw_peek_z(void);

/**
 * @function cf_draw_push_color
 * @category draw
 * @brief    Pushes a draw color.
 * @param    c          The color.
 * @remarks  Various draw functions do not specify a color. In these cases, the last color pushed will be used.
 * @related  cf_draw_push_color cf_draw_pop_color cf_draw_peek_color
 */
CF_API void CF_CALL cf_draw_push_color(CF_Color c);

/**
 * @function cf_draw_pop_color
 * @category draw
 * @brief    Pops and returns the last draw color.
 * @remarks  Various draw functions do not specify a color. In these cases, the last color pushed will be used.
 * @related  cf_draw_push_color cf_draw_pop_color cf_draw_peek_color
 */
CF_API CF_Color CF_CALL cf_draw_pop_color(void);

/**
 * @function cf_draw_peek_color
 * @category draw
 * @brief    Returns the last draw color.
 * @remarks  Various draw functions do not specify a color. In these cases, the last color pushed will be used.
 * @related  cf_draw_push_color cf_draw_pop_color cf_draw_peek_color
 */
CF_API CF_Color CF_CALL cf_draw_peek_color(void);

/**
 * @function cf_draw_push_dash
 * @category draw
 * @brief    Pushes a dash pattern for subsequent stroke drawing.
 * @param    on_length   Length of each dash in world units.
 * @param    off_length  Length of each gap in world units.
 * @param    phase       Offset into the pattern in world units -- animate for marching ants.
 * @remarks  Applies to lines (`cf_draw_line`), polylines (dashes flow unbroken through the
 *           joints), and circle outlines (`cf_draw_circle`, dashed along the ring; the pattern
 *           wraps at the seam unless `on_length + off_length` divides the circumference evenly).
 *           Each dash gets round caps and the usual anti-aliasing. An `on_length` of zero (the
 *           default) draws solid strokes. Filled shapes ignore the dash stack. This is the 2d
 *           analog of `cf_draw3d_push_dash`.
 * @related  cf_draw_pop_dash cf_draw_line cf_draw_polyline cf_draw_circle
 */
CF_API void CF_CALL cf_draw_push_dash(float on_length, float off_length, float phase);

/**
 * @function cf_draw_pop_dash
 * @category draw
 * @brief    Pops the last dash pattern pushed by `cf_draw_push_dash`.
 * @related  cf_draw_push_dash cf_draw_line cf_draw_polyline cf_draw_circle
 */
CF_API void CF_CALL cf_draw_pop_dash(void);

/**
 * @function cf_draw_push_outline
 * @category draw
 * @brief    Draws an outline around subsequent shapes.
 * @param    color  The outline color.
 * @param    width  Outline width in world units. Zero (the default) disables it.
 * @remarks  The outline is a band running `width` inward from the shape's edge, drawn *over* the
 *           shape like a CSS border over its background: the shape keeps its extent, and a
 *           translucent outline blends over the fill beneath it. On a stroked shape the band runs
 *           inward from both edges of the stroke. It comes straight out of the signed distance the
 *           shape already computes -- no second draw, no extra geometry, and it anti-aliases exactly
 *           like the shape does. Works on every SDF shape (circles, boxes, capsules, triangles,
 *           polygons, arrows, custom shapes, shape groups) and composes with `cf_draw_push_glow`.
 *           Sprites and text ignore it.
 * @related  cf_draw_pop_outline cf_draw_push_glow cf_draw_push_color
 */
CF_API void CF_CALL cf_draw_push_outline(CF_Color color, float width);

/**
 * @function cf_draw_pop_outline
 * @category draw
 * @brief    Pops the last outline pushed by `cf_draw_push_outline`.
 * @related  cf_draw_push_outline cf_draw_push_glow
 */
CF_API void CF_CALL cf_draw_pop_outline(void);

/**
 * @function cf_draw_push_glow
 * @category draw
 * @brief    Draws a glow around subsequent shapes.
 * @param    color   The glow color. Its alpha scales the effect's strength.
 * @param    radius  How far the glow reaches past the shape, in world units. Zero (the default)
 *                   disables it.
 * @remarks  A smooth falloff radiating from the shape's edge, evaluated from the shape's own
 *           signed distance -- exact at any zoom, with no blur pass, no render target, and no
 *           blurry-sprite fakery. Drawn under both the outline and the shape, and the only thing CF
 *           draws for a shape that reaches past its extent. Coverage and tile
 *           binning grow to fit the radius automatically. Works on every SDF shape; sprites and
 *           text ignore it. For an additive neon look, pair it with `cf_draw_push_blend`.
 * @related  cf_draw_pop_glow cf_draw_push_outline cf_draw_push_blend
 */
CF_API void CF_CALL cf_draw_push_glow(CF_Color color, float radius);

/**
 * @function cf_draw_pop_glow
 * @category draw
 * @brief    Pops the last glow pushed by `cf_draw_push_glow`.
 * @related  cf_draw_push_glow cf_draw_push_outline
 */
CF_API void CF_CALL cf_draw_pop_glow(void);

/**
 * @function cf_draw_push_shape_aa
 * @category draw
 * @brief    Pushes the shape antialias scale.
 * @param    aa         Antialias scale. 0 turns off antialiasing, non-zero values enable antialiasing at that scale. Default is 1.5.
 * @remarks  Shape drawing functions can be drawn in antialiased mode, or in plain mode. Antialiasing is slightly slower,
 *           but looks much smoother. A larger number makes the borders of shapes blurrier. The number probably shouldn't
 *           be more than 2 or 3 for most cases. This only affects shapes, not text or sprites.
 * @related  cf_draw_push_shape_aa cf_draw_pop_shape_aa cf_draw_peek_shape_aa
 */
CF_API void CF_CALL cf_draw_push_shape_aa(float aa);

/**
 * @function cf_draw_pop_shape_aa
 * @category draw
 * @brief    Pops and returns the last shape antialias scale.
 * @remarks  Shape drawing functions can be drawn in antialiased mode, or in plain mode. Antialiasing is slightly slower,
 *           but looks much smoother. A larger number makes the borders of shapes blurrier. Default is 1.5, 0 turns off antialiasing.
 *           This only affects shapes, not text or sprites.
 * @related  cf_draw_push_shape_aa cf_draw_pop_shape_aa cf_draw_peek_shape_aa
 */
CF_API float CF_CALL cf_draw_pop_shape_aa(void);

/**
 * @function cf_draw_peek_shape_aa
 * @category draw
 * @brief    Returns the last shape antialias scale.
 * @remarks  Shape drawing functions can be drawn in antialiased mode, or in plain mode. Antialiasing is slightly slower,
 *           but looks much smoother. A larger number makes the borders of shapes blurrier. Default is 1.5, 0 turns off antialiasing.
 *           This only affects shapes, not text or sprites.
 * @related  cf_draw_push_shape_aa cf_draw_pop_shape_aa cf_draw_peek_shape_aa
 */
CF_API float CF_CALL cf_draw_peek_shape_aa(void);

/**
 * @function cf_draw_push_vertex_attributes
 * @category draw
 * @brief    Pushes a set of vertex attributes.
 * @remarks  Each attribute gets copied onto *all* the vertices for everything drawn thereafter. This is useful
 *           for custom shaders that want some extra bits of data sent to the fragment shader. If you want to
 * @related  cf_draw_push_vertex_attributes cf_draw_push_vertex_attributes2 cf_draw_pop_vertex_attributes cf_draw_peek_vertex_attributes
 */
CF_API void CF_CALL cf_draw_push_vertex_attributes(float r, float g, float b, float a);

/**
 * @function cf_draw_push_vertex_attributes2
 * @category draw
 * @brief    Pushes a set of vertex attributes.
 * @remarks  Each attribute gets copied onto *all* the vertices for everything drawn thereafter. This is useful
 *           for custom shaders that want some extra bits of data sent to the fragment shader. If you want to
 * @related  cf_draw_push_vertex_attributes cf_draw_push_vertex_attributes2 cf_draw_pop_vertex_attributes cf_draw_peek_vertex_attributes
 */
CF_API void CF_CALL cf_draw_push_vertex_attributes2(CF_Color attributes);

/**
 * @function cf_draw_pop_vertex_attributes
 * @category draw
 * @brief    Pops the current vertex attribute state, restoring the previous state.
 * @related  cf_draw_push_vertex_attributes cf_draw_push_vertex_attributes2 cf_draw_pop_vertex_attributes cf_draw_peek_vertex_attributes
 */
CF_API CF_Color CF_CALL cf_draw_pop_vertex_attributes(void);

/**
 * @function cf_draw_peek_vertex_attributes
 * @category draw
 * @brief    Returns the current vertex attribute state.
 * @related  cf_draw_push_vertex_attributes cf_draw_push_vertex_attributes2 cf_draw_pop_vertex_attributes cf_draw_peek_vertex_attributes
 */
CF_API CF_Color CF_CALL cf_draw_peek_vertex_attributes(void);

/**
 * @function cf_draw_push_tri_colors
 * @category draw
 * @brief    Pushes per-vertex colors for triangle drawing.
 * @param    c0          Color for the first vertex (p0).
 * @param    c1          Color for the second vertex (p1).
 * @param    c2          Color for the third vertex (p2).
 * @remarks  When active, triangles drawn with `cf_draw_tri_fill` will interpolate colors
 *           across the triangle surface between c0, c1, and c2 at vertices p0, p1, and p2.
 *           This only works when rounding is 0 and antialiasing is disabled.
 * @related  cf_draw_push_tri_colors cf_draw_pop_tri_colors cf_draw_peek_tri_colors cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_push_tri_colors(CF_Color c0, CF_Color c1, CF_Color c2);

/**
 * @function cf_draw_pop_tri_colors
 * @category draw
 * @brief    Pops the per-vertex triangle color state.
 * @related  cf_draw_push_tri_colors cf_draw_pop_tri_colors cf_draw_peek_tri_colors cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_pop_tri_colors(void);

/**
 * @function cf_draw_peek_tri_colors
 * @category draw
 * @brief    Returns the current per-vertex triangle color state.
 * @param    c0          Output pointer for color of first vertex (can be NULL).
 * @param    c1          Output pointer for color of second vertex (can be NULL).
 * @param    c2          Output pointer for color of third vertex (can be NULL).
 * @related  cf_draw_push_tri_colors cf_draw_pop_tri_colors cf_draw_peek_tri_colors cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_peek_tri_colors(CF_Color* c0, CF_Color* c1, CF_Color* c2);

/**
 * @function cf_draw_push_tri_attributes
 * @category draw
 * @brief    Pushes per-vertex attributes for triangle drawing.
 * @param    a0          Attributes for the first vertex (p0).
 * @param    a1          Attributes for the second vertex (p1).
 * @param    a2          Attributes for the third vertex (p2).
 * @remarks  When active, triangles drawn with `cf_draw_tri_fill` will interpolate attributes
 *           across the triangle surface between a0, a1, and a2 at vertices p0, p1, and p2.
 *           This is useful for custom shaders that need per-vertex data (UVs, blend weights, etc.).
 *           This only works when rounding is 0 and antialiasing is disabled.
 * @related  cf_draw_push_tri_attributes cf_draw_pop_tri_attributes cf_draw_peek_tri_attributes cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_push_tri_attributes(CF_Color a0, CF_Color a1, CF_Color a2);

/**
 * @function cf_draw_pop_tri_attributes
 * @category draw
 * @brief    Pops the per-vertex triangle attribute state.
 * @related  cf_draw_push_tri_attributes cf_draw_pop_tri_attributes cf_draw_peek_tri_attributes cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_pop_tri_attributes(void);

/**
 * @function cf_draw_peek_tri_attributes
 * @category draw
 * @brief    Returns the current per-vertex triangle attribute state.
 * @param    a0          Output pointer for attributes of first vertex (can be NULL).
 * @param    a1          Output pointer for attributes of second vertex (can be NULL).
 * @param    a2          Output pointer for attributes of third vertex (can be NULL).
 * @related  cf_draw_push_tri_attributes cf_draw_pop_tri_attributes cf_draw_peek_tri_attributes cf_draw_tri_fill
 */
CF_API void CF_CALL cf_draw_peek_tri_attributes(CF_Color* a0, CF_Color* a1, CF_Color* a2);

/**
 * @function cf_make_font
 * @category text
 * @brief    Constructs a font for rendering text.
 * @param    path        A virtual path to the font file. See [Virtual File System](https://randygaul.github.io/cute_framework/topics/virtual_file_system).
 * @param    font_name   A unique name for this font. Used by `cf_push_font` and friends.
 * @return   Returns any errors as `CF_Result`.
 * @remarks  Memory is only consumed when you draw a certain glyph (text character). Just loading up the font initially is
 *           a low-cost operation. You may load up many fonts with low overhead. Please note that bold, italic, etc. are actually
 *           _different fonts_ and each must be loaded up individually.
 * @related  cf_make_font cf_make_font_from_memory cf_destroy_font cf_push_font cf_push_font_size cf_push_font_blur cf_draw_text
 */
CF_API CF_Result CF_CALL cf_make_font(const char* path, const char* font_name);

/**
 * @function cf_make_font_from_memory
 * @category text
 * @brief    Constructs a font for rendering text from memory.
 * @param    data        A buffer containing the bytes of a font file in memory.
 * @param    size        The size of `data` in bytes.
 * @param    font_name   A unique name for this font. Used by `cf_push_font` and friends.
 * @return   Returns any errors as `CF_Result`.
 * @remarks  The font borrows `data` rather than copying it. Keep the buffer alive until `cf_destroy_font` (or `cf_destroy_app`)
 *           releases the font, then free it yourself; CF never frees `data`.
 *
 *           Memory is only consumed when you draw a certain glyph (text character). Just loading up the font initially is
 *           a low-cost operation. You may load up many fonts with low overhead. Please note that bold, italic, etc. are actually
 *           _different fonts_ and each must be loaded up individually.
 * @related  cf_make_font cf_make_font_from_memory cf_destroy_font cf_push_font cf_push_font_size cf_push_font_blur cf_draw_text
 */
CF_API CF_Result CF_CALL cf_make_font_from_memory(void* data, int size, const char* font_name);

/**
 * @function cf_destroy_font
 * @category text
 * @brief    Destroys a font previously made by `cf_make_font` or `cf_make_font_from_memory`.
 * @param    font_name   The unique name for this font.
 * @related  cf_make_font cf_make_font_from_memory cf_destroy_font cf_push_font cf_push_font_size cf_push_font_blur cf_draw_text
 */
CF_API void CF_CALL cf_destroy_font(const char* font_name);

/**
 * @function cf_push_font
 * @category text
 * @brief    Pushes a font to use for text drawing.
 * @param    font_name   The unique name for this font.
 * @related  cf_make_font cf_push_font cf_pop_font cf_peek_font cf_push_font_size cf_push_font_blur cf_draw_text
 */
CF_API void CF_CALL cf_push_font(const char* font);

/**
 * @function cf_pop_font
 * @category text
 * @brief    Pops and returns the last font name used.
 * @related  cf_make_font cf_push_font cf_pop_font cf_peek_font cf_push_font_size cf_push_font_blur cf_draw_text
 */
CF_API const char* CF_CALL cf_pop_font(void);

/**
 * @function cf_peek_font
 * @category text
 * @brief    Returns the last font name used.
 * @related  cf_make_font cf_push_font cf_pop_font cf_peek_font cf_push_font_size cf_push_font_blur cf_draw_text
 */
CF_API const char* CF_CALL cf_peek_font(void);

/**
 * @function cf_push_font_size
 * @category text
 * @brief    Pushes a font size to use for text drawing.
 * @param    size       The size to use for text drawing.
 * @related  cf_make_font cf_push_font cf_push_font_size cf_pop_font_size cf_peek_font_size cf_push_font_blur cf_draw_text
 */
CF_API void CF_CALL cf_push_font_size(float size);

/**
 * @function cf_pop_font_size
 * @category text
 * @brief    Pops and returns the last font size.
 * @related  cf_make_font cf_push_font cf_push_font_size cf_pop_font_size cf_peek_font_size cf_push_font_blur cf_draw_text
 */
CF_API float CF_CALL cf_pop_font_size(void);

/**
 * @function cf_peek_font_size
 * @category text
 * @brief    Returns the last font size.
 * @related  cf_make_font cf_push_font cf_push_font_size cf_pop_font_size cf_peek_font_size cf_push_font_blur cf_draw_text
 */
CF_API float CF_CALL cf_peek_font_size(void);

/**
 * @function cf_push_font_blur
 * @category text
 * @brief    Pushes a font blur to use for text drawing.
 * @param    blur       The blur to use for text drawing.
 * @related  cf_make_font cf_push_font cf_push_font_size cf_push_font_blur cf_pop_font_blur cf_peek_font_blur cf_draw_text
 */
CF_API void CF_CALL cf_push_font_blur(int blur);

/**
 * @function cf_pop_font_blur
 * @category text
 * @brief    Pops and returns the last font blur.
 * @related  cf_make_font cf_push_font cf_push_font_size cf_push_font_blur cf_pop_font_blur cf_peek_font_blur cf_draw_text
 */
CF_API int CF_CALL cf_pop_font_blur(void);

/**
 * @function cf_peek_font_blur
 * @category text
 * @brief    Returns the last font blur.
 * @related  cf_make_font cf_push_font cf_push_font_size cf_push_font_blur cf_pop_font_blur cf_peek_font_blur cf_draw_text
 */
CF_API int CF_CALL cf_peek_font_blur(void);

/**
 * @function cf_push_text_wrap_width
 * @category text
 * @brief    Pushes a text wrap width to use for text drawing.
 * @param    width      The text wrap width to use for text drawing.
 * @related  cf_make_font cf_push_font cf_push_text_wrap_width cf_pop_text_wrap_width cf_peek_text_wrap_width cf_draw_text
 */
CF_API void CF_CALL cf_push_text_wrap_width(float width);

/**
 * @function cf_pop_text_wrap_width
 * @category text
 * @brief    Pops and returns the last text wrap width.
 * @related  cf_make_font cf_push_font cf_push_text_wrap_width cf_pop_text_wrap_width cf_peek_text_wrap_width cf_draw_text
 */
CF_API float CF_CALL cf_pop_text_wrap_width(void);

/**
 * @function cf_peek_text_wrap_width
 * @category text
 * @brief    Returns the last text wrap width.
 * @related  cf_make_font cf_push_font cf_push_text_wrap_width cf_pop_text_wrap_width cf_peek_text_wrap_width cf_draw_text
 */
CF_API float CF_CALL cf_peek_text_wrap_width(void);

/**
 * @function cf_push_text_vertical_layout
 * @category text
 * @brief    Pushes whether or not to layout text vertically (as opposed to the default of horizontally).
 * @param    layout_vertically  True to layout vertically, false otherwise.
 * @related  cf_make_font cf_push_font cf_push_text_vertical_layout cf_pop_text_vertical_layout cf_peek_text_vertical_layout cf_draw_text
 */
CF_API void CF_CALL cf_push_text_vertical_layout(bool layout_vertically);

/**
 * @function cf_pop_text_vertical_layout
 * @category text
 * @brief    Pops and returns the last vertical layout state.
 * @related  cf_make_font cf_push_font cf_push_text_vertical_layout cf_pop_text_vertical_layout cf_peek_text_vertical_layout cf_draw_text
 */
CF_API bool CF_CALL cf_pop_text_vertical_layout(void);

/**
 * @function cf_peek_text_vertical_layout
 * @category text
 * @brief    Returns the last vertical layout state.
 * @related  cf_make_font cf_push_font cf_push_text_vertical_layout cf_pop_text_vertical_layout cf_peek_text_vertical_layout cf_draw_text
 */
CF_API bool CF_CALL cf_peek_text_vertical_layout(void);

/**
 * @function cf_text_width
 * @category text
 * @brief    Returns the width of a text given the currently pushed font.
 * @param    text      The text considered for rendering.
 * @param    num_chars_to_draw  The number of characters to draw `text`. Use -1 to draw the whole string.
 * @related  cf_make_font cf_text_width cf_text_height cf_draw_text cf_text_size
 */
CF_API float CF_CALL cf_text_width(const char* text, int num_chars_to_draw);

/**
 * @function cf_text_height
 * @category text
 * @brief    Returns the height of a text given the currently pushed font.
 * @param    text      The text considered for rendering.
 * @param    num_chars_to_draw  The number of characters to draw `text`. Use -1 to draw the whole string.
 * @related  cf_make_font cf_text_width cf_text_height cf_draw_text cf_text_size
 */
CF_API float CF_CALL cf_text_height(const char* text, int num_chars_to_draw);

/**
 * @function cf_text_size
 * @category text
 * @brief    Returns the width/height of a text given the currently pushed font.
 * @param    text      The text considered for rendering.
 * @param    num_chars_to_draw  The number of characters to draw `text`. Use -1 to draw the whole string.
 * @remarks  This function is slightly superior to `cf_text_width` or `cf_text_height` if you need both width/height, as
 *           it will run the layout code only a single time.
 * @related  cf_make_font cf_text_width cf_text_height cf_draw_text cf_text_size
 */
CF_API CF_V2 CF_CALL cf_text_size(const char* text, int num_chars_to_draw);

/**
 * @function cf_draw_text
 * @category text
 * @brief    Draws text.
 * @param    text               The text to draw.
 * @param    position           The top-left corner of the text.
 * @param    num_chars_to_draw  The number of characters to draw `text`. Use -1 to draw the whole string.
 * @remarks  `num_chars_to_draw` is a great way to control how many characters to draw for implementing a typewriter style effect.
 *
 *           The characters in a markup (e.g: `<wave>`) do not contribute to the total number of characters rendered (`num_chars_to_draw`).
 *           You can use `cf_text_without_markups` to strip all markups from a string.
 * @related  cf_make_font cf_draw_text cf_text_effect_register cf_text_without_markups
 */
CF_API void CF_CALL cf_draw_text(const char* text, CF_V2 position, int num_chars_to_draw /*= -1*/);

/**
 * @function cf_push_text_id
 * @category text
 * @brief    Push a text id for text drawing.
 * @param    id               The text id.
 * @remarks  The default behaviour for text effect is such that: every time a new string is passed to `cf_draw_text`,
 *           the text effects will be reinitialized.
 *           This can be jarring in some cases.
 *           To override this behaviour, you can use this function, passing it a stable identifier.
 *           All subsequent calls to `cf_draw_text` with the same `id` will have the same `CF_TextEffect.elapsed` value,
 *           creating the illusion of continuous text effect.
 *
 *           Pushing an `id` of 0 will also reset to the default behaviour.
 *
 * @related  cf_draw_text cf_text_effect_register CF_TextEffect
 */
CF_API void CF_CALL cf_push_text_id(uint64_t id);

/**
 * @function cf_pop_text_id
 * @category text
 * @brief    Pops and returns the last text id.
 * @related  cf_push_text_id cf_draw_text cf_text_effect_register CF_TextEffect
 */
CF_API uint64_t CF_CALL cf_pop_text_id(void);

/**
 * @function cf_peek_text_id
 * @category text
 * @brief    Returns the last text_id.
 * @related  cf_push_text_id cf_draw_text cf_text_effect_register CF_TextEffect
 */
CF_API uint64_t CF_CALL cf_peek_text_id(void);

/**
 * @struct   CF_TextEffect
 * @category text
 * @brief    A user-defined text effect that can be triggered with text codes.
 * @example > Quick example listing some valid strings using text effects. These are all built-in text effects, and not user-defined custom ones.
 *     "This text is white. And this is <color=0x55b6f2ff>blue text</color>!"
 *     "<fade>This text shows a fade example~</fade>"
 * @remarks  A text code is an XML-style markup for strings. See the above code example for what this looks like. See `CF_TextEffect` and
 *           `cf_text_effect_register` on registering a custom-made text effect. See `cf_text_effect_register` for a big list of built-in text effects
 *           that work out-of-the-box. Members of this struct that can be mutated freely within a custom text effect are noted with "User-modifiable"
 *           in their description.
 * @related  CF_TextEffect CF_TextEffectFn cf_text_effect_register
 */
typedef struct CF_TextEffect
{
	/* @member Name of this effect, as registered by `cf_text_effect_register`. */
	const char* effect_name;

	/* @member The plain text without any markups. */
	const char* text_without_markups;

	/* @member True if the text effect just started, useful for initialing things. */
	bool on_begin;

	/* @member True if the text effect has finished. No glyph will be rendered at this time. */
	bool on_end;

	/* @member UTF8 codepoint of the current character. */
	int character;

	/* @member The index into the string in `cf_draw_text` currently affected. Take note, this is the version stripped of all markups (`text_without_markups`). */
	int index_into_string;

	/* @member Starts at 0 and increments for each character affected. */
	int index_into_effect;

	/* @member The number of glyphs spanning the entire effect. */
	int glyph_count;

	/* @member How long this effect has persisted for. */
	float elapsed;

	/* @member Center of this glyph's space -- not the same as the center of the glyph quad. */
	CF_V2 center;

	/* @member User-modifiable. This glyph's renderable quad. q0 is the min vertex, while q1 is the max vertex. */
	CF_V2 q0, q1;

	/* @member Width and height of the glyph. */
	int w, h;

	/* @member User-modifiable. The color to render this glyph with. */
	CF_Color color;

	/* @member User-modifiable. Per-corner colors: [0]=TL, [1]=TR, [2]=BR, [3]=BL. Only used when use_colors is true. */
	CF_Color colors[4];

	/* @member User-modifiable. If true, use colors[4] per-corner instead of flat color. */
	bool use_colors;

	/* @member User-modifiable. The opacity to render this glyph with. */
	float opacity;

	/* @member User-modifiable. How far the text will advance along the x-axis (only applicable for non-vertical layout mode). */
	float xadvance;

	/* @member User-modifiable. Whether or not this glyph is visibly rendered (e.g. not visible for spaces ' '). */
	bool visible;

	/* @member The last size passed to `cf_push_font_size`. */
	float font_size;
} CF_TextEffect;
// @end

/**
 * @function CF_TextEffectFn
 * @category text
 * @brief    Implements a custom text effect, called once per glyph.
 * @param    fx        The text effect state.
 * @return   Return true to go to the next glyph. Return false to stop processing the string.
 * @example  > Internally the text shake effect is implemented something like this.
 *     // Given a string like this:
 *     "Some <shake freq=50 x=2.5 y=1>shaking text</shake> drawing!"
 *
 *     static bool s_text_fx_shake(TextEffect* effect)
 *     {
 *         double freq = effect->get_number("freq", 35);
 *         int seed = (int)(effect->elapsed * freq);
 *         float x = (float)effect->get_number("x", 2);
 *         float y = (float)effect->get_number("y", 2);
 *         CF_Rnd rnd = cf_rnd_seed(seed);
 *         v2 offset = V2(rnd_next_range(rnd, -x, y), rnd_next_range(rnd, -x, y));
 *         effect->q0 += offset;
 *         effect->q1 += offset;
 *         return true;
 *     }
 * @remarks  The text between your custom text-code will get passed to `fn` for you, and called one time per glyph in
 *           the text just before it gets rendered. You have the chance to modify things such as the text color, size, scale,
 *           position, visibility, etc. You should use `cf_text_effect_get_number`, `cf_text_effect_get_color`, or
 *           `cf_text_effect_get_string` to fetch values from your codes. As a convenience, you can see if the current
 *           character is the first or last to render using `fx->on_begin` or `fx->on_end` respectively.
 * @related  CF_TextEffect CF_TextEffectFn cf_text_effect_register cf_text_effect_get_number cf_text_effect_get_color cf_text_effect_get_string
 */
typedef bool (CF_TextEffectFn)(CF_TextEffect* fx);

/**
 * @function cf_text_effect_register
 * @category text
 * @brief    Registers a custom text effect.
 * @param    name      A unique name for your text effect.
 * @param    fn        The `CF_TextEffectFn` function you must implement to perform the custom effect.
 * @example  > Internally the text shake effect is implemented something like this.
 *     // Given a string like this:
 *     "Some <shake freq=50 x=2.5 y=1>shaking text</shake> drawing!"
 *
 *     static bool s_text_fx_shake(TextEffect* effect)
 *     {
 *         double freq = effect->get_number("freq", 35);
 *         int seed = (int)(effect->elapsed * freq);
 *         float x = (float)effect->get_number("x", 2);
 *         float y = (float)effect->get_number("y", 2);
 *         CF_Rnd rnd = cf_rnd_seed(seed);
 *         v2 offset = V2(rnd_next_range(rnd, -x, y), rnd_next_range(rnd, -x, y));
 *         effect->q0 += offset;
 *         effect->q1 += offset;
 *         return true;
 *     }
 *
 *     // Register it like so:
 *     cf_text_effect_register("shake", s_text_fx_shake);
 * @remarks  The `name` of the text effect will be used within the string text codes. For example, for the "shake" effect in the above
 *           example, the text code <shake> will be used.
 *           ```
 *           + color
 *                example : "Here's some <color=#2c5ee8>blue text</color>."
 *                        : default (white) - The color to render text with.
 *           + shake
 *                example : "<shake freq=30 x=3 y=3>This text is all shaky.</shake>"
 *                example : "<shake y=20>Shake this text with default values, but override for a big height.</shake>"
 *                freq    : default (35)    - Number of times per second to shake.
 *                x       : default (2)     - Max +/- distance to shake on x-axis.
 *                y       : default (2)     - Max +/- distance to shake on y-axis.
 *           + fade
 *                example : "<fade speed=10 span=3>Fading some text like a ghost~</fade>"
 *                example : "<fade>Fading some text like a ghost~</fade>"
 *                speed   : default (2)     - Number of times per second to find in and then out.
 *                span    : default (5)     - Number of characters long for the fade to loop.
 *           + wave
 *                example : "<wave>Wobbly wave text.</wave>"
 *                speed   : default (5)     - Number of times per second to bob up and down.
 *                span    : default (10)    - Number of characters long for the wave to loop.
 *                height  : default (5)     - How many characters high the wave will go.
 *           + strike
 *                example : "<strike>Strikethrough</strike>"
 *                example : "<strike=10>Thick Strikethrough</strike>"
 *                        : default (font_height / 20) - The thickness of the strike line.
 *           + font
 *                example : "<font name=\"MyBold\" size=48>Big bold text</font>"
 *                example : "<font size=32>Larger text, same face</font>"
 *                name    : (optional string) - Name of a font previously loaded with `cf_make_font` (or `font` as an alias key). Omit to keep the current face and only change size.
 *                size    : (optional number) - Pixel size to use for this span. A line's height, baseline, and measured
 *                          size (see `cf_text_size`) grow to fit the largest size on that line, so large spans stay inside
 *                          the reported bounds and successive lines don't collide. Animated effects (wave/shake) are not
 *                          counted in measurement. Note: vertical text (`cf_push_text_vertical_layout`) uses base-face columns.
 *           ```
 *           When registering a custom text effect, any parameters in the string will be stored for you
 *           automatically. You only need to fetch them with the appropriate cf_text_effect_get*** function.
 *           Note: You can also setup parameters for markup as strings, not just numbers/colors. Example: `<color=#2c5ee8 metadata=\"Just some string.\">blue text</color>`,
 *           where the `color` markup contains a parameter called `metadata` and a string value of `"Just some string."`.
 *
 *           For bold/italic style tags, load the corresponding font faces and map them with `cf_text_effect_set_font`
 *           (bold/italic are separate fonts, not runtime styles). Example:
 *           ```c
 *           cf_make_font("fonts/Calibri-Bold.ttf", "Calibri Bold");
 *           cf_text_effect_set_font("b", "Calibri Bold");
 *           cf_draw_text("Hello <b>bold</b> world", pos, -1);
 *           ```
 * @related  CF_TextEffect CF_TextEffectFn cf_text_effect_register cf_text_effect_set_font cf_text_effect_get_number cf_text_effect_get_color cf_text_effect_get_string
 */
CF_API void CF_CALL cf_text_effect_register(const char* name, CF_TextEffectFn* fn);

/**
 * @function cf_text_effect_set_font
 * @category text
 * @brief    Maps a text-effect code name to a loaded font for mid-string font swaps (e.g. bold/italic).
 * @param    effect_name  Text code name, e.g. `"b"` or `"i"`. Used as `<b>...</b>` in `cf_draw_text`.
 * @param    font_name    Name of a font previously loaded with `cf_make_font` / `cf_make_font_from_memory`.
 * @remarks  Bold, italic, and other styles are separate font files -- load each face, then map it here.
 *           If `effect_name` is not yet registered, a no-op effect is registered automatically so the
 *           markup parses and renders. Glyph metrics (advance, kerning) come from the mapped font for
 *           that span. Nested overrides use the innermost active font. When both a mapped font and a
 *           `<font name=...>` markup apply, later (typically inner) overrides win.
 *
 *           Example:
 *           ```c
 *           cf_make_font("fonts/MyFont-Bold.ttf", "MyFont Bold");
 *           cf_make_font("fonts/MyFont-Italic.ttf", "MyFont Italic");
 *           cf_text_effect_set_font("b", "MyFont Bold");
 *           cf_text_effect_set_font("i", "MyFont Italic");
 *           cf_draw_text("Normal, <b>bold</b>, <i>italic</i>.", position, -1);
 *           ```
 * @related  CF_TextEffect cf_text_effect_register cf_text_effect_set_font cf_make_font cf_draw_text
 */
CF_API void CF_CALL cf_text_effect_set_font(const char* effect_name, const char* font_name);

/**
 * @function cf_text_effect_get_number
 * @category text
 * @brief    Returns the text parameter as a number.
 * @param    fx           The text effect state.
 * @param    key          The name of the text code parameter
 * @param    default_val  A default value for the text code parameter if doesn't exist in the text.
 * @return   Returns the value of the text code parameter.
 * @related  CF_TextEffect CF_TextEffectFn cf_text_effect_register cf_text_effect_get_number cf_text_effect_get_color cf_text_effect_get_string
 */
CF_API double CF_CALL cf_text_effect_get_number(const CF_TextEffect* fx, const char* key, double default_val);

/**
 * @function cf_text_effect_get_color
 * @category text
 * @brief    Returns the text parameter as a color.
 * @param    fx           The text effect state.
 * @param    key          The name of the text code parameter
 * @param    default_val  A default value for the text code parameter if doesn't exist in the text.
 * @return   Returns the value of the text code parameter.
 * @related  CF_TextEffect CF_TextEffectFn cf_text_effect_register cf_text_effect_get_number cf_text_effect_get_color cf_text_effect_get_string
 */
CF_API CF_Color CF_CALL cf_text_effect_get_color(const CF_TextEffect* fx, const char* key, CF_Color default_val);

/**
 * @function cf_text_effect_get_string
 * @category text
 * @brief    Returns the text parameter as a string.
 * @param    fx           The text effect state.
 * @param    key          The name of the text code parameter
 * @param    default_val  A default value for the text code parameter if doesn't exist in the text.
 * @return   Returns the value of the text code parameter.
 * @remarks  You may place a string inside of markups by wrapped quotes. Example: `<my_effect metadata=\"Here's the metadata.\">Hello world!</my_effect>`.
 *           This string can be fetched from within your `CF_TextEffectFn` callback by calling `cf_text_effect_get_string`.
 * @related  CF_TextEffect CF_TextEffectFn cf_text_effect_register cf_text_effect_get_number cf_text_effect_get_color cf_text_effect_get_string
 */
CF_API const char* CF_CALL cf_text_effect_get_string(const CF_TextEffect* fx, const char* key, const char* default_val);

/**
 * @struct   CF_MarkupInfo
 * @category text
 * @brief    Info describing a markup inside of a string rendered with text effects.
 * @remarks  This struct describes the markup information for each text effect within a renderable string.
 * @related  CF_TextEffect CF_MarkupInfo cf_text_markup_info_fn cf_text_get_markup_info
 */
typedef struct CF_MarkupInfo
{
	/* @member The name of the text effect. These would be effect names like `fade` or anything you have registered via `cf_text_effect_register`. */
	const char* effect_name;

	/* @member The index of the first glyph this markup applies to. Use this index on the `text` string provided in the `cf_text_markup_info_fn` callback. */
	int start_glyph_index;

	/* @member The number of glyphs this markup applies to. */
	int glyph_count;

	/* @member The number of `CF_Aabb`'s in `bounds`. */
	int bounds_count;

	/* @member An array of `CF_Aabb`'s, one per line the `text` string provided in the `cf_text_markup_info_fn` callback. */
	CF_Aabb* bounds;
} CF_MarkupInfo;
// @end

/**
 * @function cf_text_markup_info_fn
 * @category text
 * @brief    Reports markup information for a text effect.
 * @param    text        The renderable text.
 * @param    info        Description of the markup for this text effect.
 * @param    fx          The `CF_TextEffect` instance used for rendering, containing markup metadata. See remarks for details.
 * @remarks  This callback is invoked once per markup within the renderable `text`. If you wish to fetch any of the markup metadata
 *           you may use `cf_text_effect_get_number`, `cf_text_effect_get_color`, or `cf_text_effect_get_string` by passing in the `fx` pointer to each.
 * @related  CF_TextEffect CF_MarkupInfo cf_text_markup_info_fn cf_text_get_markup_info
 */
typedef void (cf_text_markup_info_fn)(const char* text, CF_MarkupInfo info, const CF_TextEffect* fx);

/**
 * @function cf_text_get_markup_info
 * @category text
 * @brief    Reports markup information for a text effect.
 * @param    fn                 The callback to invoke once per text effect.
 * @param    text               The renderable text.
 * @param    position           The top-left corner of the text.
 * @param    num_chars_to_draw  The number of characters to draw `text`. Use -1 to draw the whole string.
 * @remarks  The callback `fn` is invoked once per markup within the renderable `text`. If you wish to fetch any of the markup metadata
 *           you may use `cf_text_effect_get_number`, `cf_text_effect_get_color`, or `cf_text_effect_get_string` by passing in the `fx` pointer to each.
 *
 *           The characters in a markup (e.g: `<wave>`) do not contribute to the total number of characters rendered (`num_chars_to_draw`).
 *           You can use `cf_text_without_markups` to strip all markups from a string.
 * @related  CF_TextEffect CF_MarkupInfo cf_text_markup_info_fn cf_text_get_markup_info cf_text_without_markups
 */
CF_API void CF_CALL cf_text_get_markup_info(cf_text_markup_info_fn* fn, const char* text, CF_V2 position, int num_chars_to_draw /*= -1*/);

/**
 * @function cf_text_without_markups
 * @category text
 * @brief    Retrieves the plain text, stripped of all markups.
 * @param    text               The renderable text.
 * @related  cf_draw_text cf_text_get_markup_info
 */
CF_API const char* CF_CALL cf_text_without_markups(const char* text);

/**
 * @function cf_push_text_effect_active
 * @category text
 * @brief    Turns on/off text effects.
 * @remarks  Text effects are on by default.
 * @related  cf_push_text_effect_active cf_pop_text_effect_active cf_peek_text_effect_active
 */
CF_API void CF_CALL cf_push_text_effect_active(bool effects_on);

/**
 * @function cf_pop_text_effect_active
 * @category text
 * @brief    Pops the previously pushed activated state for text effects. See `cf_push_text_effect_active`.
 * @related  cf_push_text_effect_active cf_pop_text_effect_active cf_peek_text_effect_active
 */
CF_API bool CF_CALL cf_pop_text_effect_active(void);

/**
 * @function cf_peek_text_effect_active
 * @category text
 * @brief    Returns the last text active state.
 * @related  cf_push_text_effect_active cf_pop_text_effect_active cf_peek_text_effect_active
 */
CF_API bool CF_CALL cf_peek_text_effect_active(void);

/**
 * @function cf_push_text_curves
 * @category text
 * @brief    Turns on/off curve text rendering.
 * @remarks  On by default: glyphs render per-pixel from their quadratic Bezier outlines instead of
 *           rasterized atlas bitmaps -- resolution-independent, so text stays crisp under any camera
 *           zoom or rotation with no re-rasterization, and `cf_push_text_stroke` renders outlined
 *           text. Layout, kerning, wrapping, and text effects are identical on both paths. Push
 *           false to force the rasterized atlas path. Blurred text (`cf_push_font_blur`) always
 *           uses the rasterized path.
 * @related  cf_push_text_curves cf_pop_text_curves cf_peek_text_curves cf_push_text_stroke
 */
CF_API void CF_CALL cf_push_text_curves(bool curves_on);

/**
 * @function cf_pop_text_curves
 * @category text
 * @brief    Pops the previously pushed curve text state. See `cf_push_text_curves`.
 * @related  cf_push_text_curves cf_pop_text_curves cf_peek_text_curves cf_push_text_stroke
 */
CF_API bool CF_CALL cf_pop_text_curves(void);

/**
 * @function cf_peek_text_curves
 * @category text
 * @brief    Returns the last curve text state.
 * @related  cf_push_text_curves cf_pop_text_curves cf_peek_text_curves cf_push_text_stroke
 */
CF_API bool CF_CALL cf_peek_text_curves(void);

/**
 * @function cf_push_text_stroke
 * @category text
 * @brief    Sets a stroke thickness for text, rendering glyph outlines instead of fills.
 * @param    stroke       Stroke thickness in world units. 0 (the default) renders filled glyphs.
 * @remarks  A nonzero stroke implies curve rendering for that text, even if `cf_push_text_curves`
 *           pushed false. Blurred text (`cf_push_font_blur`) cannot stroke -- blur wins.
 * @related  cf_push_text_curves cf_push_text_stroke cf_pop_text_stroke cf_peek_text_stroke
 */
CF_API void CF_CALL cf_push_text_stroke(float stroke);

/**
 * @function cf_pop_text_stroke
 * @category text
 * @brief    Pops the previously pushed text stroke thickness. See `cf_push_text_stroke`.
 * @related  cf_push_text_curves cf_push_text_stroke cf_pop_text_stroke cf_peek_text_stroke
 */
CF_API float CF_CALL cf_pop_text_stroke(void);

/**
 * @function cf_peek_text_stroke
 * @category text
 * @brief    Returns the last text stroke thickness.
 * @related  cf_push_text_curves cf_push_text_stroke cf_pop_text_stroke cf_peek_text_stroke
 */
CF_API float CF_CALL cf_peek_text_stroke(void);

/**
 * @function cf_draw_push_viewport
 * @category draw
 * @brief    Pushes a `CF_Rect` for the viewport to render within.
 * @param    viewport     The viewport.
 * @remarks  Applies to 3d mesh submissions (`cf_draw3d_mesh`) as well as 2d drawing.
 * @related  cf_draw_push_viewport cf_draw_pop_viewport cf_draw_peek_viewport cf_draw3d_mesh
 */
CF_API void CF_CALL cf_draw_push_viewport(CF_Rect viewport);

/**
 * @function cf_draw_pop_viewport
 * @category draw
 * @brief    Pops and returns the last viewport `CF_Rect`.
 * @related  cf_draw_push_viewport cf_draw_pop_viewport cf_draw_peek_viewport
 */
CF_API CF_Rect CF_CALL cf_draw_pop_viewport(void);

/**
 * @function cf_draw_peek_viewport
 * @category draw
 * @brief    Returns the current viewport `CF_Rect`.
 * @related  cf_draw_push_viewport cf_draw_pop_viewport cf_draw_peek_viewport
 */
CF_API CF_Rect CF_CALL cf_draw_peek_viewport(void);

/**
 * @function cf_draw_push_scissor
 * @category draw
 * @brief    Pushes a `CF_Rect` for the scissor to render within.
 * @param    scissor      The scissor box.
 * @remarks  Applies to 3d mesh submissions (`cf_draw3d_mesh`) as well as 2d drawing.
 * @related  cf_draw_push_scissor cf_draw_pop_scissor cf_draw_peek_scissor cf_draw3d_mesh
 */
CF_API void CF_CALL cf_draw_push_scissor(CF_Rect scissor);

/**
 * @function cf_draw_pop_scissor
 * @category draw
 * @brief    Pops and returns the last `CF_Rect` for the scissor box.
 * @related  cf_draw_push_scissor cf_draw_pop_scissor cf_draw_peek_scissor
 */
CF_API CF_Rect CF_CALL cf_draw_pop_scissor(void);

/**
 * @function cf_draw_peek_scissor
 * @category draw
 * @brief    Returns the last `CF_Rect` for the scissor box.
 * @related  cf_draw_push_scissor cf_draw_pop_scissor cf_draw_peek_scissor
 */
CF_API CF_Rect CF_CALL cf_draw_peek_scissor(void);

/**
 * @function cf_draw_push_render_state
 * @category draw
 * @brief    Pushes a `CF_RenderState` for controlling various rendering settings.
 * @param    render_state  Various types of rendering states.
 * @remarks  Applies to 2d drawing only -- meshes use `cf_draw3d_push_render_state`. Inside a draw list
 *           recording (`cf_draw_list_begin`) a pushed render state records frozen; draws recorded
 *           without one use whatever render state is pushed when `cf_draw_list` replays them.
 * @related  CF_RenderState cf_draw_list_begin cf_draw_list cf_draw_push_render_state cf_draw_pop_render_state cf_draw_peek_render_state
 */
CF_API void CF_CALL cf_draw_push_render_state(CF_RenderState render_state);

/**
 * @function cf_draw_pop_render_state
 * @category draw
 * @brief    Pops and returns the last `CF_RenderState`.
 * @related  CF_RenderState cf_draw_push_render_state cf_draw_pop_render_state cf_draw_peek_render_state
 */
CF_API CF_RenderState CF_CALL cf_draw_pop_render_state(void);

/**
 * @function cf_draw_peek_render_state
 * @category draw
 * @brief    Returns the last `CF_RenderState`.
 * @related  CF_RenderState cf_draw_push_render_state cf_draw_pop_render_state cf_draw_peek_render_state
 */
CF_API CF_RenderState CF_CALL cf_draw_peek_render_state(void);

/**
 * @function cf_draw_set_atlas_dimensions
 * @category draw
 * @brief    Sets the internal atlas size for batching sprites. The default is 2048x2048.
 * @remarks  This function will completely invalidate the current cache, causing a noticeable perf cost -- do not call this
 *           function frequently. It's intended as a one-time setup. Be careful not to pass in values too large as certain
 *           graphics backends have different texture size limits. A very safe max size is 2048x2048 (the default), but you
 *           can likely get away with 4096 on most devices. Larger internal atlases can be useful to decrease the number of
 *           draw calls used, and also enables support for high-res image rendering.
 *
 *           Please note you should put in power of 2 atlases sizes to make the hardware happy. Here are the recommended range
 *           of sizes available:
 *
 *           - 256
 *           - 512
 *           - 1024
 *           - 2048
 *           - 4096
 * @related  cf_draw_set_atlas_dimensions cf_render_to cf_draw_sprite
 */
CF_API void CF_CALL cf_draw_set_atlas_dimensions(int width_in_pixels, int height_in_pixels);

/**
 * @struct   CF_DrawShaderBytecode
 * @category draw
 * @brief    Bytecode for a draw shader.
 * @remarks  This can be created using the `cute-shaderc` compiler.
 * @related  CF_Shader cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader cf_make_draw_shader_from_bytecode
 */
typedef struct CF_DrawShaderBytecode
{
	/* @member Bytecode for draw shader. */
	CF_ShaderBytecode draw_shader;
	/* @member Bytecode for blit shader. */
	CF_ShaderBytecode blit_shader;
} CF_DrawShaderBytecode;
// @end

/**
 * @function cf_make_draw_shader
 * @category draw
 * @brief    Creates a custom draw shader.
 * @remarks  Your shader must be written in GLSL 450, and must follow some specific rules to be compatible with the draw API. For more in-depth explanations,
 *           see CF's docs on [Draw Shaders](https://randygaul.github.io/cute_framework/topics/drawing#shaders). Make sure to call `cf_shader_directory` first.
 *           If you use custom SDF shapes, register them all via `cf_make_custom_shape` *before* creating draw shaders -- a draw shader bakes in the set of
 *           custom shapes that exist when it compiles, so shapes registered afterwards render invisibly under it.
 * @related  CF_Shader cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader cf_make_draw_shader_from_source cf_make_custom_shape
 */
CF_API CF_Shader CF_CALL cf_make_draw_shader(const char* path);

/**
 * @function cf_make_draw_shader_from_source
 * @category draw
 * @brief    Creates a custom draw shader from source string.
 * @remarks  Your shader must be written in GLSL 450, and must follow some specific rules to be compatible with the draw API. For more in-depth explanations,
 *           see CF's docs on [Draw Shaders](https://randygaul.github.io/cute_framework/topics/drawing#shaders). If you wish to include other files into
 *           your shader via `#include` make sure to call `cf_shader_directory` first.
 *           If you use custom SDF shapes, register them all via `cf_make_custom_shape` *before* creating draw shaders -- a draw shader bakes in the set of
 *           custom shapes that exist when it compiles, so shapes registered afterwards render invisibly under it.
 * @related  CF_Shader cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader cf_make_custom_shape
 */
CF_API CF_Shader CF_CALL cf_make_draw_shader_from_source(const char* src);

/**
 * @function cf_make_draw_shader_from_bytecode
 * @category draw
 * @brief    Creates a custom draw shader from bytecode.
 * @remarks  Your shader must be written in GLSL 450, and must follow some specific rules to be compatible with the draw API. For more in-depth explanations,
 *           see CF's docs on [Draw Shaders](https://randygaul.github.io/cute_framework/topics/drawing#shaders).
 *           Note precompiled draw shaders never contain runtime-registered custom SDF shapes (`cf_make_custom_shape`); custom shapes render invisibly
 *           while a bytecode draw shader is pushed.
 * @related  CF_Shader CF_DrawShaderBytecode cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader cf_make_custom_shape
 */
CF_API CF_Shader CF_CALL cf_make_draw_shader_from_bytecode(CF_DrawShaderBytecode bytecode);

/**
 * @function cf_shader_reload
 * @category draw
 * @brief    Reloads a draw shader from its original file path.
 * @param    shader     Pointer to the shader handle. Updated in-place on success.
 * @return   Returns true on success.
 * @remarks  Only works for shaders originally created with `cf_make_draw_shader`. The shader's path is
 *           recorded internally at creation time.
 * @related  CF_Shader cf_make_draw_shader cf_destroy_shader
 */
CF_API bool CF_CALL cf_shader_reload(CF_Shader* shader);

/**
 * @function cf_draw_push_shader
 * @category draw
 * @brief    Pushes a custom shader.
 * @remarks  This shader stack applies to 2d drawing only -- meshes use `cf_draw3d_push_shader`.
 * @related  CF_Shader cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader
 */
CF_API void CF_CALL cf_draw_push_shader(CF_Shader shader);

/**
 * @function cf_draw_pop_shader
 * @category draw
 * @brief    Pops the custom shader and restores the previous state.
 * @related  CF_Shader cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader
 */
CF_API CF_Shader CF_CALL cf_draw_pop_shader(void);

/**
 * @function cf_draw_peek_shader
 * @category draw
 * @brief    Returns the current custom shader.
 * @related  CF_Shader cf_draw_push_shader cf_draw_pop_shader cf_draw_peek_shader
 */
CF_API CF_Shader CF_CALL cf_draw_peek_shader(void);

/**
 * @function cf_draw_push_alpha_discard
 * @category draw
 * @brief    Sets whether or not alpha discarding is enabled (on by default).
 * @remarks  Alpha discarding is useful to throw away pixels with zero alpha, for cutouts or as an optimization, or for certain blending techniques.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_push_alpha_discard(bool true_enable_alpha_discard);

/**
 * @function cf_draw_pop_alpha_discard
 * @category draw
 * @brief    Pops and returns the last alpha discard state.
 * @remarks  Alpha discarding is useful to throw away pixels with zero alpha, for cutouts or as an optimization, or for certain blending techniques.
 * @related  cf_draw_push_alpha_discard cf_draw_pop_alpha_discard cf_draw_peek_alpha_discard
 */
CF_API bool CF_CALL cf_draw_pop_alpha_discard(void);

/**
 * @function cf_draw_peek_alpha_discard
 * @category draw
 * @brief    Returns the current alpha discard state.
 * @remarks  Alpha discarding is useful to throw away pixels with zero alpha, for cutouts or as an optimization, or for certain blending techniques.
 * @related  cf_draw_push_alpha_discard cf_draw_pop_alpha_discard cf_draw_peek_alpha_discard
 */
CF_API bool CF_CALL cf_draw_peek_alpha_discard(void);

/**
 * @enum     CF_DrawFilterMode
 * @category draw
 * @brief    Filter modes for the draw system's texture sampling.
 * @related  CF_DrawFilterMode cf_draw_filter_mode_to_string cf_draw_push_filter cf_draw_pop_filter cf_draw_peek_filter
 */
#define CF_DRAW_FILTER_MODE_DEFS \
	/* @entry Nearest-neighbor filtering. Good for pixel art. Uses hardware nearest. */                             \
	CF_ENUM(DRAW_FILTER_NEAREST, 0)                                                                                 \
	/* @entry Linear (bilinear) filtering. Uses hardware linear. */                                                 \
	CF_ENUM(DRAW_FILTER_LINEAR,  1)                                                                                 \
	/* @entry Smooth filtering. Uses hardware linear combined with a shader-based smooth UV interpolation. */       \
	CF_ENUM(DRAW_FILTER_SMOOTH,  2)                                                                                 \
	/* @end */

typedef enum CF_DrawFilterMode
{
#define CF_ENUM(K, V) CF_##K = V,
	CF_DRAW_FILTER_MODE_DEFS
#undef CF_ENUM
} CF_DrawFilterMode;

/**
 * @function cf_draw_filter_mode_to_string
 * @category draw
 * @brief    Returns a `CF_DrawFilterMode` converted to a C string.
 * @related  CF_DrawFilterMode cf_draw_filter_mode_to_string cf_draw_push_filter cf_draw_pop_filter cf_draw_peek_filter
 */
CF_INLINE const char* cf_draw_filter_mode_to_string(CF_DrawFilterMode mode) {
	switch (mode) {
#define CF_ENUM(K, V) case CF_##K: return CF_STRINGIZE(CF_##K);
		CF_DRAW_FILTER_MODE_DEFS
#undef CF_ENUM
	default: return NULL;
	}
}

/**
 * @function cf_draw_push_filter
 * @category draw
 * @brief    Sets the texture filtering mode for the draw system.
 * @param    mode       The filter mode to use. See `CF_DrawFilterMode`.
 * @remarks  NEAREST uses hardware nearest-neighbor filtering, good for pixel art. LINEAR uses hardware bilinear filtering.
 *           SMOOTH uses hardware linear combined with shader-based smooth UV interpolation for high quality upscaling.
 * @related  CF_DrawFilterMode cf_draw_push_filter cf_draw_pop_filter cf_draw_peek_filter
 */
CF_API void CF_CALL cf_draw_push_filter(CF_DrawFilterMode mode);

/**
 * @function cf_draw_pop_filter
 * @category draw
 * @brief    Pops the texture filtering mode stack.
 * @return   Returns the popped filter mode.
 * @related  CF_DrawFilterMode cf_draw_push_filter cf_draw_pop_filter cf_draw_peek_filter
 */
CF_API CF_DrawFilterMode CF_CALL cf_draw_pop_filter(void);

/**
 * @function cf_draw_peek_filter
 * @category draw
 * @brief    Returns the current texture filtering mode without popping the stack.
 * @return   Returns the current filter mode.
 * @related  CF_DrawFilterMode cf_draw_push_filter cf_draw_pop_filter cf_draw_peek_filter
 */
CF_API CF_DrawFilterMode CF_CALL cf_draw_peek_filter(void);

/**
 * @enum     CF_SpriteEdge
 * @category draw
 * @brief    Control the appearance of a sprite's edge at the border.
 * @remarks  Sprites are packed into an atlas with a 1 pixel ring of transparent pixels, so that
 *           filtering along an image's edge can't bleed into a neighboring image.
 *
 *           `CF_SPRITE_EDGE_SOFT` draw a sprite with that ring included.
 *           This gives the sprite a nice soft edge when rotated.
 *           However, sprites put adjacent to each other (e.g: in a tilemap) will show a transparent seam.
 *           This is the default.
 *
 *           `CF_SPRITE_EDGE_HARD` covers only the image, so neighbors meet seamlessly at any camera offset
 *           or zoom, at the cost of hard, aliased silhouettes when rotated.
 *           This should be used for tilemaps, and for sprites used as panels placed next to each other.
 *
 *           Sprites from a premade atlas (see `cf_register_premade_atlas`) have no ring to sample,
 *           and are always drawn as if `CF_SPRITE_EDGE_HARD`.
 * @related  CF_SpriteEdge cf_sprite_edge_to_string cf_draw_push_sprite_edge cf_draw_pop_sprite_edge cf_draw_peek_sprite_edge
 */
#define CF_SPRITE_EDGE_DEFS \
	/* @entry The quad extends one pixel past the image on all sides, softening silhouettes. The default. */ \
	CF_ENUM(SPRITE_EDGE_SOFT,  0)                                                                            \
	/* @entry The quad covers exactly the image, so neighboring sprites meet without overlapping. */         \
	CF_ENUM(SPRITE_EDGE_HARD,  1)                                                                            \
	/* @end */

typedef enum CF_SpriteEdge
{
#define CF_ENUM(K, V) CF_##K = V,
	CF_SPRITE_EDGE_DEFS
#undef CF_ENUM
} CF_SpriteEdge;

/**
 * @function cf_sprite_edge_to_string
 * @category draw
 * @brief    Returns a `CF_SpriteEdge` converted to a C string.
 * @param    edge       The sprite edge mode.
 * @return   Returns the enum name as a string.
 * @related  CF_SpriteEdge cf_sprite_edge_to_string cf_draw_push_sprite_edge cf_draw_pop_sprite_edge cf_draw_peek_sprite_edge
 */
CF_INLINE const char* cf_sprite_edge_to_string(CF_SpriteEdge edge) {
	switch (edge) {
#define CF_ENUM(K, V) case CF_##K: return CF_STRINGIZE(CF_##K);
		CF_SPRITE_EDGE_DEFS
#undef CF_ENUM
	default: return NULL;
	}
}

/**
 * @function cf_draw_push_sprite_edge
 * @category draw
 * @brief    Pushes the sprite edge mode used by subsequent sprite draws.
 * @param    edge       The edge mode to use. See `CF_SpriteEdge`. Default is `CF_SPRITE_EDGE_SOFT`.
 * @remarks  This is a CPU-side property of each sprite's geometry, so mixing modes within a frame costs
 *           nothing extra -- it won't split batches the way `cf_draw_push_filter` does. Applies to
 *           `cf_draw_sprite` and the 9-slice draws; text is unaffected, since glyphs carry their own
 *           padding from the font rasterizer.
 * @related  CF_SpriteEdge cf_sprite_edge_to_string cf_draw_push_sprite_edge cf_draw_pop_sprite_edge cf_draw_peek_sprite_edge
 */
CF_API void CF_CALL cf_draw_push_sprite_edge(CF_SpriteEdge edge);

/**
 * @function cf_draw_pop_sprite_edge
 * @category draw
 * @brief    Pops the sprite edge mode stack.
 * @return   Returns the popped edge mode.
 * @related  CF_SpriteEdge cf_sprite_edge_to_string cf_draw_push_sprite_edge cf_draw_pop_sprite_edge cf_draw_peek_sprite_edge
 */
CF_API CF_SpriteEdge CF_CALL cf_draw_pop_sprite_edge(void);

/**
 * @function cf_draw_peek_sprite_edge
 * @category draw
 * @brief    Returns the current sprite edge mode without popping the stack.
 * @return   Returns the current edge mode.
 * @related  CF_SpriteEdge cf_sprite_edge_to_string cf_draw_push_sprite_edge cf_draw_pop_sprite_edge cf_draw_peek_sprite_edge
 */
CF_API CF_SpriteEdge CF_CALL cf_draw_peek_sprite_edge(void);

/**
 * @enum     CF_DrawBlend
 * @category draw
 * @brief    Per-drawable blend modes for the draw system.
 * @remarks  Unlike `cf_draw_push_render_state` (whole-batch pipeline state), these are recorded per
 *           drawable and preserve paint order: additive particles can interleave with alpha sprites
 *           in a single stream of draw calls. All modes composite exactly against prior canvas
 *           content on every renderer path.
 * @related  CF_DrawBlend cf_draw_push_blend cf_draw_pop_blend cf_draw_peek_blend
 */
#define CF_DRAW_BLEND_DEFS \
	/* @entry Premultiplied src-over (the default). */                                     \
	CF_ENUM(DRAW_BLEND_NORMAL,   0)                                                        \
	/* @entry Additive: brightens what's beneath. Great for glows, fire, and particles. */ \
	CF_ENUM(DRAW_BLEND_ADD,      1)                                                        \
	/* @entry Multiply: darkens what's beneath. Great for shadows and vignettes. */        \
	CF_ENUM(DRAW_BLEND_MULTIPLY, 2)                                                        \
	/* @entry Screen: inverse multiply. Softer brightening than additive. */               \
	CF_ENUM(DRAW_BLEND_SCREEN,   3)                                                        \
	/* @end */

typedef enum CF_DrawBlend
{
#define CF_ENUM(K, V) CF_##K = V,
	CF_DRAW_BLEND_DEFS
#undef CF_ENUM
} CF_DrawBlend;

/**
 * @function cf_draw_push_blend
 * @category draw
 * @brief    Sets the blend mode for subsequent draw calls.
 * @param    blend      The blend mode to use. See `CF_DrawBlend`.
 * @remarks  Applies to shapes, sprites, text, and paths alike. Paint order is preserved across
 *           mode changes within a frame.
 * @related  CF_DrawBlend cf_draw_push_blend cf_draw_pop_blend cf_draw_peek_blend
 */
CF_API void CF_CALL cf_draw_push_blend(CF_DrawBlend blend);

/**
 * @function cf_draw_pop_blend
 * @category draw
 * @brief    Pops the blend mode stack. See `cf_draw_push_blend`.
 * @related  CF_DrawBlend cf_draw_push_blend cf_draw_pop_blend cf_draw_peek_blend
 */
CF_API CF_DrawBlend CF_CALL cf_draw_pop_blend(void);

/**
 * @function cf_draw_peek_blend
 * @category draw
 * @brief    Returns the current blend mode without popping the stack.
 * @related  CF_DrawBlend cf_draw_push_blend cf_draw_pop_blend cf_draw_peek_blend
 */
CF_API CF_DrawBlend CF_CALL cf_draw_peek_blend(void);

/**
 * @function cf_draw_set_texture
 * @category draw
 * @brief    Pushes a texture onto a texture slot by name.
 * @param    name     The name of the uniform this texture will bind to.
 * @param    texture  The texture to bind.
 * @remarks  This is useful for custom shaders. See `cf_draw_push_shader`.
 *           Applies to 2d drawing only -- meshes use `cf_draw3d_set_texture`.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_set_texture(const char* name, CF_Texture texture);

/**
 * @function cf_draw_set_uniform
 * @category draw
 * @brief    Pushes a uniform and binds it by name.
 * @param    name          The name of the uniform in the shader.
 * @param    data          A pointer to the data to send to the shader.
 * @param    type          The `CF_UniformType` of data to send.
 * @param    array_length  The number of elements of `CF_UniformType` to send.
 * @remarks  Applies to 2d drawing only -- meshes use `cf_draw3d_set_uniform`.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_set_uniform(const char* name, void* data, CF_UniformType type, int array_length);

/**
 * @function cf_draw_set_uniform_int
 * @category draw
 * @brief    Pushes an integer uniform by name.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_set_uniform_int(const char* name, int val);

/**
 * @function cf_draw_set_uniform_float
 * @category draw
 * @brief    Pushes a float uniform by name.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_set_uniform_float(const char* name, float val);

/**
 * @function cf_draw_set_uniform_v2
 * @category draw
 * @brief    Pushes a vector uniform by name.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_set_uniform_v2(const char* name, CF_V2 val);

/**
 * @function cf_draw_set_uniform_color
 * @category draw
 * @brief    Pushes a color uniform by name.
 * @related  cf_draw_set_texture cf_draw_set_uniform cf_draw_set_uniform_int cf_draw_set_uniform_float cf_draw_set_uniform_v2 cf_draw_set_uniform_color
 */
CF_API void CF_CALL cf_draw_set_uniform_color(const char* name, CF_Color val);

/**
 * @function cf_draw_mul
 * @category draw
 * @brief    Applies the current draw transform to a point.
 * @param    p      The point to transform.
 * @related  cf_draw_mul cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate
 */
CF_API CF_V2 CF_CALL cf_draw_mul(CF_V2 p);

/**
 * @function cf_draw_transform
 * @category draw
 * @brief    Applies this transform to current coordinate system.
 * @param    m      The transform to apply.
 * @related  cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_transform(CF_M3x2 m);

/**
 * @function cf_draw_translate
 * @category draw
 * @brief    Translates the current coordinate system.
 * @param    x      The x position to translate by.
 * @param    y      The y position to translate by.
 * @related  cf_draw_translate_v2 cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_translate(float x, float y);

/**
 * @function cf_draw_translate_v2
 * @category draw
 * @brief    Translates the current coordinate system.
 * @param    position   The position to translate by.
 * @related  cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_translate_v2(CF_V2 position);

/**
 * @function cf_draw_scale
 * @category draw
 * @brief    Scales the current coordinate system.
 * @param    w      The width to scale the x-axis by.
 * @param    h      The height to scale the y-axis by.
 * @related  cf_draw_scale_v2 cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_scale(float w, float h);

/**
 * @function cf_draw_scale_v2
 * @category draw
 * @brief    Scales the current coordinate system.
 * @related  cf_draw_scale cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_scale_v2(CF_V2 scale);

/**
 * @function cf_draw_rotate
 * @category draw
 * @brief    Rotates the current coordinate system.
 * @param    radians    The angle to rotate by. A positive angle rotates everything drawn thereafter counter-clockwise.
 * @related  cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_rotate(float radians);

/**
 * @function cf_draw_TSR
 * @category draw
 * @brief    Transforms the current coordinate system by a rotation, then a scale, then a translation.
 * @remarks  A positive `radians` rotates counter-clockwise.
 * @related  cf_draw_TSR_absolute cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_TSR(CF_V2 position, CF_V2 scale, float radians);

/**
 * @function cf_draw_TSR_absolute
 * @category draw
 * @brief    Sets the current coordinate system.
 * @related  cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR cf_draw_push cf_draw_pop
 */
CF_API void CF_CALL cf_draw_TSR_absolute(CF_V2 position, CF_V2 scale, float radians);

/**
 * @function cf_draw_push
 * @category draw
 * @brief    Save a copy of this coordinate system.
 * @remarks  This function is essential for drawing things locally without affecting the coordinate
 *           system of anything else that needs to draw. For example, you may push/pop to modify the
 *           coordinate system before drawing, and restore the prior coordinate system when done:
 *           ```cpp
 *           cf_draw_push(); // Save a copy of the prior coordinate system.
 *           cf_draw_translate(100, 0);
 *           cf_draw_rotate(CF_PI/3.0f);
 *           cf_draw_line(a, b); // Draw using the previous translate then rotate.
 *           cf_draw_pop(); // Restore the prior coordinate system.
 *           ```
 * @related  cf_draw_push cf_draw_pop cf_draw_peek cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR
 */
CF_API void CF_CALL cf_draw_push(void);

/**
 * @function cf_draw_pop
 * @category draw
 * @brief    Restores the previous coordinate system.
 * @remarks  This function is essential for drawing things locally without affecting the coordinate
 *           system of anything else that needs to draw. See `cf_draw_push` for details.
 * @related  cf_draw_push cf_draw_pop cf_draw_peek cf_draw_translate cf_draw_transform cf_draw_translate cf_draw_scale cf_draw_rotate cf_draw_TSR
 */
CF_API void CF_CALL cf_draw_pop(void);

/**
 * @function cf_draw_peek
 * @category draw
 * @brief    Returns the current camera as a `CF_M3x2`.
 * @remarks  Multiplying this matrix against a vector will transform the vector to "cam space" or "eye space".
 * @related  cf_draw_push cf_draw_pop
 */
CF_API CF_M3x2 CF_CALL cf_draw_peek(void);

/**
 * @function cf_draw_projection
 * @category draw
 * @brief    Sets the projection matrix used by the draw API.
 * @remarks  You should not use this function unless you know what you're doing. You will need to call this
 *           again whenever the app is resized, as CF automatically sets the projection matrix upon resizing.
 *           See `cf_app_was_resized`. If you want to learn more you can try searching online for "model view
 *           projection" matrices, aka MVP matrices.
 * @related  cf_app_was_resized
 */
CF_API void CF_CALL cf_draw_projection(CF_M3x2 projection);

/**
 * @function cf_world_to_screen
 * @category draw
 * @brief    Converts a coordinate from world space into screen space.
 * @remarks  Screen space has the origin at the top-left of the screen with the y-axis pointing down. This
 *           matches the coordinate space mouse coordinates are given.
 * @related  cf_world_to_screen cf_screen_to_world cf_screen_bounds_to_world
 */
CF_API CF_V2 CF_CALL cf_world_to_screen(CF_V2 point);

/**
 * @function cf_screen_to_world
 * @category draw
 * @brief    Converts a coordinate from screen space to world space.
 * @remarks  Screen space has the origin at the top-left of the screen with the y-axis pointing down. This
 *           matches the coordinate space mouse coordinates are given. Example:
 *           ```c
 *           CF_V2 p = cf_v2((float)mouse_x(), (float)mouse_y());
 *           p = cf_screen_to_world(p);
 *           ```
 * @related  cf_world_to_screen cf_screen_to_world cf_screen_bounds_to_world
 */
CF_API CF_V2 CF_CALL cf_screen_to_world(CF_V2 point);

/**
 * @function cf_screen_bounds_to_world
 * @category draw
 * @brief    Returns a `CF_Aabb` of the screen bounds in world space.
 * @remarks  This can be useful for colliding against the screen, or implementing occlusion culling.
 * @related  cf_world_to_screen cf_screen_to_world cf_screen_bounds_to_world
 */
CF_API CF_Aabb CF_CALL cf_screen_bounds_to_world(void);

/**
 * @function cf_draw_canvas
 * @category draw
 * @brief    Draws a canvas.
 * @param    canvas     The canvas to draw.
 * @param    position   The position to draw at.
 * @param    scale      The scale of the canvas, w/h.
 * @remarks  This function creates an entire dedicated draw call internally. This means it's a fairly expensive
 *           function, so be sure to use it sparingly. If you apply a custom shader you may read pixels from the
 *           canvas as it's draw by `texture(u_image, v_uv)`. Feel free to copy `v_uv` into your own `vec2 uv = v_uv;`
 *           and sample from the canvas as-needed.
 * @related  cf_app_draw_onto_screen cf_render_to cf_draw_canvas
 */
CF_API void CF_CALL cf_draw_canvas(CF_Canvas canvas, CF_V2 position, CF_V2 scale);

/**
 * @function cf_render_to
 * @category draw
 * @brief    Renders to a `CF_Canvas`.
 * @param    canvas     The canvas to render to.
 * @remarks  This is advanced function. It's useful for off-screen rendering for certain rendering effects, such as multi-pass
 *           effects like reflections, or advanced lighting techniques. By default, everything will get renderered to the app's
 *           canvas, so this function is not necessary to call at all. Instead, calling `cf_app_draw_onto_screen` should be the go-to.
 * @related  cf_draw_scale cf_draw_translate cf_draw_rotate cf_draw_push cf_draw_pop cf_app_draw_onto_screen cf_render_to cf_draw_canvas
 */
CF_API void CF_CALL cf_render_to(CF_Canvas canvas, bool clear);

/**
 * @function cf_render_layers_to
 * @category draw
 * @brief    Renders to a `CF_Canvas` between a lo/hi range (inclusive).
 * @param    canvas     The canvas to render to.
 * @param    layer_lo   The layer to start rendering with.
 * @param    layer_hi   The layer to stop rendering after.
 * @param    clear      If true the canvas gets cleared before rendering.
 * @remarks  Renders a range of layers to a canvas. All `draw_***` functions called on other layers will not be executed. Everything queued up between
 *           `layer_lo` and `layer_hi` will get processed and rendered to the canvas, and then removed from the internal command queue (won't be rendered again later).
 * @related  cf_draw_scale cf_draw_translate cf_draw_rotate cf_draw_push cf_draw_pop cf_app_draw_onto_screen cf_render_to cf_draw_canvas
 */
CF_API void CF_CALL cf_render_layers_to(CF_Canvas canvas, int layer_lo, int layer_hi, bool clear);

/**
 * @struct   CF_TemporaryImage
 * @category draw
 * @brief    Returns temporal information about a sprite's rendering internals.
 * @remarks  Useful to render a sprite in an external system, e.g. Dear ImGui. This struct is only valid until the next time `cf_render_to` or
 *           `cf_app_draw_onto_screen` is called.
 * @related  CF_TemporaryImage cf_fetch_image
 */
typedef struct CF_TemporaryImage
{
	/* @member A handle representing the texture for this image. */
	CF_Texture tex;

	/* @member Width in pixels of the image. */
	int w;

	/* @member Height in pixels of the image. */
	int h;

	/* @member u coordinate of the image in the texture. */
	CF_V2 u;

	/* @member v coordinate of the image in the texture. */
	CF_V2 v;
} CF_TemporaryImage;
// @end

/**
 * @function cf_fetch_image
 * @category draw
 * @brief    Returns a `CF_TemporaryImage` for a given sprite.
 * @param    sprite     The sprite.
 * @remarks  Useful to render a sprite in an external system, e.g. Dear ImGui. This struct is only valid until the next time
 *           `cf_app_draw_onto_screen` is called. This function can have a negative impact on rendering perf.
 * @related  CF_TemporaryImage cf_fetch_image
 */
CF_API CF_TemporaryImage CF_CALL cf_fetch_image(const CF_Sprite* sprite);

/**
 * @struct   CF_AtlasSubImage
 * @category draw
 * @brief    Represents a single sub-image within an atlas, defined by a uv coordinate pair.
 * @related  CF_AtlasSubImage cf_register_premade_atlas cf_make_premade_sprite
 */
typedef struct CF_AtlasSubImage
{
	/* @member Must be a unique number for all sub-images across all atlases. You should start at 0 and increment for each unique id you need. */
	uint64_t image_id;

	/* @member The width and height, in pixels, of the sub-image. */
	int w, h;

	/* @member u coordinate in the premade atlas. */
	float minx, miny;

	/* @member v coordinate in the premade atlas. */
	float maxx, maxy;
} CF_AtlasSubImage;
// @end

/**
 * @function cf_register_premade_atlas
 * @category draw
 * @brief    Registers a premade atlas within the draw system.
 * @param    png_path   A virtual path to the png_file for the atlas. See [Virtual File System](https://randygaul.github.io/cute_framework/topics/virtual_file_system).
 * @remarks  This function is useful if you want to load up atlases into CF. However, internally CF employs
 *           it's own online atlas compiler, so baking atlases is not necessary. This function is here just
 *           for convenience.
 *
 *           Call `cf_destroy_texture` on the return value when done.
 * @related  CF_AtlasSubImage cf_register_premade_atlas cf_make_premade_sprite cf_destroy_texture
 */
CF_API CF_Texture CF_CALL cf_register_premade_atlas(const char* png_path, int sub_image_count, CF_AtlasSubImage* sub_images);

/**
 * @function cf_make_premade_sprite
 * @category draw
 * @brief    Initializes a single-frame drawable sprite from a premade atlas `image_id`.
 * @param    image_id   The id from `cf_register_premade_atlas`.
 * @related  CF_AtlasSubImage cf_register_premade_atlas cf_make_premade_sprite cf_destroy_texture
 */
CF_API CF_Sprite CF_CALL cf_make_premade_sprite(uint64_t image_id);

//--------------------------------------------------------------------------------------------------
// "Hidden" API -- Just here for some inline C++ functions below.

enum CF_TextCodeValType
{
	CF_TEXT_CODE_VAL_TYPE_NONE,
	CF_TEXT_CODE_VAL_TYPE_COLOR,
	CF_TEXT_CODE_VAL_TYPE_NUMBER,
	CF_TEXT_CODE_VAL_TYPE_STRING,
};

struct CF_TextCodeVal
{
	enum CF_TextCodeValType type;
	union
	{
		CF_Color color;
		double number;
		const char* string;
	} u;
};

#ifdef __cplusplus
}
#endif // __cplusplus

//--------------------------------------------------------------------------------------------------
// C++ API

#ifdef CF_CPP

namespace Cute
{

CF_INLINE void draw_sprite(const CF_Sprite* sprite) { cf_draw_sprite(sprite); }
CF_INLINE void draw_sprite(const CF_Sprite& sprite) { cf_draw_sprite(&sprite); }
CF_INLINE void sprite_draw(const CF_Sprite* sprite) { cf_draw_sprite(sprite); }
CF_INLINE void sprite_draw(const CF_Sprite& sprite) { cf_draw_sprite(&sprite); }
CF_INLINE void draw_sprite_9_slice(const CF_Sprite* sprite) { cf_draw_sprite_9_slice(sprite); }
CF_INLINE void draw_sprite_9_slice(const CF_Sprite& sprite) { cf_draw_sprite_9_slice(&sprite); }
CF_INLINE void sprite_draw_9_slice(const CF_Sprite* sprite) { cf_draw_sprite_9_slice(sprite); }
CF_INLINE void sprite_draw_9_slice(const CF_Sprite& sprite) { cf_draw_sprite_9_slice(&sprite); }
CF_INLINE void draw_sprite_9_slice_tiled(const CF_Sprite* sprite) { cf_draw_sprite_9_slice_tiled(sprite); }
CF_INLINE void draw_sprite_9_slice_tiled(const CF_Sprite& sprite) { cf_draw_sprite_9_slice_tiled(&sprite); }
CF_INLINE void sprite_draw_9_slice_tiled(const CF_Sprite* sprite) { cf_draw_sprite_9_slice_tiled(sprite); }
CF_INLINE void sprite_draw_9_slice_tiled(const CF_Sprite& sprite) { cf_draw_sprite_9_slice_tiled(&sprite); }
CF_INLINE void draw_prefetch(const CF_Sprite* sprite) { cf_draw_prefetch(sprite); }
CF_INLINE void draw_prefetch(const CF_Sprite& sprite) { cf_draw_prefetch(&sprite); }
CF_INLINE void draw_quad(CF_Aabb bb, float thickness = 1.0f, float rounding = 0) { cf_draw_quad(bb, thickness, rounding); }
CF_INLINE void draw_quad(v2 p0, v2 p1, v2 p2, v2 p3, float thickness = 1.0f, float rounding = 0) { cf_draw_quad2(p0, p1, p2, p3, thickness, rounding); }
CF_INLINE void draw_quad_fill(CF_Aabb bb, float rounding = 0) { cf_draw_quad_fill(bb, rounding); }
CF_INLINE void draw_quad_fill(v2 p0, v2 p1, v2 p2, v2 p3, float rounding = 0) { cf_draw_quad_fill2(p0, p1, p2, p3, rounding); }
CF_INLINE void draw_box(CF_Aabb bb, float thickness = 1.0f, float rounding = 0) { cf_draw_quad(bb, thickness, rounding); }
CF_INLINE void draw_box(v2 p0, v2 p1, v2 p2, v2 p3, float thickness = 1.0f, float rounding = 0) { cf_draw_quad2(p0, p1, p2, p3, thickness, rounding); }
CF_INLINE void draw_box(v2 p, float w, float h, float thickness = 1.0f, float rounding = 0) { cf_draw_quad(make_aabb(p, w, h), thickness, rounding); }
CF_INLINE void draw_box_rounded(CF_Aabb bb, float thickness = 1.0f, float radius = 0) { cf_draw_box_rounded(bb, thickness, radius); }
CF_INLINE void draw_box_rounded_fill(CF_Aabb bb, float radius = 0) { cf_draw_box_rounded_fill(bb, radius); }
CF_INLINE void draw_box_fill(CF_Aabb bb, float rounding = 0) { cf_draw_quad_fill(bb, rounding); }
CF_INLINE void draw_box_fill(v2 p0, v2 p1, v2 p2, v2 p3, float rounding = 0) { cf_draw_quad_fill2(p0, p1, p2, p3, rounding); }
CF_INLINE void draw_box_fill(v2 p, float w, float h, float rounding = 0) { cf_draw_quad_fill(make_aabb(p, w, h), rounding); }
CF_INLINE void draw_circle(CF_Circle circle, float thickness = 1.0f) { cf_draw_circle(circle, thickness); }
CF_INLINE void draw_circle(v2 p, float r, float thickness = 1.0f) { cf_draw_circle2(p, r, thickness); }
CF_INLINE void draw_circle_fill(CF_Circle circle) { cf_draw_circle_fill(circle); }
CF_INLINE void draw_circle_fill(v2 p, float r) { cf_draw_circle_fill2(p, r); }
CF_INLINE void draw_capsule(CF_Capsule capsule, float thickness = 1.0f) { cf_draw_capsule(capsule, thickness); }
CF_INLINE void draw_capsule(v2 p0, v2 p1, float r, float thickness = 1.0f) { cf_draw_capsule2(p0, p1, r, thickness); }
CF_INLINE void draw_capsule_fill(CF_Capsule capsule) { cf_draw_capsule_fill(capsule); }
CF_INLINE void draw_capsule_fill(v2 p0, v2 p1, float r) { cf_draw_capsule_fill2(p0, p1, r); }
CF_INLINE void draw_tri(v2 p0, v2 p1, v2 p2, float thickness = 1.0f, float rounding = 0) { cf_draw_tri(p0, p1, p2, thickness, rounding); }
CF_INLINE void draw_tri_fill(v2 p0, v2 p1, v2 p2, float rounding = 0) { cf_draw_tri_fill(p0, p1, p2, rounding); }
CF_INLINE void draw_line(v2 p0, v2 p1, float thickness = 1.0f) { cf_draw_line(p0, p1, thickness); }
CF_INLINE void draw_polyline(const v2* points, int count, float thickness = 1.0f, bool loop = false) { cf_draw_polyline(points, count, thickness, loop); }
CF_INLINE void draw_path_begin() { cf_draw_path_begin(); }
CF_INLINE void draw_path_move_to(v2 p) { cf_draw_path_move_to(p); }
CF_INLINE void draw_path_line_to(v2 p) { cf_draw_path_line_to(p); }
CF_INLINE void draw_path_quad_to(v2 c, v2 p) { cf_draw_path_quad_to(c, p); }
CF_INLINE void draw_path_cubic_to(v2 c0, v2 c1, v2 p) { cf_draw_path_cubic_to(c0, c1, p); }
CF_INLINE void draw_path_close() { cf_draw_path_close(); }
CF_INLINE CF_DrawPath draw_path_end() { return cf_draw_path_end(); }
CF_INLINE void draw_path_fill(CF_DrawPath path) { cf_draw_path_fill(path); }
CF_INLINE void draw_path(CF_DrawPath path, float thickness = 1.0f) { cf_draw_path(path, thickness); }
CF_INLINE void destroy_path(CF_DrawPath path) { cf_destroy_path(path); }
CF_INLINE CF_DrawList make_draw_list() { return cf_make_draw_list(); }
CF_INLINE void draw_list_begin(CF_DrawList list) { cf_draw_list_begin(list); }
CF_INLINE void draw_list_end() { cf_draw_list_end(); }
CF_INLINE void draw_list(CF_DrawList list) { cf_draw_list(list); }
CF_INLINE void destroy_draw_list(CF_DrawList list) { cf_destroy_draw_list(list); }
CF_INLINE void draw_polygon_fill(const v2* points, int count, float rounding) { cf_draw_polygon_fill(points, count, rounding); }
CF_INLINE void draw_polygon_fill_simple(const v2* points, int count) { cf_draw_polygon_fill_simple(points, count); }
CF_INLINE void draw_bezier_line(v2 a, v2 c0, v2 b, int iters, float thickness) { cf_draw_bezier_line(a, c0, b, iters, thickness); }
CF_INLINE void draw_bezier_line(v2 a, v2 c0, v2 c1, v2 b, int iters, float thickness) { cf_draw_bezier_line2(a, c0, c1, b, iters, thickness); }
CF_INLINE void draw_arrow(v2 a, v2 b, float thickness, float arrow_width) { cf_draw_arrow(a, b, thickness, arrow_width); }

CF_INLINE CF_CustomShape make_custom_shape(const char* sdf_src) { return cf_make_custom_shape(sdf_src); }
CF_INLINE void draw_custom_shape(CF_CustomShape shape, CF_Aabb bounds, float thickness, const float* params, int param_count) { cf_draw_custom_shape(shape, bounds, thickness, params, param_count); }
CF_INLINE void draw_custom_shape_fill(CF_CustomShape shape, CF_Aabb bounds, const float* params, int param_count) { cf_draw_custom_shape_fill(shape, bounds, params, param_count); }

CF_INLINE void draw_shape_group_begin() { cf_draw_shape_group_begin(); }
CF_INLINE void draw_shape_group_op(CF_ShapeOp op, float smoothing = 0) { cf_draw_shape_group_op(op, smoothing); }
CF_INLINE void draw_shape_group_end() { cf_draw_shape_group_end(); }
CF_INLINE void draw_shape_group_end_stroked(float thickness) { cf_draw_shape_group_end_stroked(thickness); }

CF_INLINE void draw_push_layer(int layer) { cf_draw_push_layer(layer); }
CF_INLINE int draw_pop_layer() { return cf_draw_pop_layer(); }
CF_INLINE int draw_peek_layer() { return cf_draw_peek_layer(); }
CF_INLINE void draw_push_z(float z) { cf_draw_push_z(z); }
CF_INLINE float draw_pop_z() { return cf_draw_pop_z(); }
CF_INLINE float draw_peek_z() { return cf_draw_peek_z(); }
CF_INLINE void draw_push_color(CF_Color c) { cf_draw_push_color(c); }
CF_INLINE CF_Color draw_pop_color() { return cf_draw_pop_color(); }
CF_INLINE CF_Color draw_peek_color() { return cf_draw_peek_color(); }
CF_INLINE void draw_push_dash(float on_length, float off_length, float phase) { cf_draw_push_dash(on_length, off_length, phase); }
CF_INLINE void draw_pop_dash() { cf_draw_pop_dash(); }
CF_INLINE void draw_push_outline(CF_Color color, float width) { cf_draw_push_outline(color, width); }
CF_INLINE void draw_pop_outline() { cf_draw_pop_outline(); }
CF_INLINE void draw_push_glow(CF_Color color, float radius) { cf_draw_push_glow(color, radius); }
CF_INLINE void draw_pop_glow() { cf_draw_pop_glow(); }
CF_INLINE void draw_push_shape_aa(float aa) { cf_draw_push_shape_aa(aa); }
CF_INLINE float draw_pop_shape_aa() { return cf_draw_pop_shape_aa(); }
CF_INLINE float draw_peek_shape_aa() { return cf_draw_peek_shape_aa(); }
CF_INLINE void draw_push_vertex_attributes(float r, float g, float b, float a) { cf_draw_push_vertex_attributes(r, g, b, a); }
CF_INLINE void draw_push_vertex_attributes(CF_Color attributes) { cf_draw_push_vertex_attributes2(attributes); }
CF_INLINE CF_Color draw_pop_vertex_attributes() { return cf_draw_pop_vertex_attributes(); }
CF_INLINE CF_Color draw_peek_vertex_attributes() { return cf_draw_peek_vertex_attributes(); }
CF_INLINE void draw_push_tri_colors(CF_Color c0, CF_Color c1, CF_Color c2) { cf_draw_push_tri_colors(c0, c1, c2); }
CF_INLINE void draw_pop_tri_colors() { cf_draw_pop_tri_colors(); }
CF_INLINE void draw_peek_tri_colors(CF_Color* c0, CF_Color* c1, CF_Color* c2) { cf_draw_peek_tri_colors(c0, c1, c2); }
CF_INLINE void draw_push_tri_attributes(CF_Color a0, CF_Color a1, CF_Color a2) { cf_draw_push_tri_attributes(a0, a1, a2); }
CF_INLINE void draw_pop_tri_attributes() { cf_draw_pop_tri_attributes(); }
CF_INLINE void draw_peek_tri_attributes(CF_Color* a0, CF_Color* a1, CF_Color* a2) { cf_draw_peek_tri_attributes(a0, a1, a2); }

CF_INLINE CF_Result make_font(const char* path, const char* font_name) { return cf_make_font(path, font_name); }
CF_INLINE CF_Result make_font_from_memory(void* data, int size, const char* font_name) { return cf_make_font_from_memory(data, size, font_name); }
CF_INLINE void destroy_font(const char* font_name) { cf_destroy_font(font_name); }
CF_INLINE void push_font(const char* font_name) { cf_push_font(font_name); }
CF_INLINE const char* pop_font() { return cf_pop_font(); }
CF_INLINE const char* peek_font() { return cf_peek_font(); }
CF_INLINE void push_font_size(float size) { cf_push_font_size(size); }
CF_INLINE float pop_font_size() { return cf_pop_font_size(); }
CF_INLINE float peek_font_size() { return cf_peek_font_size(); }
CF_INLINE void push_font_blur(int blur) { cf_push_font_blur(blur); }
CF_INLINE int pop_font_blur() { return cf_pop_font_blur(); }
CF_INLINE int peek_font_blur() { return cf_peek_font_blur(); }
CF_INLINE void push_text_wrap_width(float width) { cf_push_text_wrap_width(width); }
CF_INLINE float pop_text_wrap_width() { return cf_pop_text_wrap_width(); }
CF_INLINE float peek_text_wrap_width() { return cf_peek_text_wrap_width(); }
CF_INLINE float text_width(const char* text, int num_chars_to_render = -1) { return cf_text_width(text, num_chars_to_render); }
CF_INLINE float text_height(const char* text, int num_chars_to_render = -1) { return cf_text_height(text, num_chars_to_render); }
CF_INLINE v2 text_size(const char* text, int num_chars_to_render = -1) { return cf_text_size(text, num_chars_to_render); }
CF_INLINE void draw_text(const char* text, v2 position, int num_chars_to_render = -1) { cf_draw_text(text, position, num_chars_to_render); }

CF_INLINE void text_effect_register(const char* name, CF_TextEffectFn* fn) { cf_text_effect_register(name, fn); }
CF_INLINE void text_effect_set_font(const char* effect_name, const char* font_name) { cf_text_effect_set_font(effect_name, font_name); }
CF_INLINE double text_effect_get_number(const CF_TextEffect* fx, const char* key, double default_val = 0) { return cf_text_effect_get_number(fx, key, default_val); }
CF_INLINE CF_Color text_effect_get_color(const CF_TextEffect* fx, const char* key, CF_Color default_val = cf_color_white()) { return cf_text_effect_get_color(fx, key, default_val); }
CF_INLINE const char* text_effect_get_string(const CF_TextEffect* fx, const char* key, const char* default_val = NULL) { return cf_text_effect_get_string(fx, key, default_val); }

CF_INLINE void push_text_id(uint64_t id) { cf_push_text_id(id); }
CF_INLINE uint64_t pop_text_id() { return cf_pop_text_id(); }
CF_INLINE uint64_t peek_text_id() { return cf_peek_text_id(); }

CF_INLINE void text_get_markup_info(cf_text_markup_info_fn* fn, const char* text, v2 position, int num_chars_to_draw = -1) { cf_text_get_markup_info(fn, text, position, num_chars_to_draw); }
CF_INLINE const char* text_without_markups(const char* text) { return cf_text_without_markups(text); }
CF_INLINE void push_text_effect_active(bool effects_on) { cf_push_text_effect_active(effects_on); }
CF_INLINE bool pop_text_effect_active() { return cf_pop_text_effect_active(); }
CF_INLINE bool peek_text_effect_active() { return cf_peek_text_effect_active(); }
CF_INLINE void push_text_vertical_layout(bool layout_vertically) { cf_push_text_vertical_layout(layout_vertically); }
CF_INLINE bool pop_text_vertical_layout() { return cf_pop_text_vertical_layout(); }
CF_INLINE bool peek_text_vertical_layout() { return cf_peek_text_vertical_layout(); }
CF_INLINE void push_text_curves(bool curves_on) { cf_push_text_curves(curves_on); }
CF_INLINE bool pop_text_curves() { return cf_pop_text_curves(); }
CF_INLINE bool peek_text_curves() { return cf_peek_text_curves(); }
CF_INLINE void push_text_stroke(float stroke) { cf_push_text_stroke(stroke); }
CF_INLINE float pop_text_stroke() { return cf_pop_text_stroke(); }
CF_INLINE float peek_text_stroke() { return cf_peek_text_stroke(); }

CF_INLINE void draw_push_blend(CF_DrawBlend blend) { cf_draw_push_blend(blend); }
CF_INLINE CF_DrawBlend draw_pop_blend() { return cf_draw_pop_blend(); }
CF_INLINE CF_DrawBlend draw_peek_blend() { return cf_draw_peek_blend(); }
CF_INLINE void draw_push_viewport(CF_Rect viewport) { cf_draw_push_viewport(viewport); }
CF_INLINE CF_Rect draw_pop_viewport() { return cf_draw_pop_viewport(); }
CF_INLINE CF_Rect draw_peek_viewport() { return cf_draw_peek_viewport(); }
CF_INLINE void draw_push_scissor(CF_Rect scissor) { cf_draw_push_scissor(scissor); }
CF_INLINE CF_Rect draw_pop_scissor() { return cf_draw_pop_scissor(); }
CF_INLINE CF_Rect draw_peek_scissor() { return cf_draw_peek_scissor(); }
CF_INLINE void draw_push_render_state(CF_RenderState render_state) { cf_draw_push_render_state(render_state); }
CF_INLINE CF_RenderState draw_pop_render_state() { return cf_draw_pop_render_state(); }
CF_INLINE CF_RenderState draw_peek_render_state() { return cf_draw_peek_render_state(); }
CF_INLINE void draw_set_atlas_dimensions(int width_in_pixels, int height_in_pixels) { cf_draw_set_atlas_dimensions(width_in_pixels, height_in_pixels); }
CF_INLINE CF_Shader make_draw_shader(const char* path) { return cf_make_draw_shader(path); }
CF_INLINE CF_Shader make_draw_shader_from_source(const char* src) { return cf_make_draw_shader_from_source(src); }
CF_INLINE CF_Shader make_draw_shader_from_bytecode(CF_DrawShaderBytecode bytecode) { return cf_make_draw_shader_from_bytecode(bytecode); }
CF_INLINE void draw_push_shader(CF_Shader shader) { cf_draw_push_shader(shader); }
CF_INLINE CF_Shader draw_pop_shader() { return cf_draw_pop_shader(); }
CF_INLINE CF_Shader draw_peek_shader() { return cf_draw_peek_shader(); }
CF_INLINE void draw_push_alpha_discard(bool true_to_enable_alpha_discard) { return cf_draw_push_alpha_discard(true_to_enable_alpha_discard); }
CF_INLINE bool draw_pop_alpha_discard() { return cf_draw_pop_alpha_discard(); }
CF_INLINE bool draw_peek_alpha_discard() { return cf_draw_peek_alpha_discard(); }
CF_INLINE void draw_push_filter(CF_DrawFilterMode mode) { cf_draw_push_filter(mode); }
CF_INLINE CF_DrawFilterMode draw_pop_filter() { return cf_draw_pop_filter(); }
CF_INLINE CF_DrawFilterMode draw_peek_filter() { return cf_draw_peek_filter(); }
CF_INLINE void draw_push_sprite_edge(CF_SpriteEdge edge) { cf_draw_push_sprite_edge(edge); }
CF_INLINE CF_SpriteEdge draw_pop_sprite_edge() { return cf_draw_pop_sprite_edge(); }
CF_INLINE CF_SpriteEdge draw_peek_sprite_edge() { return cf_draw_peek_sprite_edge(); }
CF_INLINE void draw_set_texture(const char* name, CF_Texture texture) { cf_draw_set_texture(name, texture); }
CF_INLINE void draw_set_uniform(const char* name, void* data, CF_UniformType type, int array_length) { cf_draw_set_uniform(name, data, type, array_length); }
CF_INLINE void draw_set_uniform(const char* name, int val) { cf_draw_set_uniform_int(name, val); }
CF_INLINE void draw_set_uniform(const char* name, float val) { cf_draw_set_uniform_float(name, val); }
CF_INLINE void draw_set_uniform(const char* name, v2 val) { cf_draw_set_uniform_v2(name, val); }
CF_INLINE void draw_set_uniform(const char* name, CF_Color val) { cf_draw_set_uniform_color(name, val); }

CF_INLINE v2 draw_mul(v2 v) { return cf_draw_mul(v); }
CF_INLINE void draw_transform(CF_M3x2 m) { cf_draw_transform(m); }
CF_INLINE void draw_scale(float w, float h) { cf_draw_scale(w, h); }
CF_INLINE void draw_scale(v2 scale) { cf_draw_scale_v2(scale); }
CF_INLINE void draw_translate(float x, float y) { cf_draw_translate(x, y); }
CF_INLINE void draw_translate(v2 pos) { cf_draw_translate_v2(pos); }
CF_INLINE void draw_rotate(float radians) { cf_draw_rotate(radians); }
CF_INLINE void draw_TSR(v2 pos, v2 scale, float radians) { cf_draw_TSR(pos, scale, radians); }
CF_INLINE void draw_TSR_absolute(v2 pos, v2 scale, float radians) { cf_draw_TSR_absolute(pos, scale, radians); }
CF_INLINE void draw_push() { cf_draw_push(); }
CF_INLINE void draw_pop() { cf_draw_pop(); }
CF_INLINE CF_M3x2 draw_peek() { return cf_draw_peek(); }
CF_INLINE void draw_projection(CF_M3x2 projection) { cf_draw_projection(projection); }
CF_INLINE v2 world_to_screen(v2 point) { return cf_world_to_screen(point); }
CF_INLINE v2 screen_to_world(v2 point) { return cf_screen_to_world(point); }
CF_INLINE CF_Aabb screen_bounds_to_world() { return cf_screen_bounds_to_world(); }
CF_INLINE void draw_canvas(CF_Canvas canvas, CF_V2 position, CF_V2 scale) { cf_draw_canvas(canvas, position, scale); }
CF_INLINE void draw_canvas(CF_Canvas canvas, float x, float y, float sx, float sy) { cf_draw_canvas(canvas, V2(x,y), V2(sx,sy)); }

CF_INLINE void render_to(CF_Canvas canvas, bool clear = false) { cf_render_to(canvas, clear); }
CF_INLINE void render_layers_to(CF_Canvas canvas, int layer_lo, int layer_hi, bool clear = false) { cf_render_layers_to(canvas, layer_lo, layer_hi, clear); }

CF_INLINE CF_TemporaryImage fetch_image(const CF_Sprite* sprite) { return cf_fetch_image(sprite); }
CF_INLINE CF_TemporaryImage fetch_image(const CF_Sprite& sprite) { return cf_fetch_image(&sprite); }

CF_INLINE void register_premade_atlas(const char* png_path, int sub_image_count, CF_AtlasSubImage* sub_images) { cf_register_premade_atlas(png_path, sub_image_count, sub_images); }
CF_INLINE CF_Sprite make_premade_sprite(uint64_t image_id) { return cf_make_premade_sprite(image_id); }

}

#endif // CF_CPP

#endif // CF_DRAW_H
