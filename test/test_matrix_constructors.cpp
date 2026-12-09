/*
    Cute Framework
    Copyright (C) 2026 Randy Gaul https://randygaul.github.io/

    This software is dual-licensed with zlib or Unlicense, check LICENSE.txt for more info
*/

// Matrix constructors from a matrix of another size and mat2(vec4), run on the GPU: each
// backend's shader language spells them differently (see test_matrix_from_matrix in
// tools/cute_spirv_test.c), so the elements are read back as colors.

#include "test_harness.h"
#include "test_app_shared.h"

#include <cute.h>

using namespace Cute;

#define W 64
#define H 64

static const char* s_vs =
"layout (location = 0) in vec2 in_pos;\n"
"layout (location = 0) out vec2 v_pos;\n"
"void main() { v_pos = in_pos; gl_Position = vec4(in_pos, 0, 1); }\n";

// Left half: shrinking, then widening back with the identity. Right half: mat2(vec4) and
// a mat2 widened to mat3.
static const char* s_fs =
"layout (location = 0) in vec2 v_pos;\n"
"layout (location = 0) out vec4 result;\n"
"layout (set = 3, binding = 0) uniform uniform_block {\n"
"    mat4 u_m;\n"
"    vec4 u_v;\n"
"};\n"
"void main() {\n"
"    mat3 m3 = mat3(u_m);\n"
"    mat2 m2 = mat2(u_m);\n"
"    mat4 g4 = mat4(m3);\n"
"    mat4 g4b = mat4(m2);\n"
"    mat3 g3 = mat3(m2);\n"
"    mat2 v2 = mat2(u_v);\n"
"    vec4 left = vec4(m3[2].y, g4[3].w * g4[2].x + g4[2].w, g4b[1].y + g4b[2].z * 0.25 + g4b[2].x, 1.0);\n"
"    vec4 right = vec4(v2[1].x, v2[0].y, g3[2].z * 0.5 + g3[2].x + g3[0].y, 1.0);\n"
"    result = v_pos.x < 0.0 ? left : right;\n"
"}\n";

static bool s_is(CF_Pixel p, int r, int g, int b)
{
	return cf_abs(p.colors.r - r) < 6 && cf_abs(p.colors.g - g) < 6 && cf_abs(p.colors.b - b) < 6;
}

TEST_CASE(test_matrix_from_matrix_constructors)
{
	if (!test_make_app(W, H)) return true; // Headless CI: no display/GPU.

	struct Vertex { float x, y; };
	Vertex verts[6] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
	CF_VertexAttribute attrs[1] = { };
	attrs[0].name = "in_pos";
	attrs[0].format = CF_VERTEX_FORMAT_FLOAT2;
	attrs[0].offset = 0;
	CF_Mesh mesh = cf_make_mesh(sizeof(verts), attrs, 1, sizeof(Vertex));
	cf_mesh_update_vertex_data(mesh, verts, 6);

	CF_Shader shader = cf_make_shader_from_source(s_vs, s_fs);
	REQUIRE(shader.id);
	CF_Material material = cf_make_material();
	CF_Canvas canvas = cf_make_canvas(cf_canvas_defaults(W, H));
	CF_Pixel* px = (CF_Pixel*)cf_alloc(W * H * (int)sizeof(CF_Pixel));

	// Column c, row r holds (c * 4 + r + 1) / 20, so every element is distinct.
	CF_M4x4 m;
	for (int k = 0; k < 16; ++k) m.elements[k] = (k + 1) / 20.0f;
	float v[4] = { 0.1f, 0.2f, 0.6f, 0.8f };
	cf_material_set_uniform_fs(material, "u_m", &m, CF_UNIFORM_TYPE_MAT4, 1);
	cf_material_set_uniform_fs(material, "u_v", v, CF_UNIFORM_TYPE_FLOAT4, 1);

	cf_app_update(NULL);
	cf_apply_canvas(canvas, true);
	cf_apply_mesh(mesh);
	cf_apply_shader(shader, material);
	cf_draw_elements();
	cf_app_draw_onto_screen(false);

	CF_Readback rb = cf_canvas_readback(canvas);
	REQUIRE(rb.id);
	while (!cf_readback_ready(rb)) {}
	cf_readback_data(rb, px, W * H * (int)sizeof(CF_Pixel));
	cf_destroy_readback(rb);

	// Left: m[2][1] = 0.5; 1 * m[2][0] + 0 = 0.45; m[1][1] + 1 * 0.25 + 0 = 0.55.
	REQUIRE(s_is(px[(H / 2) * W + W / 4], 128, 115, 140));
	// Right: v.z = 0.6; v.y = 0.2; 1 * 0.5 + 0 + m[0][1] = 0.6.
	REQUIRE(s_is(px[(H / 2) * W + (3 * W) / 4], 153, 51, 153));

	cf_free(px);
	cf_destroy_canvas(canvas);
	cf_destroy_material(material);
	cf_destroy_shader(shader);
	cf_destroy_mesh(mesh);
	test_destroy_app();
	return true;
}

TEST_SUITE(test_matrix_constructors)
{
	RUN_TEST_CASE(test_matrix_from_matrix_constructors);
}
