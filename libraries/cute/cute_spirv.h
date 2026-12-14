/*
	------------------------------------------------------------------------------
		Licensing information can be found at the end of the file.
	------------------------------------------------------------------------------

	cute_spirv.h - v1.15

	To create implementation (the function definitions)
		#define CUTE_SPIRV_IMPLEMENTATION
	in *one* C/CPP file (translation unit) that includes this file

	HARD DEPENDENCY

		This header requires cute/ckit.h (strings, interning, hashtables, dynamic
		arrays) to be included *before* it, and CKIT_IMPLEMENTATION must be provided
		by some TU in the program:

			#define CKIT_IMPLEMENTATION // (in exactly one TU)
			#include "cute/ckit.h"
			#define CUTE_SPIRV_IMPLEMENTATION
			#include "cute/cute_spirv.h"

	SUMMARY

		cute_spirv.h is a single-file header that compiles a well-defined subset of
		GLSL 450 ("CF-GLSL", see Cute Framework's docs/topics/glsl_support.md)
		directly to SPIR-V 1.3 for Vulkan 1.1+, with zero external dependencies.

		It performs zero optimization by design. Every terminal consumer of a
		shader (Vulkan drivers, Metal's compiler, D3D compilers, GL drivers,
		SPIRV-Cross) runs its own full optimizing compiler, so emission here is
		deliberately naive: locals are OpVariables, expressions are load/store
		straight-line code, no SSA construction, no optimizer. This keeps the
		compiler small, fast, and easy to hack on.

		Usage:

			CSPV_Result result = cspv_compile(source, CSPV_STAGE_FRAGMENT);
			if (result.success) { use result.spirv / result.word_count / result.reflection }
			else                { report result.error_message                              }
			cspv_free(&result);

		Use cspv_compile_ex to provide #include resolution, preprocessor defines,
		and to request the preprocessed source.

	LIMITATIONS

		Supports vertex, fragment, and compute stages and the GLSL feature set
		used by Cute Framework's shaders (full expression grammar, control flow,
		functions with overloads, structs, arrays, matrices, uniform blocks,
		SSBOs with runtime array tails, samplers, storage images, atomics,
		barriers, shared memory, and a full preprocessor with #include).

		Not supported: doubles, non-square matrices, geometry/tessellation
		stages, multi-dimensional arrays, out/inout function parameters, # and
		## preprocessor operators. The subset is documented precisely in CF's
		docs and grows on request.

		samplerCube, sampler3D, sampler2DArray and the shadow samplers
		(sampler2DShadow, samplerCubeShadow, sampler2DArrayShadow) are
		supported through texture()/textureLod on every backend, and textureGrad
		(explicit gradients, any stage) on all but the wide shadow dims. textureSize
		works on every sampler dim (ivec3 for array/3D dims), texelFetch on
		sampler2D/sampler2DArray/sampler3D (GLSL defines none for samplerCube
		or shadow samplers), and textureOffset on sampler2D/sampler2DArray.

	Revision history:
		1.00 (07/21/2026) initial release: preprocessor, full CF-GLSL subset,
		                  reflection, 700+ check test suite
		1.01 (07/22/2026) GLSL ES 3.00 transpiler backend (CSPV_Options.emit_glsl300),
		                  replacing SPIRV-Cross for CF's GLES3/WebGL2 path. Emits
		                  straight from the checked AST -- no SPIR-V decompilation.
		                  Inserts the explicit conversions ES requires (ES has no
		                  implicit int -> float), renames varyings to location-keyed
		                  canonical names for cross-stage linking, and applies the
		                  y-flip + depth-range fixups in a main() wrapper.
		1.02 (07/22/2026) HLSL SM 5.1 transpiler backend (CSPV_Options.emit_hlsl),
		                  targeting SDL_GPU's D3D12 register-space contract so
		                  DXBC compiled by the system FXC replaces SPIRV-Cross +
		                  DXC. Shares the printer core with the GLSL backend;
		                  adds mul() for matrix products, packoffset-exact
		                  cbuffers, std430-padded buffer structs, split
		                  Texture2D/SamplerState pairs, and stage IO wrappers.
		1.03 (07/23/2026) MSL transpiler backend (CSPV_Options.emit_msl) following
		                  SDL_GPU's Metal binding contract. MSL's C++ nature keeps
		                  it close to GLSL (column-major matrices, native
		                  operators); mutable globals dissolve into a shader
		                  struct whose methods are the user's functions, so no
		                  state threading is needed. Compute reflection now
		                  carries local_size so Metal pipelines can dispatch.
		1.04 (08/02/2026) samplerCube/sampler3D/sampler2DArray/sampler2DShadow across
		                  SPIR-V, ES 3.00, HLSL and MSL backends (texture/textureLod;
		                  comparison fetches are level-zero everywhere).
		1.05 (08/02/2026) Sized arrays in uniform/buffer blocks (`mat4 u_bones[6];`),
		                  vec4/ivec4/uvec4/mat4 elements, dynamic indexing, across
		                  all four backends -- the skinning palette case. Element
		                  set chosen so std140, std430, HLSL cbuffer, and MSL
		                  natural strides all coincide.
		1.06 (08/03/2026) samplerCubeShadow (vec4 direction + reference coordinate,
		                  comparison fetches level-zero like the other shadow dims)
		                  and matrix addition/subtraction (decomposed per column
		                  for SPIR-V; native in every transpiler).
		1.07 (08/03/2026) sampler2DArrayShadow (vec4 uv + layer + reference, the
		                  hardware-PCF cascaded-shadow-map sampler) across all four
		                  backends, and the image-op intrinsics widened past 2D:
		                  textureSize on every sampler dim, texelFetch on
		                  sampler2DArray/sampler3D, textureOffset on sampler2DArray.
		1.08 (08/04/2026) GLSL ES 3.00 output emulates readonly storage buffers as
		                  RGBA32UI texture fetches (anonymous single runtime
		                  vec4/uvec4 array blocks -- CF's documented storage
		                  pattern): the block emits as a stage-pooled usampler2D
		                  (u_{vs,fs}_storage_<slot>), index sites rewrite to
		                  bit-exact texelFetch, and unsupported shapes (scalar
		                  tails, .length(), bare references) error clearly.
		1.09 (09/15/2026) textureGrad across all four backends: explicit-gradient
		                  sampling (SPIR-V Grad operands, HLSL SampleGrad, MSL
		                  gradient2d/gradientcube/gradient3d, native in ES 3.00) on
		                  sampler2D/Cube/3D/2DArray/2DShadow, legal in every stage.
		1.10 (10/04/2026) GLSL ES 3.00 output for compute shaders: a capture-pass
		                  fragment shader (one fragment per invocation; each storage
		                  write site captured into cspv_value/cspv_target, gated on
		                  u_cspv_site) with reflection.write_sites/loaded_images for
		                  the runtime's scatter. Storage buffers read as std430 words
		                  through u_cs_storage_<rank>; imageLoad reads a same-named
		                  sampler. Shared memory, barriers, atomics, writes in loops
		                  or outside main, and vec3 writes are compile errors.
		1.11 (10/05/2026) WGSL transpiler backend (CSPV_Options.emit_wgsl) for WebGPU, all
		                  stages, with its own printer over the shared AST. CF set N is
		                  @group(N); bindings inside a group follow CF's resource order
		                  (sampled texture i at 2i with its sampler at 2i+1, then storage
		                  textures, then storage buffers; uniform slot u at u), reported in
		                  reflection.wgsl_bindings. Read+write storage images without
		                  WebGPU read_write access split into a write-only storage texture
		                  plus a texture_2d load side (reflection.wgsl_splits). Atomics,
		                  shared memory, out/inout parameters, overloads, fall-through
		                  switches and std140/std430 layouts are all carried across.
		1.12 (12/06/2026) image3D storage images on every backend (SPIR-V Dim3D, HLSL
		                  RWTexture3D/Texture3D, MSL texture3d, WGSL texture_storage_3d
		                  with a texture_3d load side when split; the ES 3.00 capture
		                  pass rejects them) with ivec3 coordinates and sizes, and the
		                  r8/rg8 image formats. Fix: HLSL imageLoad of an image with
		                  fewer than four components (r32f, rg16f, r32ui, ...) returned
		                  the narrow value instead of GLSL's texel padded with (0, 0, 1),
		                  so `vec4 v = imageLoad(img, p)` splatted red or failed to
		                  compile; imageStore now writes just the image's components.
		1.13 (12/06/2026) Integer bit functions (bitCount, findLSB, findMSB,
		                  bitfieldExtract, bitfieldInsert, bitfieldReverse; ES 3.00
		                  rejects them), bool <-> number constructor conversions,
		                  function prototypes (a call cycle through one is an error),
		                  integer constant expressions in layout qualifiers (constant
		                  folding now rejects division by zero and folds uint operands
		                  as unsigned), and uimage2D for the unsigned integer formats
		                  (iimage2D errors: there are no signed ones). HLSL buffer
		                  _len() helpers no longer clash with a buffer named c or s.
		1.14 (12/06/2026) Atomic results used in expressions on HLSL and MSL: such an
		                  atomic runs just before its statement into a temporary
		                  (HLSL's Interlocked* return the original value through an
		                  out parameter); where moving it could change what the
		                  statement does, it is a compile error. MSL atomicCompSwap
		                  (a retry loop over the weak compare-exchange) and atomic
		                  destinations cast by their own type, not the operand's.
		1.15 (12/08/2026) Matrix constructors from a matrix of another size (mat3(m4),
		                  mat4(m3): the overlapping elements, the rest from the
		                  identity) and mat2(vec4). Images are declared as SDL_GPU
		                  binds them: a readonly image is a sampled image in SPIR-V,
		                  and MSL declares an image nothing loads from access::write
		                  (imageLoad of a writeonly image and imageStore to a
		                  readonly one are errors). Fixes: bitfieldExtract/Insert
		                  with literal operands on HLSL and a field of 0 bits on
		                  MSL, matrix * bool is an error again, and an MSL atomic
		                  temporary no longer breaks a switch case.
		1.16 (12/13/2026) A compile that fails no longer leaks: the preprocessor's
		                  state and the scratch of half-built functions, calls,
		                  constructors and blocks belong to the context or its
		                  arena, so the error longjmp strands nothing. A redefined
		                  or #undef'd function-like macro frees its parameter list.
*/
#ifndef CUTE_SPIRV_H
#define CUTE_SPIRV_H
#ifndef CKIT_H
#error "cute_spirv.h requires cute/ckit.h -- include it first"
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifndef CSPV_API
#define CSPV_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum CSPV_Stage
{
	CSPV_STAGE_VERTEX,
	CSPV_STAGE_FRAGMENT,
	CSPV_STAGE_COMPUTE,
} CSPV_Stage;

// Data types for reflection. Values intentionally match CF_ShaderInfoDataType in
// cute_shader_bytecode.h so the CF glue can cast directly.
typedef enum CSPV_DataType
{
	CSPV_TYPE_UNKNOWN = 0,
	CSPV_TYPE_SINT    = 1,
	CSPV_TYPE_UINT    = 2,
	CSPV_TYPE_FLOAT   = 3,
	CSPV_TYPE_SINT2   = 4,
	CSPV_TYPE_UINT2   = 5,
	CSPV_TYPE_FLOAT2  = 6,
	CSPV_TYPE_SINT3   = 7,
	CSPV_TYPE_UINT3   = 8,
	CSPV_TYPE_FLOAT3  = 9,
	CSPV_TYPE_SINT4   = 10,
	CSPV_TYPE_UINT4   = 11,
	CSPV_TYPE_FLOAT4  = 12,
	CSPV_TYPE_MAT4    = 13,
} CSPV_DataType;

typedef struct CSPV_ReflectionResource
{
	const char* name; // Interned; outlives the result.
	int set;
	int binding;
	bool readonly;
} CSPV_ReflectionResource;

typedef struct CSPV_ReflectionMember
{
	const char* name;
	CSPV_DataType type;
	int offset;
	int array_length; // 1 for non-arrays.
} CSPV_ReflectionMember;

typedef struct CSPV_ReflectionBlock
{
	const char* name;
	int set;
	int binding;
	int size;         // std140 size in bytes.
	int num_members;
	int first_member; // Index into CSPV_Reflection.members.
} CSPV_ReflectionBlock;

typedef struct CSPV_ReflectionInput
{
	const char* name;
	int location;
	CSPV_DataType type;
} CSPV_ReflectionInput;

// A compute shader transpiled to GLSL ES 3.00 runs as a fragment "capture" pass, one fragment
// per invocation, that records each storage write instead of performing it; the host then
// scatters the records into their destinations (see cspv_emit_glsl300). Each textual write --
// an imageStore, or an assignment into a storage-buffer element or member -- is one site.
typedef enum CSPV_WriteKind { CSPV_WRITE_IMAGE, CSPV_WRITE_BUFFER } CSPV_WriteKind;
typedef enum CSPV_WriteType { CSPV_WRITE_FLOAT, CSPV_WRITE_UINT, CSPV_WRITE_INT } CSPV_WriteType;

typedef struct CSPV_WriteSite
{
	CSPV_WriteKind kind;
	const char* name;    // Interned: the image variable, or the buffer block's instance name (anonymous: its array member).
	int set;
	int binding;
	int rank;            // Buffers: the N of u_cs_storage_N. Images: rank among set-1 images by binding.
	int words;           // 32-bit words written: 1, 2 or 4 (images: 4).
	CSPV_WriteType type; // How the destination stores the bits (images by format; buffers UINT).
	int image_format;    // Images: the SPIR-V ImageFormat of the layout qualifier. Buffers: 0.
} CSPV_WriteSite;

// WGSL output (emit_wgsl): one entry per emitted @group/@binding. CF set N is @group(N).
// Inside a resource group, sampled texture i (binding order) is @binding(2i) and its sampler
// @binding(2i+1); storage textures j follow at 2n+j, storage buffers k at 2n+m+k, then the
// load sides of split storage images. Inside a uniform group, block slot u is @binding(u).
typedef enum CSPV_WgslBindingKind
{
	CSPV_WGSL_SAMPLED_TEXTURE,    // texture_2d/cube/3d/2d_array<f32|u32>, or texture_depth_*.
	CSPV_WGSL_SAMPLER,            // sampler, or sampler_comparison (`comparison`).
	CSPV_WGSL_STORAGE_TEXTURE,    // texture_storage_2d/3d<format, access>.
	CSPV_WGSL_STORAGE_BUFFER,     // var<storage, read> or var<storage, read_write>.
	CSPV_WGSL_UNIFORM_BUFFER,     // var<uniform>; std140-equivalent layout.
	CSPV_WGSL_SPLIT_LOAD_TEXTURE, // texture_2d/3d<f32|u32>: the load side of a split storage image.
} CSPV_WgslBindingKind;

typedef enum CSPV_WgslTextureDim
{
	CSPV_WGSL_DIM_2D,
	CSPV_WGSL_DIM_CUBE,
	CSPV_WGSL_DIM_3D,
	CSPV_WGSL_DIM_2D_ARRAY,
} CSPV_WgslTextureDim;

typedef enum CSPV_WgslSampleType
{
	CSPV_WGSL_SAMPLE_FLOAT,
	CSPV_WGSL_SAMPLE_UINT,
	CSPV_WGSL_SAMPLE_DEPTH,
} CSPV_WgslSampleType;

typedef enum CSPV_WgslAccess
{
	CSPV_WGSL_ACCESS_READ,
	CSPV_WGSL_ACCESS_WRITE,
	CSPV_WGSL_ACCESS_READ_WRITE,
} CSPV_WgslAccess;

typedef struct CSPV_WgslBinding
{
	const char* name;                // Interned: the sampler, image, or block this binding serves.
	int set;                         // CF set, equal to the WGSL @group.
	int slot;                        // The resource's GLSL binding in its set.
	int binding;                     // The WGSL @binding.
	CSPV_WgslBindingKind kind;
	CSPV_WgslTextureDim dim;         // Sampled, storage and split-load textures.
	CSPV_WgslSampleType sample_type; // Sampled and split-load textures.
	bool comparison;                 // Samplers: sampler_comparison.
	CSPV_WgslAccess access;          // Storage textures and storage buffers.
	int image_format;                // Storage and split-load textures: SPIR-V ImageFormat (as CSPV_WriteSite).
	const char* format;              // Storage and split-load textures: the WGSL texel format ("rgba16float").
} CSPV_WgslBinding;

// A storage image both loaded and stored whose format has no WebGPU read_write storage access
// (anything but r32f/r32ui). Its stores go to a write-only storage texture at store_binding;
// its loads read a texture_2d at load_binding, which the host binds to a copy of the image
// taken before the dispatch (WebGPU forbids one texture as storage-write and sampled at once).
typedef struct CSPV_WgslSplit
{
	const char* name; // Interned image name.
	int set;
	int store_binding;
	int load_binding;
} CSPV_WgslSplit;

typedef struct CSPV_Reflection
{
	CK_DYNA CSPV_ReflectionResource* samplers;        // Combined image samplers.
	CK_DYNA CSPV_ReflectionResource* storage_images;  // image2D/image3D uniforms.
	CK_DYNA CSPV_ReflectionResource* storage_buffers; // SSBOs.
	CK_DYNA CSPV_ReflectionBlock* uniform_blocks;
	CK_DYNA CSPV_ReflectionMember* uniform_members;   // All blocks, tightly packed.
	CK_DYNA CSPV_ReflectionInput* inputs;             // Vertex stage attribute inputs.
	int local_size[3];                                // Compute workgroup size (zero for non-compute).
	// Compute + emit_glsl300 only:
	CK_DYNA CSPV_WriteSite* write_sites;              // Site k is selected by u_cspv_site == k.
	CK_DYNA const char** loaded_images;               // Interned names of images read (imageLoad/imageSize): bind as samplers.
	// emit_wgsl only:
	CK_DYNA CSPV_WgslBinding* wgsl_bindings;          // Every @group/@binding the WGSL declares.
	CK_DYNA CSPV_WgslSplit* wgsl_splits;              // Split read+write storage images.
} CSPV_Reflection;

typedef struct CSPV_Result
{
	bool success;

	// On failure - a ckit string with file:line info.
	CK_SDYNA char* error_message;

	// On success - the SPIR-V module as a ckit dynamic array (word_count == asize).
	CK_DYNA uint32_t* spirv;
	size_t word_count;

	// On success - reflection data (ckit arrays; names are interned strings).
	CSPV_Reflection reflection;

	// On success, when CSPV_Options.return_preprocessed was set - a ckit string.
	CK_SDYNA char* preprocessed;

	// On success, when CSPV_Options.emit_glsl300 was set - the shader transpiled
	// to GLSL ES 3.00 source (a ckit string), ready for glShaderSource.
	CK_SDYNA char* glsl300;

	// On success, when CSPV_Options.emit_hlsl was set - the shader transpiled to
	// HLSL (a ckit string) targeting Shader Model 5.1 and SDL_GPU's D3D12
	// register-space contract; compile with FXC (entry point "main").
	CK_SDYNA char* hlsl;

	// On success, when CSPV_Options.emit_msl was set - the shader transpiled to
	// MSL (a ckit string) following SDL_GPU's Metal binding contract; hand the
	// source to SDL_CreateGPUShader as SDL_GPU_SHADERFORMAT_MSL with entry
	// point "main0" (MSL reserves `main`).
	CK_SDYNA char* msl;

	// On success, when CSPV_Options.emit_wgsl was set - the shader transpiled to WGSL
	// (a ckit string) for WebGPU, entry point "main", bindings as described at
	// CSPV_WgslBinding (reflection.wgsl_bindings / wgsl_splits).
	CK_SDYNA char* wgsl;
} CSPV_Result;

typedef struct CSPV_Define
{
	const char* name;
	const char* value; // May be NULL (defined with no value, e.g. for #ifdef).
} CSPV_Define;

typedef struct CSPV_Options
{
	int num_defines;
	CSPV_Define* defines;

	// Resolve an #include to file content, or return NULL if not found. The returned
	// string must stay alive for the duration of cspv_compile_ex. Each unique path is
	// included at most once (automatic include guards, matching CF's shader system).
	const char* (*include_resolve)(const char* path, void* user);
	void* user;

	// When set, CSPV_Result.preprocessed carries the preprocessed source.
	bool return_preprocessed;

	// When set, stop after preprocessing: CSPV_Result.preprocessed is filled and no
	// parsing or code generation runs (spirv/reflection stay empty). Useful for
	// resource scanning over comment-stripped, macro-expanded source.
	bool preprocess_only;

	// Optional: map an include path to a different name in error messages (e.g.
	// show the user's shader path instead of an internal stub name). Return NULL
	// to keep the path as-is.
	const char* (*display_name)(const char* path, void* user);

	// When set, CSPV_Result.glsl300 carries the shader transpiled to GLSL ES 3.00
	// (readonly storage buffers emulate as texture fetches). A compute shader becomes
	// the capture-pass fragment shader described at CSPV_WriteSite; shared memory,
	// barriers and atomics are rejected, as GLES 3.0 cannot run them.
	bool emit_glsl300;

	// When set, CSPV_Result.hlsl carries the shader transpiled to HLSL SM 5.1
	// following SDL_GPU's D3D12 register-space contract (all stages).
	bool emit_hlsl;

	// When set, CSPV_Result.msl carries the shader transpiled to MSL following
	// SDL_GPU's Metal binding contract (all stages).
	bool emit_msl;

	// When set, CSPV_Result.wgsl carries the shader transpiled to WGSL for WebGPU (all
	// stages), with reflection.wgsl_bindings / wgsl_splits describing its bind groups.
	bool emit_wgsl;
} CSPV_Options;

CSPV_API CSPV_Result cspv_compile(const char* source, CSPV_Stage stage);
CSPV_API CSPV_Result cspv_compile_ex(const char* source, CSPV_Stage stage, const CSPV_Options* opts);
CSPV_API void cspv_free(CSPV_Result* result);

#ifdef __cplusplus
}
#endif

#endif // CUTE_SPIRV_H

//--------------------------------------------------------------------------------------------------

#ifdef CUTE_SPIRV_IMPLEMENTATION
#ifndef CUTE_SPIRV_IMPLEMENTATION_ONCE
#define CUTE_SPIRV_IMPLEMENTATION_ONCE

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <setjmp.h>

//--------------------------------------------------------------------------------------------------
// SPIR-V constants. Hand-written from the SPIR-V 1.3 spec so no external headers are needed.

#define CSPV_MAGIC   0x07230203u
#define CSPV_VERSION 0x00010300u // 1.3

enum
{
	CSpvOpName                 = 5,
	CSpvOpMemberName           = 6,
	CSpvOpExtInstImport        = 11,
	CSpvOpExtInst              = 12,
	CSpvOpMemoryModel          = 14,
	CSpvOpEntryPoint           = 15,
	CSpvOpExecutionMode        = 16,
	CSpvOpCapability           = 17,
	CSpvOpTypeVoid             = 19,
	CSpvOpTypeBool             = 20,
	CSpvOpTypeInt              = 21,
	CSpvOpTypeFloat            = 22,
	CSpvOpTypeVector           = 23,
	CSpvOpTypeMatrix           = 24,
	CSpvOpTypeImage            = 25,
	CSpvOpTypeSampledImage     = 27,
	CSpvOpTypeArray            = 28,
	CSpvOpTypeRuntimeArray     = 29,
	CSpvOpTypeStruct           = 30,
	CSpvOpTypePointer          = 32,
	CSpvOpTypeFunction         = 33,
	CSpvOpDecorate             = 71,
	CSpvOpMemberDecorate       = 72,
	CSpvOpConstantTrue         = 41,
	CSpvOpConstantFalse        = 42,
	CSpvOpConstant             = 43,
	CSpvOpConstantComposite    = 44,
	CSpvOpFunction             = 54,
	CSpvOpFunctionParameter    = 55,
	CSpvOpFunctionEnd          = 56,
	CSpvOpFunctionCall         = 57,
	CSpvOpVariable             = 59,
	CSpvOpLoad                 = 61,
	CSpvOpStore                = 62,
	CSpvOpAccessChain          = 65,
	CSpvOpArrayLength          = 68,
	CSpvOpVectorShuffle        = 79,
	CSpvOpCompositeConstruct   = 80,
	CSpvOpCompositeExtract     = 81,
	CSpvOpCompositeInsert      = 82,
	CSpvOpTranspose            = 84,
	CSpvOpImageSampleImplicitLod = 87,
	CSpvOpImageSampleExplicitLod = 88,
	CSpvOpImageSampleDrefImplicitLod = 89,
	CSpvOpImageSampleDrefExplicitLod = 90,
	CSpvOpImageFetch           = 95,
	CSpvOpImageRead            = 98,
	CSpvOpImageWrite           = 99,
	CSpvOpImage                = 100,
	CSpvOpImageQuerySizeLod    = 103,
	CSpvOpImageQuerySize       = 104,
	CSpvOpConvertFToU          = 109,
	CSpvOpConvertFToS          = 110,
	CSpvOpConvertSToF          = 111,
	CSpvOpConvertUToF          = 112,
	CSpvOpBitcast              = 124,
	CSpvOpSNegate              = 126,
	CSpvOpFNegate              = 127,
	CSpvOpIAdd                 = 128,
	CSpvOpFAdd                 = 129,
	CSpvOpISub                 = 130,
	CSpvOpFSub                 = 131,
	CSpvOpIMul                 = 132,
	CSpvOpFMul                 = 133,
	CSpvOpUDiv                 = 134,
	CSpvOpSDiv                 = 135,
	CSpvOpFDiv                 = 136,
	CSpvOpUMod                 = 137,
	CSpvOpSMod                 = 139,
	CSpvOpFMod                 = 141,
	CSpvOpVectorTimesScalar    = 142,
	CSpvOpMatrixTimesScalar    = 143,
	CSpvOpVectorTimesMatrix    = 144,
	CSpvOpMatrixTimesVector    = 145,
	CSpvOpMatrixTimesMatrix    = 146,
	CSpvOpDot                  = 148,
	CSpvOpAny                  = 154,
	CSpvOpAll                  = 155,
	CSpvOpLogicalEqual         = 164,
	CSpvOpLogicalNotEqual      = 165,
	CSpvOpLogicalOr            = 166,
	CSpvOpLogicalAnd           = 167,
	CSpvOpLogicalNot           = 168,
	CSpvOpSelect               = 169,
	CSpvOpIEqual               = 170,
	CSpvOpINotEqual            = 171,
	CSpvOpUGreaterThan         = 172,
	CSpvOpSGreaterThan         = 173,
	CSpvOpUGreaterThanEqual    = 174,
	CSpvOpSGreaterThanEqual    = 175,
	CSpvOpULessThan            = 176,
	CSpvOpSLessThan            = 177,
	CSpvOpULessThanEqual       = 178,
	CSpvOpSLessThanEqual       = 179,
	CSpvOpFOrdEqual            = 180,
	CSpvOpFUnordNotEqual       = 183,
	CSpvOpFOrdLessThan         = 184,
	CSpvOpFOrdGreaterThan      = 186,
	CSpvOpFOrdLessThanEqual    = 188,
	CSpvOpFOrdGreaterThanEqual = 190,
	CSpvOpShiftRightLogical    = 194,
	CSpvOpShiftRightArithmetic = 195,
	CSpvOpShiftLeftLogical     = 196,
	CSpvOpBitwiseOr            = 197,
	CSpvOpBitwiseXor           = 198,
	CSpvOpBitwiseAnd           = 199,
	CSpvOpNot                  = 200,
	CSpvOpBitFieldInsert       = 201,
	CSpvOpBitFieldSExtract     = 202,
	CSpvOpBitFieldUExtract     = 203,
	CSpvOpBitReverse           = 204,
	CSpvOpBitCount             = 205,
	CSpvOpDPdx                 = 207,
	CSpvOpDPdy                 = 208,
	CSpvOpFwidth               = 209,
	CSpvOpControlBarrier       = 224,
	CSpvOpMemoryBarrier        = 225,
	CSpvOpAtomicExchange       = 229,
	CSpvOpAtomicCompareExchange = 230,
	CSpvOpAtomicIAdd           = 234,
	CSpvOpAtomicSMin           = 236,
	CSpvOpAtomicUMin           = 237,
	CSpvOpAtomicSMax           = 238,
	CSpvOpAtomicUMax           = 239,
	CSpvOpAtomicAnd            = 240,
	CSpvOpAtomicOr             = 241,
	CSpvOpAtomicXor            = 242,
	CSpvOpLoopMerge            = 246,
	CSpvOpSelectionMerge       = 247,
	CSpvOpLabel                = 248,
	CSpvOpBranch               = 249,
	CSpvOpBranchConditional    = 250,
	CSpvOpSwitch               = 251,
	CSpvOpKill                 = 252,
	CSpvOpReturn               = 253,
	CSpvOpReturnValue          = 254,
	CSpvOpUnreachable          = 255,
};

// GLSL.std.450 extended instruction numbers.
enum
{
	GLSLstd450Round         = 1,
	GLSLstd450Trunc         = 3,
	GLSLstd450FAbs          = 4,
	GLSLstd450SAbs          = 5,
	GLSLstd450FSign         = 6,
	GLSLstd450SSign         = 7,
	GLSLstd450Floor         = 8,
	GLSLstd450Ceil          = 9,
	GLSLstd450Fract         = 10,
	GLSLstd450Sin           = 13,
	GLSLstd450Cos           = 14,
	GLSLstd450Tan           = 15,
	GLSLstd450Asin          = 16,
	GLSLstd450Acos          = 17,
	GLSLstd450Atan          = 18,
	GLSLstd450Atan2         = 25,
	GLSLstd450Pow           = 26,
	GLSLstd450Exp           = 27,
	GLSLstd450Log           = 28,
	GLSLstd450Exp2          = 29,
	GLSLstd450Log2          = 30,
	GLSLstd450Sqrt          = 31,
	GLSLstd450InverseSqrt   = 32,
	GLSLstd450Determinant   = 33,
	GLSLstd450MatrixInverse = 34,
	GLSLstd450FMin          = 37,
	GLSLstd450UMin          = 38,
	GLSLstd450SMin          = 39,
	GLSLstd450FMax          = 40,
	GLSLstd450UMax          = 41,
	GLSLstd450SMax          = 42,
	GLSLstd450FClamp        = 43,
	GLSLstd450UClamp        = 44,
	GLSLstd450SClamp        = 45,
	GLSLstd450FMix          = 46,
	GLSLstd450Step          = 48,
	GLSLstd450SmoothStep    = 49,
	GLSLstd450Length        = 66,
	GLSLstd450Distance      = 67,
	GLSLstd450Cross         = 68,
	GLSLstd450Normalize     = 69,
	GLSLstd450Reflect       = 71,
	GLSLstd450Refract       = 72,
	GLSLstd450FindILsb      = 73,
	GLSLstd450FindSMsb      = 74,
	GLSLstd450FindUMsb      = 75,
};

// Storage classes.
enum
{
	CSpvStorageUniformConstant = 0,
	CSpvStorageInput           = 1,
	CSpvStorageUniform         = 2,
	CSpvStorageOutput          = 3,
	CSpvStoragePrivate         = 6,
	CSpvStorageFunction        = 7,
	CSpvStorageWorkgroup       = 4,
	CSpvStorageStorageBuffer   = 12,
};

// Decorations.
enum
{
	CSpvDecorationBlock         = 2,
	CSpvDecorationColMajor      = 5,
	CSpvDecorationArrayStride   = 6,
	CSpvDecorationMatrixStride  = 7,
	CSpvDecorationFlat          = 14,
	CSpvDecorationNonWritable   = 24,
	CSpvDecorationNonReadable   = 25,
	CSpvDecorationLocation      = 30,
	CSpvDecorationBinding       = 33,
	CSpvDecorationDescriptorSet = 34,
	CSpvDecorationOffset        = 35,
	CSpvDecorationBuiltIn       = 11,
};

enum
{
	CSpvBuiltInPosition  = 0,
	CSpvBuiltInFragCoord = 15,
};

//--------------------------------------------------------------------------------------------------
// Arena allocator. All compiler memory comes from here and is freed in one shot.

typedef struct cspv_arena_block
{
	struct cspv_arena_block* next;
	size_t used;
	size_t capacity;
	// Data follows.
} cspv_arena_block;

typedef struct cspv_arena
{
	cspv_arena_block* head;
} cspv_arena;

static void* cspv_arena_alloc(cspv_arena* arena, size_t size)
{
	size = (size + 15) & ~(size_t)15;
	cspv_arena_block* b = arena->head;
	if (!b || b->used + size > b->capacity) {
		size_t cap = 64 * 1024;
		if (cap < size) cap = size;
		b = (cspv_arena_block*)CK_ALLOC(sizeof(cspv_arena_block) + cap);
		b->next = arena->head;
		b->used = 0;
		b->capacity = cap;
		arena->head = b;
	}
	void* p = (char*)(b + 1) + b->used;
	b->used += size;
	return p;
}

static void cspv_arena_free(cspv_arena* arena)
{
	cspv_arena_block* b = arena->head;
	while (b) {
		cspv_arena_block* next = b->next;
		CK_FREE(b);
		b = next;
	}
	arena->head = NULL;
}

static char* cspv_arena_strndup(cspv_arena* arena, const char* s, size_t n)
{
	char* p = (char*)cspv_arena_alloc(arena, n + 1);
	memcpy(p, s, n);
	p[n] = 0;
	return p;
}

//--------------------------------------------------------------------------------------------------
// Lexer. Identifiers and keywords are interned via ckit's sintern so all later
// comparisons are pointer compares.

typedef enum cspv_tok_kind
{
	CSPV_TOK_EOF,
	CSPV_TOK_IDENT,      // Interned identifier (includes type names and keywords; parser disambiguates by pointer).
	CSPV_TOK_INT_LIT,
	CSPV_TOK_UINT_LIT,
	CSPV_TOK_FLOAT_LIT,
	CSPV_TOK_PUNCT,      // Single or multi-char punctuator, encoded in `punct`.
} cspv_tok_kind;

// Multi-char punctuators get compact codes; single-char ones are their ASCII value.
enum
{
	CSPV_P_SHL = 256,   // <<
	CSPV_P_SHR,         // >>
	CSPV_P_LE,          // <=
	CSPV_P_GE,          // >=
	CSPV_P_EQ,          // ==
	CSPV_P_NE,          // !=
	CSPV_P_AND,         // &&
	CSPV_P_OR,          // ||
	CSPV_P_ADD_ASSIGN,  // +=
	CSPV_P_SUB_ASSIGN,  // -=
	CSPV_P_MUL_ASSIGN,  // *=
	CSPV_P_DIV_ASSIGN,  // /=
	CSPV_P_MOD_ASSIGN,  // %=
	CSPV_P_AND_ASSIGN,  // &=
	CSPV_P_OR_ASSIGN,   // |=
	CSPV_P_XOR_ASSIGN,  // ^=
	CSPV_P_SHL_ASSIGN,  // <<=
	CSPV_P_SHR_ASSIGN,  // >>=
	CSPV_P_INC,         // ++
	CSPV_P_DEC,         // --
};

typedef struct cspv_token
{
	cspv_tok_kind kind;
	int line;
	const char* ident;   // CSPV_TOK_IDENT: interned string.
	double float_val;    // CSPV_TOK_FLOAT_LIT
	uint64_t int_val;    // CSPV_TOK_INT_LIT / CSPV_TOK_UINT_LIT
	int punct;           // CSPV_TOK_PUNCT
} cspv_token;

//--------------------------------------------------------------------------------------------------
// Types. Scalar/vector/matrix types are canonical singletons in the context, so
// type equality is pointer equality.

typedef enum cspv_type_kind
{
	CSPV_T_VOID,
	CSPV_T_BOOL,
	CSPV_T_INT,
	CSPV_T_UINT,
	CSPV_T_FLOAT,
	CSPV_T_VEC,       // elem = scalar type, cols = 2..4
	CSPV_T_MAT,       // cols x rows, float only
	CSPV_T_SAMPLER2D,
	CSPV_T_ARRAY,     // elem = element type, cols = length (canonicalized per (elem, len); -1 = runtime).
	CSPV_T_STRUCT,    // Nominal; one cspv_type per declaration.
	CSPV_T_IMAGE2D,   // Storage image; cols = SPIR-V image format (-1 = formatless placeholder), rows = CSPV_IDIM_*.
} cspv_type_kind;

// Storage image dimensionality, stored in cspv_type.rows for kind CSPV_T_IMAGE2D. The 2D value
// is zero, like CSPV_SDIM_2D, so a zeroed image type is an image2D.
enum
{
	CSPV_IDIM_2D = 0,
	CSPV_IDIM_3D = 1,
};

// Sampler dimensionality, stored in cspv_type.cols for kind CSPV_T_SAMPLER2D. The 2D
// value is zero so every pre-existing construction site (and zeroed type) stays a plain
// sampler2D without edits.
enum
{
	CSPV_SDIM_2D = 0,
	CSPV_SDIM_CUBE = 1,
	CSPV_SDIM_3D = 2,
	CSPV_SDIM_2D_ARRAY = 3,
	CSPV_SDIM_2D_SHADOW = 4,
	CSPV_SDIM_CUBE_SHADOW = 5,
	CSPV_SDIM_2D_ARRAY_SHADOW = 6,
};

typedef struct cspv_type
{
	cspv_type_kind kind;
	struct cspv_type* elem; // CSPV_T_VEC/ARRAY: element type.
	int cols;               // CSPV_T_VEC: components. CSPV_T_MAT: columns. CSPV_T_ARRAY: length.
	int rows;               // CSPV_T_MAT: rows.
	bool readonly;          // CSPV_T_IMAGE2D: a readonly image, a sampled image in SPIR-V.
	// CSPV_T_STRUCT:
	const char* name;
	CK_DYNA const char** field_names;
	CK_DYNA struct cspv_type** field_types;
} cspv_type;

//--------------------------------------------------------------------------------------------------
// AST.

typedef struct cspv_expr cspv_expr;
typedef struct cspv_stmt cspv_stmt;

typedef enum cspv_expr_kind
{
	CSPV_E_FLOAT_LIT,
	CSPV_E_INT_LIT,
	CSPV_E_UINT_LIT,
	CSPV_E_BOOL_LIT,
	CSPV_E_REF,
	CSPV_E_BINARY,    // Also assignments and logical and/or.
	CSPV_E_UNARY,
	CSPV_E_COND,      // Ternary.
	CSPV_E_CALL,      // Function call, intrinsic, or constructor.
	CSPV_E_MEMBER,    // Swizzle or struct field.
	CSPV_E_INDEX,     // Vector, matrix, or array subscript.
	CSPV_E_LENGTH,    // arr.length()
} cspv_expr_kind;

struct cspv_expr
{
	cspv_expr_kind kind;
	int line;
	// Stamped during SPIR-V codegen (which doubles as the type checker), for the
	// transpiler backends: `rtype` is the expression's own resolved type; `want`
	// is the type an enclosing context implicitly converted it to (decl inits,
	// call arguments, returns, ternary arms). Text targets without 450-style
	// implicit conversions (GLSL ES) use these to insert explicit conversions.
	struct cspv_type* rtype;
	struct cspv_type* want;
	union
	{
		double fval;
		uint64_t ival;
		bool bval;
		const char* name;                                        // CSPV_E_REF
		struct { int op; cspv_expr* l; cspv_expr* r; } bin;      // CSPV_E_BINARY
		struct { int op; cspv_expr* e; bool postfix; } un;       // CSPV_E_UNARY
		struct { cspv_expr* c; cspv_expr* a; cspv_expr* b; } cond;
		// array_size: -1 = plain call; 0 = unsized array ctor T[](...); N = T[N](...).
		struct { const char* name; CK_DYNA cspv_expr** args; int array_size; } call;
		struct { cspv_expr* base; const char* member; } member;
		struct { cspv_expr* base; cspv_expr* index; } index;
	} u;
};

typedef enum cspv_stmt_kind
{
	CSPV_S_DECL,
	CSPV_S_EXPR,
	CSPV_S_IF,
	CSPV_S_FOR,
	CSPV_S_WHILE,
	CSPV_S_DO,
	CSPV_S_SWITCH,
	CSPV_S_RETURN,
	CSPV_S_DISCARD,
	CSPV_S_BREAK,
	CSPV_S_CONTINUE,
	CSPV_S_BLOCK,
} cspv_stmt_kind;

struct cspv_stmt
{
	cspv_stmt_kind kind;
	int line;
	union
	{
		struct { cspv_type* type; const char* name; cspv_expr* init; cspv_stmt* next_decl; } decl; // next_decl: `int i, j;` chains.
		cspv_expr* expr;                                              // CSPV_S_EXPR
		struct { cspv_expr* cond; cspv_stmt* then_s; cspv_stmt* else_s; } if_s;
		struct { cspv_stmt* init; cspv_expr* cond; cspv_expr* iter; cspv_stmt* body; } for_s;
		struct { cspv_expr* cond; cspv_stmt* body; } while_s; // Also CSPV_S_DO.
		struct { cspv_expr* sel; struct cspv_switch_group* groups; } switch_s;
		cspv_expr* ret;                                               // CSPV_S_RETURN (may be NULL)
		CK_DYNA cspv_stmt** block;                                    // CSPV_S_BLOCK
	} u;
};

// One `case ...:` (or `default:`) group in a switch, with its statements.
typedef struct cspv_switch_group
{
	CK_DYNA int64_t* labels; // Case literal values.
	bool is_default;
	CK_DYNA cspv_stmt** stmts;
} cspv_switch_group;

typedef struct cspv_param
{
	cspv_type* type;
	const char* name;
	int qual; // 0 = in, 1 = out, 2 = inout.
} cspv_param;

// Recorded top-level declarations, in source order. SPIR-V emission is fused
// into parsing; the transpiler backends (GLSL ES) replay the module from these
// instead. All interior arrays are arena-allocated, so cleanup is just the
// containing dynamic array.
typedef enum cspv_decl_kind
{
	CSPV_D_STRUCT,  // struct definition (type holds the fields).
	CSPV_D_GLOBAL,  // global (Private) variable, possibly const, with optional init.
	CSPV_D_INOUT,   // stage in/out variable.
	CSPV_D_BLOCK,   // uniform or buffer block.
	CSPV_D_OPAQUE,  // sampler2D/usampler2D/image2D/image3D uniform.
	CSPV_D_SHARED,  // compute shared variable.
	CSPV_D_FUNC,    // function definition (body AST is arena-retained).
	CSPV_D_PROTO,   // function prototype (no body; its definition is a later CSPV_D_FUNC).
} cspv_decl_kind;

typedef struct cspv_decl
{
	cspv_decl_kind kind;
	int line;
	cspv_type* type;           // Struct type / var type / opaque type / function return type.
	const char* name;
	// CSPV_D_INOUT:
	bool is_input;
	bool flat;                 // Includes the implicit flat on integer varyings.
	int location;
	// CSPV_D_GLOBAL:
	bool is_const;
	cspv_expr* init;           // May be NULL.
	// CSPV_D_BLOCK / CSPV_D_OPAQUE:
	int set;
	int binding;
	bool readonly;
	bool writeonly;            // CSPV_D_OPAQUE images.
	bool loaded;               // CSPV_D_OPAQUE images: an imageLoad of it anywhere.
	bool is_buffer;
	const char* instance_name; // NULL for anonymous blocks.
	int num_members;
	cspv_type** member_types;  // Arena arrays.
	const char** member_names;
	// CSPV_D_FUNC / CSPV_D_PROTO:
	int num_params;
	cspv_param* params;        // Arena array.
	cspv_stmt* body;
} cspv_decl;

//--------------------------------------------------------------------------------------------------
// Symbols.

typedef enum cspv_sym_kind
{
	CSPV_SYM_VAR,          // Local or global variable backed by a pointer id.
	CSPV_SYM_BLOCK_MEMBER, // Member of an anonymous uniform block.
	CSPV_SYM_FUNC,
	CSPV_SYM_GL_POSITION,  // Accessed via gl_PerVertex member 0.
} cspv_sym_kind;

typedef struct cspv_symbol
{
	cspv_sym_kind kind;
	const char* name;
	cspv_type* type;
	uint32_t id;            // Pointer id (vars), function id (funcs), block var id (members).
	int storage;            // Storage class for vars/members.
	int member_index;       // CSPV_SYM_BLOCK_MEMBER
	uint32_t laid_tid;      // CSPV_SYM_BLOCK_MEMBER of struct/struct-array type: laid-out tid.
	// Constant scalars (const globals): folded value for constant expressions.
	bool has_const_value;
	uint32_t const_bits;
	// Functions:
	CK_DYNA cspv_type** params;
	CK_DYNA int* param_quals; // 0 = in, 1 = out, 2 = inout.
	struct cspv_symbol* next_overload;
	bool prototype;           // Declared and not (yet) defined.
	int line;                 // The definition, or the declaration of a prototype.
	int visit;                // Recursion check: 1 on the call path, 2 done.
} cspv_symbol;

typedef struct cspv_scope
{
	CK_MAP(cspv_symbol*) syms;
} cspv_scope;

//--------------------------------------------------------------------------------------------------
// Compiler context.

typedef struct cspv_ctx
{
	cspv_arena arena;
	jmp_buf jmp;
	CK_SDYNA char* error; // Set on failure; ownership passes to CSPV_Result.
	CSPV_Stage stage;

	// Lexer.
	const char* p;
	int line;
	cspv_token tok;
	cspv_token ahead[4];
	int ahead_count;

	// Source files seen by the preprocessor. files[0] is the primary source
	// ("shader"); the rest are #include paths. file_index tracks the lexer's
	// current file via `#l` line markers in the preprocessed text.
	CK_DYNA const char** files;
	int file_index;
	CK_SDYNA char* pp_text; // Preprocessed source (owned; freed in cleanup).
	struct cspv_pp* pp;     // The preprocessor, while it runs.

	// Canonical types.
	cspv_type* t_void;
	cspv_type* t_bool;
	cspv_type* t_int;
	cspv_type* t_uint;
	cspv_type* t_float;
	cspv_type* t_vec[3];   // vec2..vec4
	cspv_type* t_ivec[3];
	cspv_type* t_uvec[3];
	cspv_type* t_bvec[3];
	cspv_type* t_mat[3];   // mat2..mat4
	cspv_type* t_sampler2d;
	cspv_type* t_usampler2d; // elem = uint (texelFetch yields uvec4).
	// Non-2D sampler dims share kind CSPV_T_SAMPLER2D; cols carries the dim tag
	// (see CSPV_SDIM_*). Float-sampled only -- the u-variants grow on request.
	cspv_type* t_samplercube;
	cspv_type* t_sampler3d;
	cspv_type* t_sampler2darray;
	cspv_type* t_sampler2dshadow;
	cspv_type* t_samplercubeshadow;
	cspv_type* t_sampler2darrayshadow;
	CK_MAP(cspv_type*) type_names;  // interned name -> type
	CK_MAP(cspv_type*) array_types; // (elem ptr, len) -> canonical array type
	CK_MAP(cspv_type*) image_types; // (dim, format) -> canonical image type
	int local_size[3];              // Compute workgroup size (0 = undeclared).

	// SPIR-V module state.
	uint32_t next_id;
	uint32_t glsl_ext_id;
	CK_DYNA uint32_t* names;      // OpName/OpMemberName
	CK_DYNA uint32_t* decos;      // Annotations
	CK_DYNA uint32_t* globals;    // Types, constants, global variables
	CK_DYNA uint32_t* funcs;      // Completed function bodies
	CK_DYNA uint32_t* body;       // Current function: instructions after the entry label
	CK_DYNA uint32_t* local_vars; // Current function: OpVariables for the entry block
	CK_DYNA uint32_t* interface_ids; // Input/Output vars for OpEntryPoint
	CK_MAP(uint32_t) type_ids;     // cspv_type* -> spirv id
	CK_MAP(uint32_t) ptr_type_ids; // (type_id << 4) | storage -> spirv id
	CK_MAP(uint32_t) const_ids;    // ((uint64_t)type_id << 32) | bits -> spirv id
	CK_MAP(uint32_t) fn_type_ids;  // signature hash -> spirv id
	// Buffer-block interior structs need distinct spirv types carrying std430 Offset
	// decorations (types with offsets may not be used in Function storage, so the
	// plain struct type cannot be reused). Keyed by cspv_type* -> laid-out tid.
	CK_MAP(uint32_t) laid_struct_tids;
	// Runtime arrays of laid-out structs, keyed the same way.
	CK_MAP(uint32_t) laid_array_tids;
	// laid-out array tid -> its element's laid-out struct tid.
	CK_MAP(uint32_t) laid_elem_tids;
	// OpTypeImage id behind each sampler type, keyed by cspv_type* (texelFetch and
	// textureSize's OpImage result type must match the sampled image's image type).
	CK_MAP(uint32_t) sampler_image_tids;
	bool needs_image_query;        // Emit OpCapability ImageQuery (textureSize).
	bool needs_extended_formats;   // Emit OpCapability StorageImageExtendedFormats.
	bool uses_bitfield_ops;        // bitfieldExtract/bitfieldInsert: HLSL output needs their helpers.

	// Codegen state.
	CK_DYNA cspv_scope* scopes;
	CK_MAP(cspv_symbol*) functions; // interned name -> overload chain head
	cspv_symbol* cur_func;
	uint32_t cur_func_id;
	CK_DYNA uint32_t* calls; // Caller and callee function ids, in pairs, of every user function call.
	CK_DYNA cspv_param* tmp_params;
	CK_DYNA cspv_type** tmp_param_types;
	CK_DYNA int* tmp_param_quals;
	CK_DYNA uint32_t* tmp_param_ids;
	CK_DYNA cspv_type** tmp_member_types; // The block being declared, in cspv_gen_uniform_block.
	CK_DYNA const char** tmp_member_names;
	CK_DYNA int* tmp_member_lines;
	CK_DYNA uint32_t* outer_body;         // ctx->body and local_vars from before the function being generated.
	CK_DYNA uint32_t* outer_local_vars;
	bool func_has_return; // Current function contains at least one return statement.
	bool block_terminated;
	uint32_t break_target;
	uint32_t continue_target;
	uint32_t entry_func_id;
	uint32_t gl_pervertex_var;
	uint32_t frag_depth_var; // Nonzero once the shader references gl_FragDepth.

	// Reflection, built up during global declaration codegen. Ownership transfers
	// to CSPV_Result on success.
	CSPV_Reflection reflection;

	// Top-level declarations in source order, for the transpiler backends.
	CK_DYNA cspv_decl* decls;
	// The AST nodes live in the arena, while their stretchy child arrays use ckit's
	// allocator. Track them so cleanup can release those arrays on success or error.
	CK_DYNA cspv_expr** ast_exprs;
	CK_DYNA cspv_stmt** ast_stmts;
	CK_DYNA cspv_type** types_with_fields;
	// Transpiler output under construction (kept on the context so a longjmp
	// during validation cannot leak it; each emitter's result moves to
	// CSPV_Result right after it runs).
	CK_SDYNA char* tp_out;
	// Scratch shadow-name list for the ES validation walk -- on the context for the
	// same longjmp-cannot-leak reason as tp_out.
	CK_DYNA const char** es_shadows;
	// Scratch for the HLSL/MSL walk over a statement's atomics (cspv_tp_hoists), on the
	// context for the same reason.
	CK_DYNA const char** tp_reads;
	CK_DYNA cspv_expr** tp_atomics;
	// WGSL printer state while cspv_emit_wgsl runs (its arrays are freed by cleanup too).
	struct cspv_wg* wg;
} cspv_ctx;

//--------------------------------------------------------------------------------------------------
// Errors. Compilation bails via longjmp on the first error.

// Token/AST lines carry their source file in the high digits so errors report the
// right file across #includes: encoded = file_index * 1000000 + line.
#define CSPV_LINE(ctx, raw_line) ((ctx)->file_index * 1000000 + (raw_line))

static void cspv_set_error(cspv_ctx* ctx, int line, const char* fmt, va_list args)
{
	int file_index = line / 1000000;
	line %= 1000000;
	const char* file = "shader";
	if (ctx->files && file_index < (int)asize(ctx->files)) file = ctx->files[file_index];

	CK_SDYNA char* msg = sfmake("%s:%d: error: ", file, line);
	svfmt_append(msg, fmt, args);
	ctx->error = msg; // Handed to the caller via CSPV_Result (freed by cspv_free).
}

// The longjmp skips every free between here and cspv_compile_ex, so no local variable may
// own an allocation across a call that can fail. The context owns those (cspv_cleanup frees
// them), or they come from the arena.
static void cspv_errorf(cspv_ctx* ctx, int line, const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	cspv_set_error(ctx, line, fmt, args);
	va_end(args);
	longjmp(ctx->jmp, 1);
}

//--------------------------------------------------------------------------------------------------
// Lexer implementation.

static void cspv_lex_next(cspv_ctx* ctx, cspv_token* t)
{
	const char* p = ctx->p;
	for (;;) {
		while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
			if (*p == '\n') ctx->line++;
			p++;
		}
		if (p[0] == '/' && p[1] == '/') {
			while (*p && *p != '\n') p++;
			continue;
		}
		if (p[0] == '/' && p[1] == '*') {
			p += 2;
			while (*p && !(p[0] == '*' && p[1] == '/')) {
				if (*p == '\n') ctx->line++;
				p++;
			}
			if (*p) p += 2;
			continue;
		}
		// Line marker emitted by the preprocessor: `#l <line> <file_index>`. The text
		// after the marker's own newline starts at exactly <line>, so that newline is
		// consumed without counting.
		if (p[0] == '#' && p[1] == 'l' && (p[2] == ' ' || p[2] == '\t')) {
			p += 3;
			ctx->line = (int)strtol(p, (char**)&p, 10);
			ctx->file_index = (int)strtol(p, (char**)&p, 10);
			while (*p && *p != '\n') p++;
			if (*p == '\n') p++;
			continue;
		}
		break;
	}

	memset(t, 0, sizeof(*t));
	t->line = CSPV_LINE(ctx, ctx->line);

	if (*p == 0) {
		t->kind = CSPV_TOK_EOF;
		ctx->p = p;
		return;
	}

	// Identifier / keyword.
	if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || *p == '_') {
		const char* start = p;
		while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_') p++;
		t->kind = CSPV_TOK_IDENT;
		t->ident = sintern_range(start, p);
		ctx->p = p;
		return;
	}

	// Number.
	if ((*p >= '0' && *p <= '9') || (*p == '.' && p[1] >= '0' && p[1] <= '9')) {
		const char* start = p;
		bool is_float = false;
		if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
			p += 2;
			while ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F')) p++;
		} else {
			while (*p >= '0' && *p <= '9') p++;
			if (*p == '.') {
				is_float = true;
				p++;
				while (*p >= '0' && *p <= '9') p++;
			}
			if (*p == 'e' || *p == 'E') {
				is_float = true;
				p++;
				if (*p == '+' || *p == '-') p++;
				while (*p >= '0' && *p <= '9') p++;
			}
		}
		if (is_float) {
			t->kind = CSPV_TOK_FLOAT_LIT;
			t->float_val = strtod(start, NULL);
			if (*p == 'f' || *p == 'F') p++;
		} else {
			if (*p == 'f' || *p == 'F') {
				t->kind = CSPV_TOK_FLOAT_LIT;
				t->float_val = strtod(start, NULL);
				p++;
			} else {
				uint64_t v = strtoull(start, NULL, 0);
				if (*p == 'u' || *p == 'U') {
					p++;
					t->kind = CSPV_TOK_UINT_LIT;
				} else {
					t->kind = CSPV_TOK_INT_LIT;
				}
				t->int_val = v;
			}
		}
		ctx->p = p;
		return;
	}

	// Punctuators.
	t->kind = CSPV_TOK_PUNCT;
	int c = *p++;
	int c2 = *p;
	switch (c) {
	case '<':
		if (c2 == '<') { p++; if (*p == '=') { p++; t->punct = CSPV_P_SHL_ASSIGN; } else t->punct = CSPV_P_SHL; }
		else if (c2 == '=') { p++; t->punct = CSPV_P_LE; }
		else t->punct = '<';
		break;
	case '>':
		if (c2 == '>') { p++; if (*p == '=') { p++; t->punct = CSPV_P_SHR_ASSIGN; } else t->punct = CSPV_P_SHR; }
		else if (c2 == '=') { p++; t->punct = CSPV_P_GE; }
		else t->punct = '>';
		break;
	case '=': if (c2 == '=') { p++; t->punct = CSPV_P_EQ; } else t->punct = '='; break;
	case '!': if (c2 == '=') { p++; t->punct = CSPV_P_NE; } else t->punct = '!'; break;
	case '&':
		if (c2 == '&') { p++; t->punct = CSPV_P_AND; }
		else if (c2 == '=') { p++; t->punct = CSPV_P_AND_ASSIGN; }
		else t->punct = '&';
		break;
	case '|':
		if (c2 == '|') { p++; t->punct = CSPV_P_OR; }
		else if (c2 == '=') { p++; t->punct = CSPV_P_OR_ASSIGN; }
		else t->punct = '|';
		break;
	case '+':
		if (c2 == '+') { p++; t->punct = CSPV_P_INC; }
		else if (c2 == '=') { p++; t->punct = CSPV_P_ADD_ASSIGN; }
		else t->punct = '+';
		break;
	case '-':
		if (c2 == '-') { p++; t->punct = CSPV_P_DEC; }
		else if (c2 == '=') { p++; t->punct = CSPV_P_SUB_ASSIGN; }
		else t->punct = '-';
		break;
	case '*': if (c2 == '=') { p++; t->punct = CSPV_P_MUL_ASSIGN; } else t->punct = '*'; break;
	case '/': if (c2 == '=') { p++; t->punct = CSPV_P_DIV_ASSIGN; } else t->punct = '/'; break;
	case '%': if (c2 == '=') { p++; t->punct = CSPV_P_MOD_ASSIGN; } else t->punct = '%'; break;
	case '^': if (c2 == '=') { p++; t->punct = CSPV_P_XOR_ASSIGN; } else t->punct = '^'; break;
	default:
		t->punct = c;
		break;
	}
	ctx->p = p;
}

static void cspv_advance(cspv_ctx* ctx)
{
	if (ctx->ahead_count) {
		ctx->tok = ctx->ahead[0];
		for (int i = 1; i < ctx->ahead_count; i++) ctx->ahead[i - 1] = ctx->ahead[i];
		ctx->ahead_count--;
	} else {
		cspv_lex_next(ctx, &ctx->tok);
	}
}

// Peek n tokens ahead (n = 1..4). Peek(0) is the current token.
static cspv_token* cspv_peek(cspv_ctx* ctx, int n)
{
	if (n == 0) return &ctx->tok;
	while (ctx->ahead_count < n) {
		cspv_lex_next(ctx, &ctx->ahead[ctx->ahead_count]);
		ctx->ahead_count++;
	}
	return &ctx->ahead[n - 1];
}

static bool cspv_is_punct(cspv_ctx* ctx, int punct)
{
	return ctx->tok.kind == CSPV_TOK_PUNCT && ctx->tok.punct == punct;
}

static bool cspv_accept_punct(cspv_ctx* ctx, int punct)
{
	if (cspv_is_punct(ctx, punct)) {
		cspv_advance(ctx);
		return true;
	}
	return false;
}

static void cspv_expect_punct(cspv_ctx* ctx, int punct)
{
	if (!cspv_is_punct(ctx, punct)) {
		if (punct < 256) cspv_errorf(ctx, ctx->tok.line, "expected '%c'", punct);
		else cspv_errorf(ctx, ctx->tok.line, "unexpected token");
	}
	cspv_advance(ctx);
}

static bool cspv_is_ident(cspv_ctx* ctx, const char* interned)
{
	return ctx->tok.kind == CSPV_TOK_IDENT && ctx->tok.ident == interned;
}

static bool cspv_accept_ident(cspv_ctx* ctx, const char* interned)
{
	if (cspv_is_ident(ctx, interned)) {
		cspv_advance(ctx);
		return true;
	}
	return false;
}

static const char* cspv_expect_any_ident(cspv_ctx* ctx)
{
	if (ctx->tok.kind != CSPV_TOK_IDENT) cspv_errorf(ctx, ctx->tok.line, "expected identifier");
	const char* name = ctx->tok.ident;
	cspv_advance(ctx);
	return name;
}

//--------------------------------------------------------------------------------------------------
// Preprocessor. Text-to-text, run before lexing. Supports #include (with automatic
// include guards, matching CF's shader system), object- and function-like #define,
// #undef, #ifdef/#ifndef/#if/#elif/#else/#endif with a constant-expression
// evaluator, and defined(). #version/#extension/#pragma are accepted and ignored.
// A function-like macro's argument list may span lines without backslashes, as in C.
// Stringize (#) and paste (##) are not supported.
//
// Output text contains `#l <line> <file_index>` markers which the lexer consumes to
// keep error locations accurate across includes and line continuations.

typedef struct cspv_macro
{
	const char* name; // Interned.
	bool is_function;
	CK_DYNA const char** params; // Interned parameter names.
	const char* body;            // Arena copy of the replacement text.
} cspv_macro;

typedef struct cspv_pp_cond
{
	bool parent_active;
	bool active;     // This branch currently emitting?
	bool taken;      // Has any branch of this #if chain been taken?
	bool seen_else;
} cspv_pp_cond;

// Interned directive/operator names, initialized once per process.
typedef struct cspv_pp_keywords
{
	const char* kw_include;
	const char* kw_define;
	const char* kw_undef;
	const char* kw_ifdef;
	const char* kw_ifndef;
	const char* kw_if;
	const char* kw_elif;
	const char* kw_else;
	const char* kw_endif;
	const char* kw_version;
	const char* kw_extension;
	const char* kw_pragma;
	const char* kw_line;
	const char* kw_defined;
} cspv_pp_keywords;

static cspv_pp_keywords g_cspv_pp_kw;

static void cspv_pp_init_keywords(void)
{
	if (g_cspv_pp_kw.kw_include) return;
	g_cspv_pp_kw.kw_include = sintern("include");
	g_cspv_pp_kw.kw_define = sintern("define");
	g_cspv_pp_kw.kw_undef = sintern("undef");
	g_cspv_pp_kw.kw_ifdef = sintern("ifdef");
	g_cspv_pp_kw.kw_ifndef = sintern("ifndef");
	g_cspv_pp_kw.kw_if = sintern("if");
	g_cspv_pp_kw.kw_elif = sintern("elif");
	g_cspv_pp_kw.kw_else = sintern("else");
	g_cspv_pp_kw.kw_endif = sintern("endif");
	g_cspv_pp_kw.kw_version = sintern("version");
	g_cspv_pp_kw.kw_extension = sintern("extension");
	g_cspv_pp_kw.kw_pragma = sintern("pragma");
	g_cspv_pp_kw.kw_line = sintern("line");
	g_cspv_pp_kw.kw_defined = sintern("defined");
}

typedef struct cspv_pp
{
	cspv_ctx* ctx;
	CK_MAP(cspv_macro*) macros;
	CK_MAP(int) included;              // Interned path -> 1.
	CK_DYNA cspv_macro** all_macros;   // Every macro ever defined, for their param arrays.
	CK_DYNA cspv_pp_cond* conds;
	CK_DYNA const char** expanding;    // Macro names currently being expanded.
	CK_DYNA char** tmp;                // Scratch strings in use, a stack. See cspv_pp_tmp.
	const CSPV_Options* opts;
	CK_SDYNA char* out;
	int line;                          // Current line in the current file (for errors).
} cspv_pp;

// The preprocessor lives on the context, and owns every allocation it makes, so that an
// error (a longjmp out of any depth) leaks nothing: cspv_cleanup frees it.
static void cspv_pp_free(cspv_pp* pp)
{
	if (!pp) return;
	for (int i = 0; i < (int)asize(pp->all_macros); i++) afree(pp->all_macros[i]->params);
	for (int i = 0; i < (int)asize(pp->tmp); i++) sfree(pp->tmp[i]);
	afree(pp->all_macros);
	afree(pp->tmp);
	map_free(pp->macros);
	map_free(pp->included);
	afree(pp->conds);
	afree(pp->expanding);
	sfree(pp->out);
}

// Scratch strings are slots of pp->tmp rather than locals: a local string is lost when an
// error unwinds past it. `s` (or a new empty string) becomes the top slot; returns its index.
// Slots are addressed by index since nested pushes move the stack.
static int cspv_pp_tmp(cspv_pp* pp, char* s)
{
	apush(pp->tmp, s ? s : smake(""));
	return (int)asize(pp->tmp) - 1;
}

// Frees the scratch strings from `slot` up.
static void cspv_pp_tmp_pop(cspv_pp* pp, int slot)
{
	while ((int)asize(pp->tmp) > slot) {
		char* s = apop(pp->tmp);
		sfree(s);
	}
}

static void cspv_pp_error(cspv_pp* pp, const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	cspv_set_error(pp->ctx, CSPV_LINE(pp->ctx, pp->line), fmt, args);
	va_end(args);
	longjmp(pp->ctx->jmp, 1);
}

static bool cspv_pp_active(cspv_pp* pp)
{
	for (int i = 0; i < (int)asize(pp->conds); i++) {
		if (!pp->conds[i].active) return false;
	}
	return true;
}

static bool cspv_is_ident_char(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static bool cspv_is_ident_start(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

// Strip comments from a whole file, preserving newlines (so line numbers hold).
static char* cspv_pp_strip_comments(cspv_ctx* ctx, const char* src)
{
	size_t len = strlen(src);
	char* out = (char*)cspv_arena_alloc(&ctx->arena, len + 1);
	size_t o = 0;
	for (size_t i = 0; i < len;) {
		if (src[i] == '/' && src[i + 1] == '/') {
			while (i < len && src[i] != '\n') i++;
		} else if (src[i] == '/' && src[i + 1] == '*') {
			i += 2;
			out[o++] = ' ';
			while (i < len && !(src[i] == '*' && src[i + 1] == '/')) {
				if (src[i] == '\n') out[o++] = '\n';
				i++;
			}
			if (i < len) i += 2;
		} else {
			out[o++] = src[i++];
		}
	}
	out[o] = 0;
	return out;
}

// Emit a line marker: the text following the marker line is at exactly `line` in
// `file_index`. (The lexer does not count the marker's own trailing newline.)
static void cspv_pp_marker(cspv_pp* pp, int line, int file_index)
{
	sfmt_append(pp->out, "\n#l %d %d\n", line, file_index);
}

// Expand macros in [start, end) into a returned string, which the caller frees. When
// protect_defined is set, `defined(X)` / `defined X` pass through unexpanded.
static char* cspv_pp_expand_range(cspv_pp* pp, const char* start, const char* end, bool protect_defined);

// Expand into an existing dynamic string target. Appends.
static void cspv_pp_expand_into(cspv_pp* pp, CK_SDYNA char** target, const char* start, const char* end, bool protect_defined)
{
	CK_SDYNA char* expanded = cspv_pp_expand_range(pp, start, end, protect_defined);
	sappend(*target, expanded);
	sfree(expanded);
}

static bool cspv_pp_is_expanding(cspv_pp* pp, const char* name)
{
	for (int i = 0; i < (int)asize(pp->expanding); i++) {
		if (pp->expanding[i] == name) return true;
	}
	return false;
}

static char* cspv_pp_expand_range(cspv_pp* pp, const char* start, const char* end, bool protect_defined)
{
	int out = cspv_pp_tmp(pp, NULL);
	const char* p = start;
	while (p < end) {
		char c = *p;
		if (cspv_is_ident_start(c)) {
			const char* id_start = p;
			while (p < end && cspv_is_ident_char(*p)) p++;
			const char* name = sintern_range(id_start, p);

			if (protect_defined && name == g_cspv_pp_kw.kw_defined) {
				// Copy `defined(X)` or `defined X` verbatim.
				sappend(pp->tmp[out], "defined");
				const char* q = p;
				while (q < end && (*q == ' ' || *q == '\t')) q++;
				if (q < end && *q == '(') {
					while (p < end && *p != ')') spush(pp->tmp[out], *p++);
					if (p < end) spush(pp->tmp[out], *p++); // ')'
				} else {
					while (p < end && (*p == ' ' || *p == '\t')) spush(pp->tmp[out], *p++);
					while (p < end && cspv_is_ident_char(*p)) spush(pp->tmp[out], *p++);
				}
				continue;
			}

			cspv_macro* m = map_get(pp->macros, (uint64_t)(uintptr_t)name);
			if (!m || cspv_pp_is_expanding(pp, name)) {
				sappend_range(pp->tmp[out], id_start, p);
				continue;
			}

			if (!m->is_function) {
				apush(pp->expanding, name);
				char* body = cspv_pp_expand_range(pp, m->body, m->body + strlen(m->body), protect_defined);
				apop(pp->expanding);
				sappend(pp->tmp[out], body);
				sfree(body);
				continue;
			}

			// Function-like: require '(' or emit the name literally.
			const char* q = p;
			while (q < end && (*q == ' ' || *q == '\t' || *q == '\n')) q++;
			if (q >= end || *q != '(') {
				sappend_range(pp->tmp[out], id_start, p);
				continue;
			}
			q++; // '('

			// Collect raw arguments at paren depth 0, splitting on top-level commas.
			// The caller has already gathered any following lines the argument list
			// needs, so running out of text here means the list is truly unclosed.
			int args = (int)asize(pp->tmp); // The arguments are the scratch slots from here up.
			int cur = cspv_pp_tmp(pp, NULL);
			int depth = 0;
			bool closed = false;
			while (q < end) {
				char a = *q;
				if (a == '(') { depth++; spush(pp->tmp[cur], a); q++; }
				else if (a == ')') {
					if (depth == 0) { q++; closed = true; break; }
					depth--;
					spush(pp->tmp[cur], a);
					q++;
				} else if (a == ',' && depth == 0) {
					cur = cspv_pp_tmp(pp, NULL);
					q++;
				} else {
					spush(pp->tmp[cur], a);
					q++;
				}
			}
			int num_args = (int)asize(pp->tmp) - args;
			p = q;
			if (!closed) cspv_pp_error(pp, "unterminated argument list invoking macro '%s'", name);

			if (num_args != (int)asize(m->params) && !(asize(m->params) == 0 && num_args == 1 && slen(pp->tmp[args]) == 0)) {
				cspv_pp_error(pp, "macro '%s' expects %d argument(s), got %d", name, (int)asize(m->params), num_args);
			}

			// Substitute parameters (raw), then rescan-expand the result.
			int subst = cspv_pp_tmp(pp, NULL);
			const char* b = m->body;
			const char* bend = m->body + strlen(m->body);
			while (b < bend) {
				if (cspv_is_ident_start(*b)) {
					const char* is = b;
					while (b < bend && cspv_is_ident_char(*b)) b++;
					const char* bn = sintern_range(is, b);
					int param_index = -1;
					for (int i = 0; i < (int)asize(m->params); i++) {
						if (m->params[i] == bn) { param_index = i; break; }
					}
					if (param_index >= 0) sappend(pp->tmp[subst], pp->tmp[args + param_index]);
					else sappend_range(pp->tmp[subst], is, b);
				} else {
					spush(pp->tmp[subst], *b++);
				}
			}

			apush(pp->expanding, name);
			char* expanded = cspv_pp_expand_range(pp, pp->tmp[subst], pp->tmp[subst] + slen(pp->tmp[subst]), protect_defined);
			apop(pp->expanding);
			sappend(pp->tmp[out], expanded);
			sfree(expanded);
			cspv_pp_tmp_pop(pp, args);
			continue;
		}

		// Numbers pass through as a unit so digits are never treated as macro names.
		if ((c >= '0' && c <= '9') || (c == '.' && p + 1 < end && p[1] >= '0' && p[1] <= '9')) {
			const char* ns = p;
			p++;
			while (p < end && (cspv_is_ident_char(*p) || *p == '.' ||
			       ((*p == '+' || *p == '-') && (p[-1] == 'e' || p[-1] == 'E')))) {
				p++;
			}
			sappend_range(pp->tmp[out], ns, p);
			continue;
		}

		spush(pp->tmp[out], c);
		p++;
	}
	char* result = pp->tmp[out];
	pp->tmp[out] = NULL;
	cspv_pp_tmp_pop(pp, out);
	return result;
}

// Does this text end in the middle of a function-like macro invocation? Source lines
// that do absorb the lines that follow, so an argument list may span lines exactly as
// it does in C. Scanning mirrors cspv_pp_expand_range's tokenization but has no side
// effects: it never expands, and never reports an error.
typedef enum cspv_pp_pending
{
	CSPV_PP_COMPLETE,   // Nothing is waiting on more text.
	CSPV_PP_OPEN_ARGS,  // An argument list was opened and never closed.
	CSPV_PP_WANT_PAREN, // A function-like macro name is waiting to see its '('.
} cspv_pp_pending;

static cspv_pp_pending cspv_pp_scan_pending(cspv_pp* pp, const char* start, const char* end)
{
	const char* p = start;
	while (p < end) {
		char c = *p;
		if (cspv_is_ident_start(c)) {
			const char* id_start = p;
			while (p < end && cspv_is_ident_char(*p)) p++;
			const char* name = sintern_range(id_start, p);
			cspv_macro* m = map_get(pp->macros, (uint64_t)(uintptr_t)name);
			if (!m || !m->is_function || cspv_pp_is_expanding(pp, name)) continue;

			const char* q = p;
			while (q < end && (*q == ' ' || *q == '\t')) q++;
			if (q >= end) return CSPV_PP_WANT_PAREN;
			if (*q != '(') continue; // Not an invocation; the name stands on its own.

			// Skip past the matching ')'.
			p = q + 1;
			int depth = 0;
			bool closed = false;
			while (p < end) {
				char a = *p++;
				if (a == '(') depth++;
				else if (a == ')') {
					if (depth == 0) { closed = true; break; }
					depth--;
				}
			}
			if (!closed) return CSPV_PP_OPEN_ARGS;
			continue;
		}

		// Numbers pass through as a unit, so a suffix like the `f` in `1.0f` is never
		// mistaken for a macro name.
		if ((c >= '0' && c <= '9') || (c == '.' && p + 1 < end && p[1] >= '0' && p[1] <= '9')) {
			p++;
			while (p < end && (cspv_is_ident_char(*p) || *p == '.' ||
			       ((*p == '+' || *p == '-') && (p[-1] == 'e' || p[-1] == 'E')))) {
				p++;
			}
			continue;
		}

		p++;
	}
	return CSPV_PP_COMPLETE;
}

//--------------------------------------------------------------------------------------------------
// #if expression evaluator (integers only, after macro expansion).

typedef struct cspv_pp_expr
{
	cspv_pp* pp;
	const char* p;
} cspv_pp_expr;

static long long cspv_ppx_ternary(cspv_pp_expr* x);

static void cspv_ppx_ws(cspv_pp_expr* x)
{
	while (*x->p == ' ' || *x->p == '\t') x->p++;
}

static long long cspv_ppx_primary(cspv_pp_expr* x)
{
	cspv_ppx_ws(x);
	char c = *x->p;
	if (c == '(') {
		x->p++;
		long long v = cspv_ppx_ternary(x);
		cspv_ppx_ws(x);
		if (*x->p != ')') cspv_pp_error(x->pp, "expected ')' in #if expression");
		x->p++;
		return v;
	}
	if (c == '!') { x->p++; return !cspv_ppx_primary(x); }
	if (c == '~') { x->p++; return ~cspv_ppx_primary(x); }
	if (c == '-') { x->p++; return -cspv_ppx_primary(x); }
	if (c == '+') { x->p++; return cspv_ppx_primary(x); }
	if (c >= '0' && c <= '9') {
		long long v = strtoll(x->p, (char**)&x->p, 0);
		// Swallow integer suffixes.
		while (*x->p == 'u' || *x->p == 'U' || *x->p == 'l' || *x->p == 'L') x->p++;
		return v;
	}
	if (cspv_is_ident_start(c)) {
		const char* s = x->p;
		while (cspv_is_ident_char(*x->p)) x->p++;
		if (sintern_range(s, x->p) == g_cspv_pp_kw.kw_defined) {
			cspv_ppx_ws(x);
			bool paren = *x->p == '(';
			if (paren) x->p++;
			cspv_ppx_ws(x);
			if (!cspv_is_ident_start(*x->p)) cspv_pp_error(x->pp, "expected identifier after 'defined'");
			const char* ns = x->p;
			while (cspv_is_ident_char(*x->p)) x->p++;
			const char* name = sintern_range(ns, x->p);
			if (paren) {
				cspv_ppx_ws(x);
				if (*x->p != ')') cspv_pp_error(x->pp, "expected ')' after defined(");
				x->p++;
			}
			return map_get(x->pp->macros, (uint64_t)(uintptr_t)name) != NULL;
		}
		return 0; // Unknown identifiers evaluate to 0, like C.
	}
	cspv_pp_error(x->pp, "bad #if expression");
	return 0;
}

static long long cspv_ppx_binary(cspv_pp_expr* x, int min_prec)
{
	long long lhs = cspv_ppx_primary(x);
	for (;;) {
		cspv_ppx_ws(x);
		const char* p = x->p;
		int prec = 0;
		int op = 0;
		if (p[0] == '*' ) { prec = 10; op = '*'; }
		else if (p[0] == '/') { prec = 10; op = '/'; }
		else if (p[0] == '%') { prec = 10; op = '%'; }
		else if (p[0] == '+') { prec = 9; op = '+'; }
		else if (p[0] == '-') { prec = 9; op = '-'; }
		else if (p[0] == '<' && p[1] == '<') { prec = 8; op = CSPV_P_SHL; }
		else if (p[0] == '>' && p[1] == '>') { prec = 8; op = CSPV_P_SHR; }
		else if (p[0] == '<' && p[1] == '=') { prec = 7; op = CSPV_P_LE; }
		else if (p[0] == '>' && p[1] == '=') { prec = 7; op = CSPV_P_GE; }
		else if (p[0] == '<') { prec = 7; op = '<'; }
		else if (p[0] == '>') { prec = 7; op = '>'; }
		else if (p[0] == '=' && p[1] == '=') { prec = 6; op = CSPV_P_EQ; }
		else if (p[0] == '!' && p[1] == '=') { prec = 6; op = CSPV_P_NE; }
		else if (p[0] == '&' && p[1] == '&') { prec = 2; op = CSPV_P_AND; }
		else if (p[0] == '|' && p[1] == '|') { prec = 1; op = CSPV_P_OR; }
		else if (p[0] == '&') { prec = 5; op = '&'; }
		else if (p[0] == '^') { prec = 4; op = '^'; }
		else if (p[0] == '|') { prec = 3; op = '|'; }
		if (prec == 0 || prec < min_prec) break;
		x->p += op >= 256 ? 2 : 1; // Multi-char punctuator codes are >= 256.
		long long rhs = cspv_ppx_binary(x, prec + 1);
		switch (op) {
		case '*': lhs *= rhs; break;
		case '/': lhs = rhs ? lhs / rhs : 0; break;
		case '%': lhs = rhs ? lhs % rhs : 0; break;
		case '+': lhs += rhs; break;
		case '-': lhs -= rhs; break;
		case CSPV_P_SHL: lhs <<= rhs; break;
		case CSPV_P_SHR: lhs >>= rhs; break;
		case '<': lhs = lhs < rhs; break;
		case '>': lhs = lhs > rhs; break;
		case CSPV_P_LE: lhs = lhs <= rhs; break;
		case CSPV_P_GE: lhs = lhs >= rhs; break;
		case CSPV_P_EQ: lhs = lhs == rhs; break;
		case CSPV_P_NE: lhs = lhs != rhs; break;
		case '&': lhs &= rhs; break;
		case '^': lhs ^= rhs; break;
		case '|': lhs |= rhs; break;
		case CSPV_P_AND: lhs = lhs && rhs; break;
		case CSPV_P_OR: lhs = lhs || rhs; break;
		}
	}
	return lhs;
}

static long long cspv_ppx_ternary(cspv_pp_expr* x)
{
	long long c = cspv_ppx_binary(x, 1);
	cspv_ppx_ws(x);
	if (*x->p == '?') {
		x->p++;
		long long a = cspv_ppx_ternary(x);
		cspv_ppx_ws(x);
		if (*x->p != ':') cspv_pp_error(x->pp, "expected ':' in #if expression");
		x->p++;
		long long b = cspv_ppx_ternary(x);
		return c ? a : b;
	}
	return c;
}

static long long cspv_pp_eval(cspv_pp* pp, const char* start, const char* end)
{
	int expanded = cspv_pp_tmp(pp, cspv_pp_expand_range(pp, start, end, true));
	cspv_pp_expr x;
	x.pp = pp;
	x.p = pp->tmp[expanded];
	long long v = cspv_ppx_ternary(&x);
	cspv_pp_tmp_pop(pp, expanded);
	return v;
}

//--------------------------------------------------------------------------------------------------
// Directive + file processing.

static void cspv_pp_define(cspv_pp* pp, const char* text, const char* end)
{
	const char* p = text;
	while (p < end && (*p == ' ' || *p == '\t')) p++;
	if (p >= end || !cspv_is_ident_start(*p)) cspv_pp_error(pp, "expected macro name after #define");
	const char* ns = p;
	while (p < end && cspv_is_ident_char(*p)) p++;
	const char* name = sintern_range(ns, p);

	cspv_macro* m = (cspv_macro*)cspv_arena_alloc(&pp->ctx->arena, sizeof(cspv_macro));
	memset(m, 0, sizeof(*m));
	m->name = name;
	apush(pp->all_macros, m);

	if (p < end && *p == '(') {
		// Function-like (no space between name and paren).
		m->is_function = true;
		p++;
		for (;;) {
			while (p < end && (*p == ' ' || *p == '\t')) p++;
			if (p < end && *p == ')') { p++; break; }
			if (p >= end || !cspv_is_ident_start(*p)) cspv_pp_error(pp, "bad parameter list for macro '%s'", name);
			const char* as = p;
			while (p < end && cspv_is_ident_char(*p)) p++;
			apush(m->params, sintern_range(as, p));
			while (p < end && (*p == ' ' || *p == '\t')) p++;
			if (p < end && *p == ',') { p++; continue; }
			if (p < end && *p == ')') { p++; break; }
			cspv_pp_error(pp, "bad parameter list for macro '%s'", name);
		}
	}

	while (p < end && (*p == ' ' || *p == '\t')) p++;
	m->body = cspv_arena_strndup(&pp->ctx->arena, p, (size_t)(end - p));
	map_set(pp->macros, (uint64_t)(uintptr_t)name, m);
}

static void cspv_pp_process_file(cspv_pp* pp, const char* source, int file_index);

// Returns true if content (and location markers) were spliced into the output;
// false when the automatic include guard skipped the file.
static bool cspv_pp_include(cspv_pp* pp, const char* text, const char* end, int parent_file, int parent_line)
{
	const char* p = text;
	while (p < end && (*p == ' ' || *p == '\t')) p++;
	char open = (p < end) ? *p : 0;
	if (open != '"' && open != '<') cspv_pp_error(pp, "expected \"path\" after #include");
	char close = open == '"' ? '"' : '>';
	p++;
	const char* ps = p;
	while (p < end && *p != close) p++;
	if (p >= end) cspv_pp_error(pp, "unterminated #include path");
	const char* path = sintern_range(ps, p);

	// Automatic include guard: each unique path is included once.
	if (map_get(pp->included, (uint64_t)(uintptr_t)path)) return false;
	map_set(pp->included, (uint64_t)(uintptr_t)path, 1);

	if (!pp->opts || !pp->opts->include_resolve) {
		cspv_pp_error(pp, "#include \"%s\" but no include resolver was provided", path);
	}
	const char* content = pp->opts->include_resolve(path, pp->opts->user);
	if (!content) cspv_pp_error(pp, "cannot open include file \"%s\"", path);

	const char* display = path;
	if (pp->opts && pp->opts->display_name) {
		const char* renamed = pp->opts->display_name(path, pp->opts->user);
		if (renamed) display = renamed;
	}
	int new_index = (int)asize(pp->ctx->files);
	apush(pp->ctx->files, display);
	cspv_pp_process_file(pp, content, new_index);

	// Restore location in the including file.
	cspv_pp_marker(pp, parent_line, parent_file);
	pp->line = parent_line;
	pp->ctx->file_index = parent_file;
	return true;
}

static void cspv_pp_process_file(cspv_pp* pp, const char* raw_source, int file_index)
{
	char* source = cspv_pp_strip_comments(pp->ctx, raw_source);
	cspv_pp_marker(pp, 1, file_index);
	pp->ctx->file_index = file_index;
	pp->line = 1;

	int cond_base = (int)asize(pp->conds);
	const char* p = source;
	while (*p) {
		// Build one logical line (join backslash-newline continuations).
		const char* line_start = p;
		int start_line = pp->line;
		int joined = -1; // Scratch slot of the joined line, when the logical line spans several.
		const char* line_end;
		for (;;) {
			line_end = line_start;
			while (*line_end && *line_end != '\n') line_end++;
			bool continued = line_end > line_start && line_end[-1] == '\\';
			if (continued || joined >= 0) {
				if (joined < 0) joined = cspv_pp_tmp(pp, NULL);
				sappend_range(pp->tmp[joined], line_start, continued ? line_end - 1 : line_end);
			}
			if (!continued) break;
			pp->line++;
			line_start = *line_end ? line_end + 1 : line_end;
		}
		const char* ls = joined >= 0 ? pp->tmp[joined] : line_start;
		const char* le = joined >= 0 ? pp->tmp[joined] + slen(pp->tmp[joined]) : line_end;

		// Directive?
		const char* q = ls;
		while (q < le && (*q == ' ' || *q == '\t')) q++;
		bool is_directive = q < le && *q == '#';

		// A function-like macro invocation may span lines: absorb the following lines
		// until its argument list closes, then treat the whole thing as one logical
		// line (as with backslash continuations). Directives are line-based and keep
		// requiring a backslash.
		if (!is_directive && cspv_pp_active(pp)) {
			while (*line_end) {
				cspv_pp_pending pending = cspv_pp_scan_pending(pp, ls, le);
				if (pending == CSPV_PP_COMPLETE) break;
				const char* next = line_end + 1;
				const char* peek = next;
				while (*peek == ' ' || *peek == '\t' || *peek == '\n') peek++;
				// Only join a pending macro name when the next line really does open
				// the argument list, so a bare name never drags an unrelated line up
				// with it. And a directive never becomes argument text: stop, and let
				// the expander report the unterminated invocation.
				if (pending == CSPV_PP_WANT_PAREN && *peek != '(') break;
				if (*peek == '#') break;
				if (joined < 0) {
					joined = cspv_pp_tmp(pp, NULL);
					sappend_range(pp->tmp[joined], ls, le);
				}
				spush(pp->tmp[joined], ' '); // Argument whitespace, standing in for the newline.
				// Absorb one more physical line — plus any backslash continuations it
				// carries, spliced with nothing just as the join loop above does.
				for (;;) {
					const char* next_end = next;
					while (*next_end && *next_end != '\n') next_end++;
					bool continued = next_end > next && next_end[-1] == '\\';
					sappend_range(pp->tmp[joined], next, continued ? next_end - 1 : next_end);
					line_end = next_end;
					if (!continued || !*line_end) break;
					pp->line++;
					next = line_end + 1;
				}
				ls = pp->tmp[joined];
				le = pp->tmp[joined] + slen(pp->tmp[joined]);
				pp->line++;
			}
		}

		if (is_directive) {
			q++;
			while (q < le && (*q == ' ' || *q == '\t')) q++;
			const char* ds = q;
			while (q < le && cspv_is_ident_char(*q)) q++;
			const char* directive = sintern_range(ds, q);
			bool active = cspv_pp_active(pp);

			bool spliced_include = false;
			#define CSPV_DIRECTIVE(kw) (directive == g_cspv_pp_kw.kw)
			if (CSPV_DIRECTIVE(kw_include)) {
				if (active) spliced_include = cspv_pp_include(pp, q, le, file_index, start_line + 1);
			} else if (CSPV_DIRECTIVE(kw_define)) {
				if (active) cspv_pp_define(pp, q, le);
			} else if (CSPV_DIRECTIVE(kw_undef)) {
				if (active) {
					while (q < le && (*q == ' ' || *q == '\t')) q++;
					const char* ns = q;
					while (q < le && cspv_is_ident_char(*q)) q++;
					map_del(pp->macros, (uint64_t)(uintptr_t)sintern_range(ns, q));
				}
			} else if (CSPV_DIRECTIVE(kw_ifdef) || CSPV_DIRECTIVE(kw_ifndef)) {
				bool neg = directive == g_cspv_pp_kw.kw_ifndef;
				while (q < le && (*q == ' ' || *q == '\t')) q++;
				const char* ns = q;
				while (q < le && cspv_is_ident_char(*q)) q++;
				bool defined = map_get(pp->macros, (uint64_t)(uintptr_t)sintern_range(ns, q)) != NULL;
				cspv_pp_cond c;
				c.parent_active = active;
				c.active = active && (neg ? !defined : defined);
				c.taken = c.active;
				c.seen_else = false;
				apush(pp->conds, c);
			} else if (CSPV_DIRECTIVE(kw_if)) {
				cspv_pp_cond c;
				c.parent_active = active;
				c.active = active && cspv_pp_eval(pp, q, le) != 0;
				c.taken = c.active;
				c.seen_else = false;
				apush(pp->conds, c);
			} else if (CSPV_DIRECTIVE(kw_elif)) {
				if ((int)asize(pp->conds) <= cond_base) cspv_pp_error(pp, "#elif without #if");
				cspv_pp_cond* c = &alast(pp->conds);
				if (c->seen_else) cspv_pp_error(pp, "#elif after #else");
				if (c->taken) c->active = false;
				else c->active = c->parent_active && cspv_pp_eval(pp, q, le) != 0;
				c->taken = c->taken || c->active;
			} else if (CSPV_DIRECTIVE(kw_else)) {
				if ((int)asize(pp->conds) <= cond_base) cspv_pp_error(pp, "#else without #if");
				cspv_pp_cond* c = &alast(pp->conds);
				if (c->seen_else) cspv_pp_error(pp, "duplicate #else");
				c->seen_else = true;
				c->active = c->parent_active && !c->taken;
				c->taken = true;
			} else if (CSPV_DIRECTIVE(kw_endif)) {
				if ((int)asize(pp->conds) <= cond_base) cspv_pp_error(pp, "#endif without #if");
				apop(pp->conds);
			} else if (CSPV_DIRECTIVE(kw_version) || CSPV_DIRECTIVE(kw_extension) || CSPV_DIRECTIVE(kw_pragma) || CSPV_DIRECTIVE(kw_line)) {
				// Accepted and ignored.
			} else {
				if (active) cspv_pp_error(pp, "unknown preprocessor directive '#%s'", directive);
			}
			#undef CSPV_DIRECTIVE
			// The restore marker after a spliced include already terminates the line.
			if (!spliced_include) sappend(pp->out, "\n");
		} else if (cspv_pp_active(pp)) {
			// Expansion errors name the line the logical line began on, matching the
			// marker the lexer sees for this text.
			int resume_line = pp->line;
			pp->line = start_line;
			cspv_pp_expand_into(pp, &pp->out, ls, le, false);
			pp->line = resume_line;
			sappend(pp->out, "\n");
		} else {
			sappend(pp->out, "\n");
		}

		if (joined >= 0) {
			cspv_pp_tmp_pop(pp, joined);
			// Continuations consumed extra physical lines; resync the lexer.
			cspv_pp_marker(pp, pp->line + 1, file_index);
		}

		p = *line_end ? line_end + 1 : line_end;
		pp->line++;
	}

	if ((int)asize(pp->conds) != cond_base) {
		cspv_pp_error(pp, "missing #endif");
	}
}

// Entry: preprocess `source`, returning a heap (ckit) string stored on the ctx for
// cleanup. Registers builtin defines from opts.
static char* cspv_preprocess(cspv_ctx* ctx, const char* source, const CSPV_Options* opts)
{
	cspv_pp_init_keywords();

	cspv_pp* pp = (cspv_pp*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_pp));
	memset(pp, 0, sizeof(*pp));
	ctx->pp = pp;
	pp->ctx = ctx;
	pp->opts = opts;
	pp->out = smake("");

	apush(ctx->files, "shader");

	if (opts) {
		for (int i = 0; i < opts->num_defines; i++) {
			cspv_macro* m = (cspv_macro*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_macro));
			memset(m, 0, sizeof(*m));
			m->name = sintern(opts->defines[i].name);
			m->body = opts->defines[i].value ? cspv_arena_strndup(&ctx->arena, opts->defines[i].value, strlen(opts->defines[i].value)) : "";
			map_set(pp->macros, (uint64_t)(uintptr_t)m->name, m);
		}
	}

	cspv_pp_process_file(pp, source, 0);

	char* out = pp->out;
	pp->out = NULL;
	cspv_pp_free(pp);
	ctx->pp = NULL;

	ctx->file_index = 0;
	return out;
}

//--------------------------------------------------------------------------------------------------
// SPIR-V emission helpers.

static uint32_t cspv_new_id(cspv_ctx* ctx)
{
	return ctx->next_id++;
}

// Scratch of a known size comes from the arena: there is nothing to free, so an error
// while it is in use leaks nothing.
#define CSPV_SCRATCH(ctx, T, count) ((T*)cspv_arena_alloc(&(ctx)->arena, sizeof(T) * (size_t)(count)))

// Append one instruction to a section buffer. `words` are the operand words after the
// opcode word; the opcode word (word count << 16 | opcode) is computed here.
static void cspv_emit(CK_DYNA uint32_t** section, int opcode, const uint32_t* words, int count)
{
	apush(*section, (uint32_t)((count + 1) << 16 | opcode));
	for (int i = 0; i < count; i++) apush(*section, words[i]);
}

// Convenience emitters for fixed small operand counts.
static void cspv_emit1(CK_DYNA uint32_t** s, int op, uint32_t a) { cspv_emit(s, op, &a, 1); }
static void cspv_emit2(CK_DYNA uint32_t** s, int op, uint32_t a, uint32_t b) { uint32_t w[2] = { a, b }; cspv_emit(s, op, w, 2); }
static void cspv_emit3(CK_DYNA uint32_t** s, int op, uint32_t a, uint32_t b, uint32_t c) { uint32_t w[3] = { a, b, c }; cspv_emit(s, op, w, 3); }
static void cspv_emit4(CK_DYNA uint32_t** s, int op, uint32_t a, uint32_t b, uint32_t c, uint32_t d) { uint32_t w[4] = { a, b, c, d }; cspv_emit(s, op, w, 4); }
static void cspv_emit5(CK_DYNA uint32_t** s, int op, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) { uint32_t w[5] = { a, b, c, d, e }; cspv_emit(s, op, w, 5); }

// Push a null-terminated string as words (SPIR-V literal string encoding).
static void cspv_push_string(CK_DYNA uint32_t** section, const char* s)
{
	size_t len = strlen(s) + 1; // Include the null terminator.
	uint32_t word = 0;
	int shift = 0;
	for (size_t i = 0; i < len; i++) {
		word |= (uint32_t)(unsigned char)s[i] << shift;
		shift += 8;
		if (shift == 32) {
			apush(*section, word);
			word = 0;
			shift = 0;
		}
	}
	if (shift != 0) apush(*section, word);
}

// Instruction with a trailing string operand (OpName, OpExtInstImport, ...).
static void cspv_emit_str(CK_DYNA uint32_t** section, int opcode, const uint32_t* words, int count, const char* s)
{
	size_t len = strlen(s) + 1;
	int str_words = (int)((len + 3) / 4);
	apush(*section, (uint32_t)((count + str_words + 1) << 16 | opcode));
	for (int i = 0; i < count; i++) apush(*section, words[i]);
	cspv_push_string(section, s);
}

static void cspv_name_id(cspv_ctx* ctx, uint32_t id, const char* name)
{
	cspv_emit_str(&ctx->names, CSpvOpName, &id, 1, name);
}

//--------------------------------------------------------------------------------------------------
// Type ids. Non-aggregate SPIR-V types must be declared exactly once, so all lookups
// go through a dedup map keyed on the canonical cspv_type pointer.

static uint32_t cspv_const_scalar(cspv_ctx* ctx, cspv_type* type, uint32_t bits);
static bool cspv_is_scalar(cspv_type* t);
static bool cspv_is_vector(cspv_type* t);
static uint32_t cspv_laid_struct_tid(cspv_ctx* ctx, cspv_type* t, int line);
static uint32_t cspv_laid_runtime_array_tid(cspv_ctx* ctx, cspv_type* elem, int line);

static uint32_t cspv_type_id(cspv_ctx* ctx, cspv_type* type)
{
	uint32_t* found = map_get_ptr(ctx->type_ids, (uint64_t)(uintptr_t)type);
	if (found) return *found;

	uint32_t id = cspv_new_id(ctx);
	switch (type->kind) {
	case CSPV_T_VOID:  cspv_emit1(&ctx->globals, CSpvOpTypeVoid, id); break;
	case CSPV_T_BOOL:  cspv_emit1(&ctx->globals, CSpvOpTypeBool, id); break;
	case CSPV_T_INT:   cspv_emit3(&ctx->globals, CSpvOpTypeInt, id, 32, 1); break;
	case CSPV_T_UINT:  cspv_emit3(&ctx->globals, CSpvOpTypeInt, id, 32, 0); break;
	case CSPV_T_FLOAT: cspv_emit2(&ctx->globals, CSpvOpTypeFloat, id, 32); break;
	default: break; // Aggregates handled below (they recurse for element types first).
	}

	if (type->kind == CSPV_T_VEC) {
		uint32_t elem = cspv_type_id(ctx, type->elem);
		cspv_emit3(&ctx->globals, CSpvOpTypeVector, id, elem, (uint32_t)type->cols);
	} else if (type->kind == CSPV_T_ARRAY && type->cols == -1) {
		// Runtime array (SSBO tail). std430 stride comes from the element type;
		// only scalar/vector elements are supported, so stride = aligned size.
		uint32_t elem = cspv_type_id(ctx, type->elem);
		cspv_emit2(&ctx->globals, CSpvOpTypeRuntimeArray, id, elem);
		int stride = 4;
		if (type->elem->kind == CSPV_T_VEC) stride = type->elem->cols == 2 ? 8 : 16;
		cspv_emit3(&ctx->decos, CSpvOpDecorate, id, CSpvDecorationArrayStride, (uint32_t)stride);
	} else if (type->kind == CSPV_T_ARRAY) {
		uint32_t elem = cspv_type_id(ctx, type->elem);
		uint32_t len = cspv_const_scalar(ctx, ctx->t_uint, (uint32_t)type->cols);
		cspv_emit3(&ctx->globals, CSpvOpTypeArray, id, elem, len);
	} else if (type->kind == CSPV_T_STRUCT) {
		uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 1 + asize(type->field_types));
		int n = 0;
		w[n++] = id;
		for (int i = 0; i < (int)asize(type->field_types); i++) {
			w[n++] = cspv_type_id(ctx, type->field_types[i]);
		}
		cspv_emit(&ctx->globals, CSpvOpTypeStruct, w, n);
		cspv_name_id(ctx, id, type->name);
	} else if (type->kind == CSPV_T_MAT) {
		cspv_type* colv = ctx->t_vec[type->rows - 2];
		uint32_t col = cspv_type_id(ctx, colv);
		cspv_emit3(&ctx->globals, CSpvOpTypeMatrix, id, col, (uint32_t)type->cols);
	} else if (type->kind == CSPV_T_IMAGE2D) {
		// Storage image: sampled = 2, with an explicit format. SDL_GPU binds a
		// read-only storage texture as a sampled image
		// (VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE), as HLSL's Texture2D compiles, so a
		// readonly image is one: sampled = 1, format Unknown, read by
		// OpImageFetch.
		bool is_uint = type->cols == 32 || type->cols == 33; // rgba8ui / r32ui
		uint32_t sampled_tid = cspv_type_id(ctx, is_uint ? ctx->t_uint : ctx->t_float);
		uint32_t dim = type->rows == CSPV_IDIM_3D ? 2 /* 3D */ : 1 /* 2D */;
		uint32_t w[8] = { id, sampled_tid, dim, 0, 0, 0, 2 /* storage */, (uint32_t)type->cols };
		if (type->readonly) {
			w[6] = 1; // sampled
			w[7] = 0; // Unknown
		}
		cspv_emit(&ctx->globals, CSpvOpTypeImage, w, 8);
	} else if (type->kind == CSPV_T_SAMPLER2D) {
		// Sampled type is float (sampler2D) or uint (usampler2D).
		uint32_t sampled_tid = cspv_type_id(ctx, type->elem ? type->elem : ctx->t_float);
		uint32_t img = cspv_new_id(ctx);
		// SPIR-V Dim: 2D = 1, 3D = 2, Cube = 3. Arrays set Arrayed, shadow sets Depth.
		uint32_t dim = 1, depth = 0, arrayed = 0;
		switch (type->cols) {
		case CSPV_SDIM_CUBE: dim = 3; break;
		case CSPV_SDIM_3D: dim = 2; break;
		case CSPV_SDIM_2D_ARRAY: arrayed = 1; break;
		case CSPV_SDIM_2D_SHADOW: depth = 1; break;
		case CSPV_SDIM_CUBE_SHADOW: dim = 3; depth = 1; break;
		case CSPV_SDIM_2D_ARRAY_SHADOW: arrayed = 1; depth = 1; break;
		}
		// Sampled type, dim, depth, arrayed, ms 0, sampled 1, format Unknown (=0).
		uint32_t w[8] = { img, sampled_tid, dim, depth, arrayed, 0, 1, 0 };
		cspv_emit(&ctx->globals, CSpvOpTypeImage, w, 8);
		cspv_emit2(&ctx->globals, CSpvOpTypeSampledImage, id, img);
		map_set(ctx->sampler_image_tids, (uint64_t)(uintptr_t)type, img);
	}

	map_set(ctx->type_ids, (uint64_t)(uintptr_t)type, id);
	return id;
}

// Pointer type to a pointee given directly by spirv id (used for laid-out buffer
// interior types that have no cspv_type of their own).
static uint32_t cspv_ptr_type_id_raw(cspv_ctx* ctx, uint32_t tid, int storage)
{
	uint64_t key = ((uint64_t)tid << 4) | (uint32_t)storage;
	uint32_t* found = map_get_ptr(ctx->ptr_type_ids, key);
	if (found) return *found;
	uint32_t id = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpTypePointer, id, (uint32_t)storage, tid);
	map_set(ctx->ptr_type_ids, key, id);
	return id;
}

static uint32_t cspv_ptr_type_id(cspv_ctx* ctx, cspv_type* type, int storage)
{
	return cspv_ptr_type_id_raw(ctx, cspv_type_id(ctx, type), storage);
}

//--------------------------------------------------------------------------------------------------
// Constants (deduped).

static uint32_t cspv_const_scalar(cspv_ctx* ctx, cspv_type* type, uint32_t bits)
{
	uint32_t tid = cspv_type_id(ctx, type);
	uint64_t key = ((uint64_t)tid << 32) | bits;
	uint32_t* found = map_get_ptr(ctx->const_ids, key);
	if (found) return *found;
	uint32_t id = cspv_new_id(ctx);
	if (type->kind == CSPV_T_BOOL) {
		cspv_emit2(&ctx->globals, bits ? CSpvOpConstantTrue : CSpvOpConstantFalse, tid, id);
	} else {
		cspv_emit3(&ctx->globals, CSpvOpConstant, tid, id, bits);
	}
	map_set(ctx->const_ids, key, id);
	return id;
}

static uint32_t cspv_const_float(cspv_ctx* ctx, float f)
{
	uint32_t bits;
	memcpy(&bits, &f, 4);
	return cspv_const_scalar(ctx, ctx->t_float, bits);
}

static uint32_t cspv_const_int(cspv_ctx* ctx, int32_t v)
{
	return cspv_const_scalar(ctx, ctx->t_int, (uint32_t)v);
}

static uint32_t cspv_const_uint(cspv_ctx* ctx, uint32_t v)
{
	return cspv_const_scalar(ctx, ctx->t_uint, v);
}

//--------------------------------------------------------------------------------------------------
// Values. Codegen passes these around: either an rvalue (id) or an lvalue
// (pointer id + optional swizzle applied on load/store).

typedef enum cspv_val_kind
{
	CSPV_V_RVALUE,
	CSPV_V_PTR,      // Loadable/storable pointer.
	CSPV_V_SWIZZLE,  // Swizzle applied to a pointer lvalue.
} cspv_val_kind;

typedef struct cspv_value
{
	cspv_val_kind kind;
	cspv_type* type;      // Type of the value after any swizzle.
	uint32_t id;          // CSPV_V_RVALUE: result id. Otherwise: pointer id.
	int storage;          // CSPV_V_PTR/SWIZZLE: storage class of the pointer.
	uint32_t layout_tid;  // CSPV_V_PTR into a buffer block: laid-out pointee tid (0 = plain).
	cspv_type* base_type; // CSPV_V_SWIZZLE: type behind the pointer.
	uint8_t swiz[4];      // CSPV_V_SWIZZLE: component selects.
	int swiz_count;
} cspv_value;

static cspv_value cspv_rvalue(cspv_type* type, uint32_t id)
{
	cspv_value v;
	memset(&v, 0, sizeof(v));
	v.kind = CSPV_V_RVALUE;
	v.type = type;
	v.id = id;
	return v;
}

// Load an lvalue into an rvalue id, applying any swizzle.
static uint32_t cspv_load(cspv_ctx* ctx, cspv_value* v)
{
	if (v->kind == CSPV_V_RVALUE) return v->id;
	if (v->type->kind == CSPV_T_ARRAY && v->type->cols == -1) {
		cspv_errorf(ctx, 0, "runtime arrays cannot be loaded whole; index them instead");
	}
	// Structs inside buffer blocks have laid-out (offset-decorated) types, which
	// cannot be loaded directly into plain struct values pre SPIR-V 1.4 (no
	// OpCopyLogical). Load field-by-field and reconstruct.
	if (v->kind == CSPV_V_PTR && v->layout_tid && v->type->kind == CSPV_T_STRUCT) {
		cspv_type* st = v->type;
		uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 2 + asize(st->field_types));
		int n = 0;
		uint32_t result = cspv_new_id(ctx);
		w[n++] = cspv_type_id(ctx, st);
		w[n++] = result;
		for (int i = 0; i < (int)asize(st->field_types); i++) {
			cspv_type* ft = st->field_types[i];
			if (!cspv_is_scalar(ft) && !cspv_is_vector(ft)) {
				cspv_errorf(ctx, 0, "cannot load '%s' whole from a buffer block; access its members instead", st->name);
			}
			uint32_t fptr = cspv_new_id(ctx);
			cspv_emit4(&ctx->body, CSpvOpAccessChain, cspv_ptr_type_id(ctx, ft, v->storage), fptr, v->id, cspv_const_int(ctx, i));
			uint32_t fval = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpLoad, cspv_type_id(ctx, ft), fval, fptr);
			w[n++] = fval;
		}
		cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, n);
		return result;
	}
	uint32_t loaded = cspv_new_id(ctx);
	if (v->kind == CSPV_V_PTR) {
		cspv_emit3(&ctx->body, CSpvOpLoad, cspv_type_id(ctx, v->type), loaded, v->id);
		return loaded;
	}
	// Swizzle: load the whole base vector then extract/shuffle.
	cspv_emit3(&ctx->body, CSpvOpLoad, cspv_type_id(ctx, v->base_type), loaded, v->id);
	if (v->swiz_count == 1) {
		uint32_t result = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, v->type), result, loaded, v->swiz[0]);
		return result;
	}
	uint32_t result = cspv_new_id(ctx);
	uint32_t w[4 + 4];
	int n = 0;
	w[n++] = cspv_type_id(ctx, v->type);
	w[n++] = result;
	w[n++] = loaded;
	w[n++] = loaded;
	for (int i = 0; i < v->swiz_count; i++) w[n++] = v->swiz[i];
	cspv_emit(&ctx->body, CSpvOpVectorShuffle, w, n);
	return result;
}

// Store an rvalue into an lvalue.
static void cspv_store(cspv_ctx* ctx, cspv_value* dst, uint32_t src_id, int line)
{
	if (dst->kind == CSPV_V_PTR) {
		cspv_emit2(&ctx->body, CSpvOpStore, dst->id, src_id);
		return;
	}
	if (dst->kind != CSPV_V_SWIZZLE) {
		cspv_errorf(ctx, line, "cannot assign to this expression");
	}
	// Swizzled store: load base, insert/shuffle components, store back.
	cspv_ctx* c = ctx;
	uint32_t base_tid = cspv_type_id(c, dst->base_type);
	uint32_t old_v = cspv_new_id(c);
	cspv_emit3(&c->body, CSpvOpLoad, base_tid, old_v, dst->id);
	uint32_t new_v;
	if (dst->swiz_count == 1) {
		new_v = cspv_new_id(c);
		uint32_t w[5] = { base_tid, new_v, src_id, old_v, dst->swiz[0] };
		cspv_emit(&c->body, CSpvOpCompositeInsert, w, 5);
	} else {
		// Shuffle old and new: components come from old (index i) unless selected by
		// the swizzle, in which case they come from new (index base_cols + position).
		int base_cols = dst->base_type->cols;
		uint32_t w[4 + 4];
		int n = 0;
		new_v = cspv_new_id(c);
		w[n++] = base_tid;
		w[n++] = new_v;
		w[n++] = old_v;
		w[n++] = src_id;
		for (int i = 0; i < base_cols; i++) {
			int sel = i;
			for (int j = 0; j < dst->swiz_count; j++) {
				if (dst->swiz[j] == i) {
					sel = base_cols + j;
					break;
				}
			}
			w[n++] = (uint32_t)sel;
		}
		cspv_emit(&c->body, CSpvOpVectorShuffle, w, n);
	}
	cspv_emit2(&c->body, CSpvOpStore, dst->id, new_v);
}

//--------------------------------------------------------------------------------------------------
// Scopes and symbols.

static void cspv_push_scope(cspv_ctx* ctx)
{
	cspv_scope s;
	memset(&s, 0, sizeof(s));
	apush(ctx->scopes, s);
}

static void cspv_pop_scope(cspv_ctx* ctx)
{
	cspv_scope* s = &alast(ctx->scopes);
	map_free(s->syms);
	apop(ctx->scopes);
}

static cspv_symbol* cspv_find_symbol(cspv_ctx* ctx, const char* name)
{
	for (int i = (int)asize(ctx->scopes) - 1; i >= 0; i--) {
		cspv_symbol* sym = map_get(ctx->scopes[i].syms, (uint64_t)(uintptr_t)name);
		if (sym) return sym;
	}
	return NULL;
}

static cspv_symbol* cspv_add_symbol(cspv_ctx* ctx, const char* name, cspv_sym_kind kind, cspv_type* type, uint32_t id, int storage, int line)
{
	cspv_scope* scope = &alast(ctx->scopes);
	if (map_get(scope->syms, (uint64_t)(uintptr_t)name)) {
		cspv_errorf(ctx, line, "redefinition of '%s'", name);
	}
	cspv_symbol* sym = (cspv_symbol*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_symbol));
	memset(sym, 0, sizeof(*sym));
	sym->kind = kind;
	sym->name = name;
	sym->type = type;
	sym->id = id;
	sym->storage = storage;
	map_set(scope->syms, (uint64_t)(uintptr_t)name, sym);
	return sym;
}

//--------------------------------------------------------------------------------------------------
// Interned keyword table, initialized once per compile.

typedef struct cspv_keywords
{
	const char* kw_layout;
	const char* kw_in;
	const char* kw_out;
	const char* kw_uniform;
	const char* kw_flat;
	const char* kw_const;
	const char* kw_if;
	const char* kw_else;
	const char* kw_for;
	const char* kw_while;
	const char* kw_do;
	const char* kw_switch;
	const char* kw_case;
	const char* kw_default;
	const char* kw_return;
	const char* kw_discard;
	const char* kw_break;
	const char* kw_continue;
	const char* kw_true;
	const char* kw_false;
	const char* kw_void;
	const char* kw_main;
	const char* kw_location;
	const char* kw_set;
	const char* kw_binding;
	const char* kw_gl_Position;
	const char* kw_gl_FragCoord;
	const char* kw_gl_FragDepth;
	const char* kw_struct;
	const char* kw_length;
	const char* kw_buffer;
	const char* kw_readonly;
	const char* kw_writeonly;
	const char* kw_std140;
	const char* kw_std430;
	const char* kw_local_size_x;
	const char* kw_local_size_y;
	const char* kw_local_size_z;
	const char* kw_shared;
	// Storage image formats (value = SPIR-V ImageFormat enum).
	const char* kw_rgba32f;
	const char* kw_rgba16f;
	const char* kw_r32f;
	const char* kw_rgba8;
	const char* kw_rgba8ui;
	const char* kw_r32ui;
	const char* kw_rg32f;
	const char* kw_rg16f;
	const char* kw_r16f;
	const char* kw_rg8;
	const char* kw_r8;
	const char* kw_inout;
	const char* kw_highp;
	const char* kw_mediump;
	const char* kw_lowp;
} cspv_keywords;

static cspv_keywords g_cspv_kw;

static void cspv_init_keywords(void)
{
	g_cspv_kw.kw_layout = sintern("layout");
	g_cspv_kw.kw_in = sintern("in");
	g_cspv_kw.kw_out = sintern("out");
	g_cspv_kw.kw_uniform = sintern("uniform");
	g_cspv_kw.kw_flat = sintern("flat");
	g_cspv_kw.kw_const = sintern("const");
	g_cspv_kw.kw_if = sintern("if");
	g_cspv_kw.kw_else = sintern("else");
	g_cspv_kw.kw_for = sintern("for");
	g_cspv_kw.kw_while = sintern("while");
	g_cspv_kw.kw_do = sintern("do");
	g_cspv_kw.kw_switch = sintern("switch");
	g_cspv_kw.kw_case = sintern("case");
	g_cspv_kw.kw_default = sintern("default");
	g_cspv_kw.kw_return = sintern("return");
	g_cspv_kw.kw_discard = sintern("discard");
	g_cspv_kw.kw_break = sintern("break");
	g_cspv_kw.kw_continue = sintern("continue");
	g_cspv_kw.kw_true = sintern("true");
	g_cspv_kw.kw_false = sintern("false");
	g_cspv_kw.kw_void = sintern("void");
	g_cspv_kw.kw_main = sintern("main");
	g_cspv_kw.kw_location = sintern("location");
	g_cspv_kw.kw_set = sintern("set");
	g_cspv_kw.kw_binding = sintern("binding");
	g_cspv_kw.kw_gl_Position = sintern("gl_Position");
	g_cspv_kw.kw_gl_FragCoord = sintern("gl_FragCoord");
	g_cspv_kw.kw_gl_FragDepth = sintern("gl_FragDepth");
	g_cspv_kw.kw_struct = sintern("struct");
	g_cspv_kw.kw_length = sintern("length");
	g_cspv_kw.kw_buffer = sintern("buffer");
	g_cspv_kw.kw_readonly = sintern("readonly");
	g_cspv_kw.kw_writeonly = sintern("writeonly");
	g_cspv_kw.kw_std140 = sintern("std140");
	g_cspv_kw.kw_std430 = sintern("std430");
	g_cspv_kw.kw_local_size_x = sintern("local_size_x");
	g_cspv_kw.kw_local_size_y = sintern("local_size_y");
	g_cspv_kw.kw_local_size_z = sintern("local_size_z");
	g_cspv_kw.kw_shared = sintern("shared");
	g_cspv_kw.kw_rgba32f = sintern("rgba32f");
	g_cspv_kw.kw_rgba16f = sintern("rgba16f");
	g_cspv_kw.kw_r32f = sintern("r32f");
	g_cspv_kw.kw_rgba8 = sintern("rgba8");
	g_cspv_kw.kw_rgba8ui = sintern("rgba8ui");
	g_cspv_kw.kw_r32ui = sintern("r32ui");
	g_cspv_kw.kw_rg32f = sintern("rg32f");
	g_cspv_kw.kw_rg16f = sintern("rg16f");
	g_cspv_kw.kw_r16f = sintern("r16f");
	g_cspv_kw.kw_rg8 = sintern("rg8");
	g_cspv_kw.kw_r8 = sintern("r8");
	g_cspv_kw.kw_inout = sintern("inout");
	g_cspv_kw.kw_highp = sintern("highp");
	g_cspv_kw.kw_mediump = sintern("mediump");
	g_cspv_kw.kw_lowp = sintern("lowp");
}

// Precision qualifiers are accepted and ignored (SPIR-V for Vulkan has no use for
// them; they only matter to the GLES source CF generates via SPIRV-Cross).
static bool cspv_is_precision_kw(const char* ident)
{
	return ident == g_cspv_kw.kw_highp || ident == g_cspv_kw.kw_mediump || ident == g_cspv_kw.kw_lowp;
}

//--------------------------------------------------------------------------------------------------
// Type name lookup.

static cspv_type* cspv_lookup_type(cspv_ctx* ctx, const char* name)
{
	return map_get(ctx->type_names, (uint64_t)(uintptr_t)name);
}

static bool cspv_at_type(cspv_ctx* ctx)
{
	if (ctx->tok.kind != CSPV_TOK_IDENT) return false;
	if (cspv_is_precision_kw(ctx->tok.ident)) return true;
	return cspv_lookup_type(ctx, ctx->tok.ident) != NULL;
}

static cspv_type* cspv_parse_type(cspv_ctx* ctx)
{
	while (ctx->tok.kind == CSPV_TOK_IDENT && cspv_is_precision_kw(ctx->tok.ident)) cspv_advance(ctx);
	if (ctx->tok.kind != CSPV_TOK_IDENT) cspv_errorf(ctx, ctx->tok.line, "expected type name");
	cspv_type* type = cspv_lookup_type(ctx, ctx->tok.ident);
	if (!type) cspv_errorf(ctx, ctx->tok.line, "unknown type '%s'", ctx->tok.ident);
	cspv_advance(ctx);
	return type;
}

// Canonical array type per (elem, len): array types compare by pointer like all others.
static cspv_type* cspv_array_type(cspv_ctx* ctx, cspv_type* elem, int len)
{
	uint64_t key = ((uint64_t)(uintptr_t)elem << 12) ^ (uint32_t)len;
	cspv_type* found = map_get(ctx->array_types, key);
	if (found) return found;
	cspv_type* t = (cspv_type*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_type));
	memset(t, 0, sizeof(*t));
	t->kind = CSPV_T_ARRAY;
	t->elem = elem;
	t->cols = len;
	map_set(ctx->array_types, key, t);
	return t;
}

static struct cspv_expr* cspv_parse_assign(cspv_ctx* ctx);
static void cspv_const_fold_scalar(cspv_ctx* ctx, cspv_expr* e, cspv_type** out_type, uint32_t* out_bits);

// Parse an optional `[N]` array suffix after a declarator name. N must be a positive
// integer constant expression (literals, folded arithmetic, const globals).
static cspv_type* cspv_parse_array_suffix(cspv_ctx* ctx, cspv_type* base)
{
	if (!cspv_is_punct(ctx, '[')) return base;
	if (base->kind == CSPV_T_ARRAY) cspv_errorf(ctx, ctx->tok.line, "multi-dimensional arrays are not supported");
	int line = ctx->tok.line;
	cspv_advance(ctx);
	cspv_expr* size_expr = cspv_parse_assign(ctx);
	cspv_type* t = NULL;
	uint32_t bits = 0;
	cspv_const_fold_scalar(ctx, size_expr, &t, &bits);
	if (t->kind != CSPV_T_INT && t->kind != CSPV_T_UINT) {
		cspv_errorf(ctx, line, "array size must be an integer constant expression");
	}
	int len = (int)(int32_t)bits;
	if (len <= 0) cspv_errorf(ctx, line, "array size must be positive");
	cspv_expect_punct(ctx, ']');
	if (cspv_is_punct(ctx, '[')) cspv_errorf(ctx, ctx->tok.line, "multi-dimensional arrays are not supported");
	return cspv_array_type(ctx, base, len);
}

//--------------------------------------------------------------------------------------------------
// Expression parsing (precedence climbing).

static cspv_expr* cspv_new_expr(cspv_ctx* ctx, cspv_expr_kind kind, int line)
{
	cspv_expr* e = (cspv_expr*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_expr));
	memset(e, 0, sizeof(*e));
	e->kind = kind;
	e->line = line;
	apush(ctx->ast_exprs, e);
	return e;
}

static cspv_expr* cspv_parse_expr(cspv_ctx* ctx);
static cspv_expr* cspv_parse_assign(cspv_ctx* ctx);

static cspv_expr* cspv_parse_primary(cspv_ctx* ctx)
{
	int line = ctx->tok.line;
	if (cspv_accept_punct(ctx, '(')) {
		cspv_expr* e = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ')');
		return e;
	}
	if (ctx->tok.kind == CSPV_TOK_FLOAT_LIT) {
		cspv_expr* e = cspv_new_expr(ctx, CSPV_E_FLOAT_LIT, line);
		e->u.fval = ctx->tok.float_val;
		cspv_advance(ctx);
		return e;
	}
	if (ctx->tok.kind == CSPV_TOK_INT_LIT || ctx->tok.kind == CSPV_TOK_UINT_LIT) {
		cspv_expr* e = cspv_new_expr(ctx, ctx->tok.kind == CSPV_TOK_INT_LIT ? CSPV_E_INT_LIT : CSPV_E_UINT_LIT, line);
		e->u.ival = ctx->tok.int_val;
		cspv_advance(ctx);
		return e;
	}
	if (ctx->tok.kind == CSPV_TOK_IDENT) {
		const char* name = ctx->tok.ident;
		if (name == g_cspv_kw.kw_true || name == g_cspv_kw.kw_false) {
			cspv_expr* e = cspv_new_expr(ctx, CSPV_E_BOOL_LIT, line);
			e->u.bval = (name == g_cspv_kw.kw_true);
			cspv_advance(ctx);
			return e;
		}
		cspv_advance(ctx);
		// Array constructor: T[](...) or T[N](...).
		int array_size = -1;
		if (cspv_is_punct(ctx, '[') && cspv_lookup_type(ctx, name)) {
			cspv_advance(ctx);
			array_size = 0;
			if (ctx->tok.kind == CSPV_TOK_INT_LIT || ctx->tok.kind == CSPV_TOK_UINT_LIT) {
				array_size = (int)ctx->tok.int_val;
				cspv_advance(ctx);
			}
			cspv_expect_punct(ctx, ']');
		}
		if (cspv_is_punct(ctx, '(')) {
			// Function call or constructor.
			cspv_advance(ctx);
			cspv_expr* e = cspv_new_expr(ctx, CSPV_E_CALL, line);
			e->u.call.name = name;
			e->u.call.args = NULL;
			e->u.call.array_size = array_size;
			if (!cspv_is_punct(ctx, ')')) {
				do {
					cspv_expr* arg = cspv_parse_assign(ctx);
					apush(e->u.call.args, arg);
				} while (cspv_accept_punct(ctx, ','));
			}
			cspv_expect_punct(ctx, ')');
			return e;
		}
		if (array_size != -1) cspv_errorf(ctx, line, "expected '(' after array type");
		cspv_expr* e = cspv_new_expr(ctx, CSPV_E_REF, line);
		e->u.name = name;
		return e;
	}
	cspv_errorf(ctx, line, "unexpected token in expression");
	return NULL;
}

static cspv_expr* cspv_parse_postfix(cspv_ctx* ctx)
{
	cspv_expr* e = cspv_parse_primary(ctx);
	for (;;) {
		int line = ctx->tok.line;
		if (cspv_accept_punct(ctx, '.')) {
			const char* member = cspv_expect_any_ident(ctx);
			if (member == g_cspv_kw.kw_length && cspv_is_punct(ctx, '(')) {
				// arr.length()
				cspv_advance(ctx);
				cspv_expect_punct(ctx, ')');
				cspv_expr* m = cspv_new_expr(ctx, CSPV_E_LENGTH, line);
				m->u.member.base = e;
				e = m;
				continue;
			}
			cspv_expr* m = cspv_new_expr(ctx, CSPV_E_MEMBER, line);
			m->u.member.base = e;
			m->u.member.member = member;
			e = m;
		} else if (cspv_accept_punct(ctx, '[')) {
			cspv_expr* idx = cspv_new_expr(ctx, CSPV_E_INDEX, line);
			idx->u.index.base = e;
			idx->u.index.index = cspv_parse_expr(ctx);
			cspv_expect_punct(ctx, ']');
			e = idx;
		} else if (cspv_is_punct(ctx, CSPV_P_INC) || cspv_is_punct(ctx, CSPV_P_DEC)) {
			cspv_expr* u = cspv_new_expr(ctx, CSPV_E_UNARY, line);
			u->u.un.op = ctx->tok.punct;
			u->u.un.e = e;
			u->u.un.postfix = true;
			cspv_advance(ctx);
			e = u;
		} else {
			break;
		}
	}
	return e;
}

static cspv_expr* cspv_parse_unary(cspv_ctx* ctx)
{
	int line = ctx->tok.line;
	if (ctx->tok.kind == CSPV_TOK_PUNCT) {
		int p = ctx->tok.punct;
		if (p == '-' || p == '!' || p == '~' || p == '+' || p == CSPV_P_INC || p == CSPV_P_DEC) {
			cspv_advance(ctx);
			cspv_expr* operand = cspv_parse_unary(ctx);
			if (p == '+') return operand;
			cspv_expr* e = cspv_new_expr(ctx, CSPV_E_UNARY, line);
			e->u.un.op = p;
			e->u.un.e = operand;
			e->u.un.postfix = false;
			return e;
		}
	}
	return cspv_parse_postfix(ctx);
}

// Binary operator precedence. Higher binds tighter.
static int cspv_binop_prec(int punct)
{
	switch (punct) {
	case '*': case '/': case '%': return 10;
	case '+': case '-': return 9;
	case CSPV_P_SHL: case CSPV_P_SHR: return 8;
	case '<': case '>': case CSPV_P_LE: case CSPV_P_GE: return 7;
	case CSPV_P_EQ: case CSPV_P_NE: return 6;
	case '&': return 5;
	case '^': return 4;
	case '|': return 3;
	case CSPV_P_AND: return 2;
	case CSPV_P_OR: return 1;
	default: return 0;
	}
}

static cspv_expr* cspv_parse_binary(cspv_ctx* ctx, int min_prec)
{
	cspv_expr* lhs = cspv_parse_unary(ctx);
	for (;;) {
		if (ctx->tok.kind != CSPV_TOK_PUNCT) break;
		int op = ctx->tok.punct;
		int prec = cspv_binop_prec(op);
		if (prec == 0 || prec < min_prec) break;
		int line = ctx->tok.line;
		cspv_advance(ctx);
		cspv_expr* rhs = cspv_parse_binary(ctx, prec + 1);
		cspv_expr* e = cspv_new_expr(ctx, CSPV_E_BINARY, line);
		e->u.bin.op = op;
		e->u.bin.l = lhs;
		e->u.bin.r = rhs;
		lhs = e;
	}
	return lhs;
}

static cspv_expr* cspv_parse_ternary(cspv_ctx* ctx)
{
	cspv_expr* cond = cspv_parse_binary(ctx, 1);
	if (cspv_accept_punct(ctx, '?')) {
		int line = cond->line;
		cspv_expr* a = cspv_parse_assign(ctx);
		cspv_expect_punct(ctx, ':');
		cspv_expr* b = cspv_parse_assign(ctx);
		cspv_expr* e = cspv_new_expr(ctx, CSPV_E_COND, line);
		e->u.cond.c = cond;
		e->u.cond.a = a;
		e->u.cond.b = b;
		return e;
	}
	return cond;
}

static bool cspv_is_assign_op(int punct)
{
	switch (punct) {
	case '=':
	case CSPV_P_ADD_ASSIGN: case CSPV_P_SUB_ASSIGN: case CSPV_P_MUL_ASSIGN:
	case CSPV_P_DIV_ASSIGN: case CSPV_P_MOD_ASSIGN: case CSPV_P_AND_ASSIGN:
	case CSPV_P_OR_ASSIGN: case CSPV_P_XOR_ASSIGN: case CSPV_P_SHL_ASSIGN:
	case CSPV_P_SHR_ASSIGN:
		return true;
	}
	return false;
}

static cspv_expr* cspv_parse_assign(cspv_ctx* ctx)
{
	cspv_expr* lhs = cspv_parse_ternary(ctx);
	if (ctx->tok.kind == CSPV_TOK_PUNCT && cspv_is_assign_op(ctx->tok.punct)) {
		int op = ctx->tok.punct;
		int line = ctx->tok.line;
		cspv_advance(ctx);
		cspv_expr* rhs = cspv_parse_assign(ctx); // Right-associative.
		cspv_expr* e = cspv_new_expr(ctx, CSPV_E_BINARY, line);
		e->u.bin.op = op;
		e->u.bin.l = lhs;
		e->u.bin.r = rhs;
		return e;
	}
	return lhs;
}

static cspv_expr* cspv_parse_expr(cspv_ctx* ctx)
{
	// Comma operator is not supported (it never appears in CF shaders outside for-loop
	// headers, which parse their clauses individually).
	return cspv_parse_assign(ctx);
}

//--------------------------------------------------------------------------------------------------
// Statement parsing.

static cspv_stmt* cspv_new_stmt(cspv_ctx* ctx, cspv_stmt_kind kind, int line)
{
	cspv_stmt* s = (cspv_stmt*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_stmt));
	memset(s, 0, sizeof(*s));
	s->kind = kind;
	s->line = line;
	apush(ctx->ast_stmts, s);
	return s;
}

static cspv_stmt* cspv_parse_stmt(cspv_ctx* ctx);

static cspv_stmt* cspv_parse_block(cspv_ctx* ctx)
{
	int line = ctx->tok.line;
	cspv_expect_punct(ctx, '{');
	cspv_stmt* block = cspv_new_stmt(ctx, CSPV_S_BLOCK, line);
	while (!cspv_is_punct(ctx, '}')) {
		if (ctx->tok.kind == CSPV_TOK_EOF) cspv_errorf(ctx, ctx->tok.line, "unexpected end of file inside block");
		cspv_stmt* s = cspv_parse_stmt(ctx);
		apush(block->u.block, s);
	}
	cspv_advance(ctx); // '}'
	return block;
}

// Parse a declaration statement: `[const] type name [= init];`. The array suffix
// may sit on the type (`vec2[8] v`) or the name (`vec2 v[8]`). Assumes caller
// verified the leading type token.
static cspv_stmt* cspv_parse_decl_stmt(cspv_ctx* ctx)
{
	int line = ctx->tok.line;
	cspv_type* base_type = cspv_parse_type(ctx);
	base_type = cspv_parse_array_suffix(ctx, base_type);

	cspv_stmt* head = NULL;
	cspv_stmt* tail = NULL;
	do {
		const char* name = cspv_expect_any_ident(ctx);
		cspv_type* type = cspv_parse_array_suffix(ctx, base_type);
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_DECL, line);
		s->u.decl.type = type;
		s->u.decl.name = name;
		if (cspv_accept_punct(ctx, '=')) {
			s->u.decl.init = cspv_parse_assign(ctx);
		}
		if (tail) tail->u.decl.next_decl = s;
		else head = s;
		tail = s;
	} while (cspv_accept_punct(ctx, ','));
	cspv_expect_punct(ctx, ';');
	return head;
}

// Expression with the comma operator (evaluate left, result is right). Only valid
// in for-loop clauses and expression statements.
static cspv_expr* cspv_parse_comma_expr(cspv_ctx* ctx)
{
	cspv_expr* e = cspv_parse_assign(ctx);
	while (cspv_is_punct(ctx, ',')) {
		int line = ctx->tok.line;
		cspv_advance(ctx);
		cspv_expr* rhs = cspv_parse_assign(ctx);
		cspv_expr* seq = cspv_new_expr(ctx, CSPV_E_BINARY, line);
		seq->u.bin.op = ',';
		seq->u.bin.l = e;
		seq->u.bin.r = rhs;
		e = seq;
	}
	return e;
}

static cspv_stmt* cspv_parse_stmt(cspv_ctx* ctx)
{
	int line = ctx->tok.line;

	if (cspv_is_punct(ctx, '{')) return cspv_parse_block(ctx);

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_if)) {
		cspv_expect_punct(ctx, '(');
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_IF, line);
		s->u.if_s.cond = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ')');
		s->u.if_s.then_s = cspv_parse_stmt(ctx);
		if (cspv_accept_ident(ctx, g_cspv_kw.kw_else)) {
			s->u.if_s.else_s = cspv_parse_stmt(ctx);
		}
		return s;
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_for)) {
		cspv_expect_punct(ctx, '(');
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_FOR, line);
		if (!cspv_accept_punct(ctx, ';')) {
			if (cspv_at_type(ctx)) {
				s->u.for_s.init = cspv_parse_decl_stmt(ctx); // Consumes the ';'.
			} else {
				cspv_stmt* init = cspv_new_stmt(ctx, CSPV_S_EXPR, ctx->tok.line);
				init->u.expr = cspv_parse_expr(ctx);
				s->u.for_s.init = init;
				cspv_expect_punct(ctx, ';');
			}
		}
		if (!cspv_is_punct(ctx, ';')) s->u.for_s.cond = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ';');
		if (!cspv_is_punct(ctx, ')')) s->u.for_s.iter = cspv_parse_comma_expr(ctx);
		cspv_expect_punct(ctx, ')');
		s->u.for_s.body = cspv_parse_stmt(ctx);
		return s;
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_while)) {
		cspv_expect_punct(ctx, '(');
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_WHILE, line);
		s->u.while_s.cond = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ')');
		s->u.while_s.body = cspv_parse_stmt(ctx);
		return s;
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_do)) {
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_DO, line);
		s->u.while_s.body = cspv_parse_stmt(ctx);
		if (!cspv_accept_ident(ctx, g_cspv_kw.kw_while)) cspv_errorf(ctx, ctx->tok.line, "expected 'while' after do-block");
		cspv_expect_punct(ctx, '(');
		s->u.while_s.cond = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ')');
		cspv_expect_punct(ctx, ';');
		return s;
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_switch)) {
		cspv_expect_punct(ctx, '(');
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_SWITCH, line);
		s->u.switch_s.sel = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ')');
		cspv_expect_punct(ctx, '{');
		cspv_switch_group* cur = NULL;
		while (!cspv_is_punct(ctx, '}')) {
			if (ctx->tok.kind == CSPV_TOK_EOF) cspv_errorf(ctx, ctx->tok.line, "unexpected end of file inside switch");
			if (cspv_accept_ident(ctx, g_cspv_kw.kw_case) || cspv_is_ident(ctx, g_cspv_kw.kw_default)) {
				bool is_default = false;
				int64_t label = 0;
				if (cspv_is_ident(ctx, g_cspv_kw.kw_default)) {
					cspv_advance(ctx);
					is_default = true;
				} else {
					// Case labels are integer literals (optionally negated).
					bool neg = cspv_accept_punct(ctx, '-');
					if (ctx->tok.kind != CSPV_TOK_INT_LIT && ctx->tok.kind != CSPV_TOK_UINT_LIT) {
						cspv_errorf(ctx, ctx->tok.line, "case label must be an integer literal");
					}
					label = (int64_t)ctx->tok.int_val;
					if (neg) label = -label;
					cspv_advance(ctx);
				}
				cspv_expect_punct(ctx, ':');
				// Consecutive labels with no statements between them share a group.
				bool start_new = true;
				if (cur && asize(cur->stmts) == 0) start_new = false;
				if (start_new) {
					cspv_switch_group g;
					memset(&g, 0, sizeof(g));
					apush(s->u.switch_s.groups, g);
					cur = &alast(s->u.switch_s.groups);
				}
				if (is_default) cur->is_default = true;
				else apush(cur->labels, label);
			} else {
				if (!cur) cspv_errorf(ctx, ctx->tok.line, "statement before first 'case' in switch");
				cspv_stmt* body_stmt = cspv_parse_stmt(ctx);
				apush(cur->stmts, body_stmt);
				cur = &alast(s->u.switch_s.groups); // Re-fetch: apush may have moved the array.
			}
		}
		cspv_advance(ctx); // '}'
		return s;
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_return)) {
		cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_RETURN, line);
		if (!cspv_is_punct(ctx, ';')) s->u.ret = cspv_parse_expr(ctx);
		cspv_expect_punct(ctx, ';');
		return s;
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_discard)) {
		cspv_expect_punct(ctx, ';');
		return cspv_new_stmt(ctx, CSPV_S_DISCARD, line);
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_break)) {
		cspv_expect_punct(ctx, ';');
		return cspv_new_stmt(ctx, CSPV_S_BREAK, line);
	}

	if (cspv_accept_ident(ctx, g_cspv_kw.kw_continue)) {
		cspv_expect_punct(ctx, ';');
		return cspv_new_stmt(ctx, CSPV_S_CONTINUE, line);
	}

	// `const` on locals is accepted and ignored (locals are Function-storage
	// OpVariables either way; downstream compilers do const propagation).
	if (cspv_accept_ident(ctx, g_cspv_kw.kw_const)) {
		if (!cspv_at_type(ctx)) cspv_errorf(ctx, ctx->tok.line, "expected type after 'const'");
		return cspv_parse_decl_stmt(ctx);
	}

	if (cspv_at_type(ctx)) {
		// Could be a declaration (`vec2 x`, `vec2[8] x`) or a constructor expression
		// statement (`vec2(...)`, `vec2[8](...)`). Distinguish by lookahead.
		if (cspv_peek(ctx, 1)->kind == CSPV_TOK_IDENT) {
			return cspv_parse_decl_stmt(ctx);
		}
		if (cspv_peek(ctx, 1)->kind == CSPV_TOK_PUNCT && cspv_peek(ctx, 1)->punct == '[' &&
		    cspv_peek(ctx, 4)->kind == CSPV_TOK_IDENT) {
			return cspv_parse_decl_stmt(ctx);
		}
	}

	cspv_stmt* s = cspv_new_stmt(ctx, CSPV_S_EXPR, line);
	s->u.expr = cspv_parse_expr(ctx);
	cspv_expect_punct(ctx, ';');
	return s;
}

//--------------------------------------------------------------------------------------------------
// Layout qualifiers.

typedef struct cspv_layout
{
	int location;
	int set;
	int binding;
	int local_size[3]; // -1 when unspecified.
	int format;        // SPIR-V ImageFormat enum, -1 when unspecified.
} cspv_layout;

static cspv_layout cspv_parse_layout(cspv_ctx* ctx)
{
	cspv_layout layout;
	layout.location = -1;
	layout.set = -1;
	layout.binding = -1;
	layout.local_size[0] = layout.local_size[1] = layout.local_size[2] = -1;
	layout.format = -1;
	cspv_expect_punct(ctx, '(');
	do {
		const char* key = cspv_expect_any_ident(ctx);
		int value = -1;
		if (cspv_accept_punct(ctx, '=')) {
			// An integer constant expression, as an array size is.
			int line = ctx->tok.line;
			cspv_expr* v = cspv_parse_assign(ctx);
			cspv_type* t = NULL;
			uint32_t bits = 0;
			cspv_const_fold_scalar(ctx, v, &t, &bits);
			if (t->kind != CSPV_T_INT && t->kind != CSPV_T_UINT) {
				cspv_errorf(ctx, line, "expected an integer constant expression for layout qualifier '%s'", key);
			}
			if ((int32_t)bits < 0) cspv_errorf(ctx, line, "layout qualifier '%s' cannot be negative", key);
			value = (int)bits;
		}
		if (key == g_cspv_kw.kw_location) layout.location = value;
		else if (key == g_cspv_kw.kw_set) layout.set = value;
		else if (key == g_cspv_kw.kw_binding) layout.binding = value;
		else if (key == g_cspv_kw.kw_std140 || key == g_cspv_kw.kw_std430) { /* Implied by block kind. */ }
		else if (key == g_cspv_kw.kw_local_size_x) layout.local_size[0] = value;
		else if (key == g_cspv_kw.kw_local_size_y) layout.local_size[1] = value;
		else if (key == g_cspv_kw.kw_local_size_z) layout.local_size[2] = value;
		else if (key == g_cspv_kw.kw_rgba32f) layout.format = 1;
		else if (key == g_cspv_kw.kw_rgba16f) layout.format = 2;
		else if (key == g_cspv_kw.kw_r32f) layout.format = 3;
		else if (key == g_cspv_kw.kw_rgba8) layout.format = 4;
		else if (key == g_cspv_kw.kw_rgba8ui) layout.format = 32;
		else if (key == g_cspv_kw.kw_r32ui) layout.format = 33;
		// Extended formats (require the StorageImageExtendedFormats capability).
		else if (key == g_cspv_kw.kw_rg32f) layout.format = 6;
		else if (key == g_cspv_kw.kw_rg16f) layout.format = 7;
		else if (key == g_cspv_kw.kw_r16f) layout.format = 9;
		else if (key == g_cspv_kw.kw_rg8) layout.format = 13;
		else if (key == g_cspv_kw.kw_r8) layout.format = 15;
		else cspv_errorf(ctx, ctx->tok.line, "unsupported layout qualifier '%s'", key);
	} while (cspv_accept_punct(ctx, ','));
	cspv_expect_punct(ctx, ')');
	return layout;
}

//--------------------------------------------------------------------------------------------------
// Type utilities.

static bool cspv_is_scalar(cspv_type* t)
{
	return t->kind == CSPV_T_BOOL || t->kind == CSPV_T_INT || t->kind == CSPV_T_UINT || t->kind == CSPV_T_FLOAT;
}

static bool cspv_is_vector(cspv_type* t)
{
	return t->kind == CSPV_T_VEC;
}

// Scalar element type of a scalar or vector.
static cspv_type* cspv_elem_type(cspv_type* t)
{
	return t->kind == CSPV_T_VEC ? t->elem : t;
}

static int cspv_num_components(cspv_type* t)
{
	return t->kind == CSPV_T_VEC ? t->cols : 1;
}

// vecN type with the given scalar element type. n == 1 returns the scalar itself.
static cspv_type* cspv_vec_type(cspv_ctx* ctx, cspv_type* elem, int n)
{
	if (n == 1) return elem;
	switch (elem->kind) {
	case CSPV_T_FLOAT: return ctx->t_vec[n - 2];
	case CSPV_T_INT:   return ctx->t_ivec[n - 2];
	case CSPV_T_UINT:  return ctx->t_uvec[n - 2];
	case CSPV_T_BOOL:  return ctx->t_bvec[n - 2];
	default: return NULL;
	}
}

static const char* cspv_type_name(cspv_type* t)
{
	switch (t->kind) {
	case CSPV_T_VOID: return "void";
	case CSPV_T_BOOL: return "bool";
	case CSPV_T_INT: return "int";
	case CSPV_T_UINT: return "uint";
	case CSPV_T_FLOAT: return "float";
	case CSPV_T_SAMPLER2D:
		switch (t->cols) {
		case CSPV_SDIM_CUBE: return "samplerCube";
		case CSPV_SDIM_3D: return "sampler3D";
		case CSPV_SDIM_2D_ARRAY: return "sampler2DArray";
		case CSPV_SDIM_2D_SHADOW: return "sampler2DShadow";
		case CSPV_SDIM_CUBE_SHADOW: return "samplerCubeShadow";
		case CSPV_SDIM_2D_ARRAY_SHADOW: return "sampler2DArrayShadow";
		default: return t->elem && t->elem->kind == CSPV_T_UINT ? "usampler2D" : "sampler2D";
		}
	case CSPV_T_ARRAY: return "array";
	case CSPV_T_STRUCT: return t->name;
	case CSPV_T_IMAGE2D: return t->rows == CSPV_IDIM_3D ? "image3D" : !t->elem ? "image2D" : t->elem->kind == CSPV_T_UINT ? "uimage2D" : "iimage2D";
	case CSPV_T_MAT:
		switch (t->cols) { case 2: return "mat2"; case 3: return "mat3"; default: return "mat4"; }
	case CSPV_T_VEC:
		switch (t->elem->kind) {
		case CSPV_T_FLOAT: switch (t->cols) { case 2: return "vec2"; case 3: return "vec3"; default: return "vec4"; }
		case CSPV_T_INT:   switch (t->cols) { case 2: return "ivec2"; case 3: return "ivec3"; default: return "ivec4"; }
		case CSPV_T_UINT:  switch (t->cols) { case 2: return "uvec2"; case 3: return "uvec3"; default: return "uvec4"; }
		default:           switch (t->cols) { case 2: return "bvec2"; case 3: return "bvec3"; default: return "bvec4"; }
		}
	}
	return "?";
}

// Rank for implicit numeric promotion: int -> uint -> float.
static int cspv_promo_rank(cspv_type_kind k)
{
	switch (k) {
	case CSPV_T_INT: return 1;
	case CSPV_T_UINT: return 2;
	case CSPV_T_FLOAT: return 3;
	default: return 0;
	}
}

//--------------------------------------------------------------------------------------------------
// Conversions and splats.

static uint32_t cspv_splat(cspv_ctx* ctx, uint32_t scalar_id, cspv_type* scalar_type, int n, cspv_type** out_type);

// Convert an rvalue between scalar-element types of equal component count.
// Returns the (possibly new) rvalue id. Errors if no implicit conversion exists.
static uint32_t cspv_convert(cspv_ctx* ctx, uint32_t id, cspv_type* from, cspv_type* to, int line)
{
	if (from == to) return id;
	int n_from = cspv_num_components(from);
	int n_to = cspv_num_components(to);
	cspv_type_kind fk = cspv_elem_type(from)->kind;
	cspv_type_kind tk = cspv_elem_type(to)->kind;
	if (n_from != n_to) {
		cspv_errorf(ctx, line, "cannot convert '%s' to '%s'", cspv_type_name(from), cspv_type_name(to));
	}
	if (fk == tk) return id;
	if (fk == CSPV_T_BOOL || tk == CSPV_T_BOOL) {
		// Constructors only (no implicit conversion involves bool): true is 1 and false 0,
		// and a number is true unless it is 0, a NaN being true.
		cspv_type* num = fk == CSPV_T_BOOL ? cspv_elem_type(to) : cspv_elem_type(from);
		if (num->kind != CSPV_T_INT && num->kind != CSPV_T_UINT && num->kind != CSPV_T_FLOAT) {
			cspv_errorf(ctx, line, "cannot convert '%s' to '%s'", cspv_type_name(from), cspv_type_name(to));
		}
		uint32_t zero = cspv_const_scalar(ctx, num, 0);
		if (n_to > 1) zero = cspv_splat(ctx, zero, num, n_to, NULL);
		uint32_t result = cspv_new_id(ctx);
		if (fk == CSPV_T_BOOL) {
			float f = 1.0f;
			uint32_t one_bits = 1;
			if (num->kind == CSPV_T_FLOAT) memcpy(&one_bits, &f, 4);
			uint32_t one = cspv_const_scalar(ctx, num, one_bits);
			if (n_to > 1) one = cspv_splat(ctx, one, num, n_to, NULL);
			cspv_emit5(&ctx->body, CSpvOpSelect, cspv_type_id(ctx, to), result, id, one, zero);
		} else {
			int cmp = num->kind == CSPV_T_FLOAT ? CSpvOpFUnordNotEqual : CSpvOpINotEqual;
			cspv_emit4(&ctx->body, cmp, cspv_type_id(ctx, to), result, id, zero);
		}
		return result;
	}
	int op = 0;
	if (fk == CSPV_T_INT && tk == CSPV_T_FLOAT) op = CSpvOpConvertSToF;
	else if (fk == CSPV_T_UINT && tk == CSPV_T_FLOAT) op = CSpvOpConvertUToF;
	else if (fk == CSPV_T_INT && tk == CSPV_T_UINT) op = CSpvOpBitcast;
	else if (fk == CSPV_T_UINT && tk == CSPV_T_INT) op = CSpvOpBitcast;
	else if (fk == CSPV_T_FLOAT && tk == CSPV_T_INT) op = CSpvOpConvertFToS;  // Explicit constructor conversions only.
	else if (fk == CSPV_T_FLOAT && tk == CSPV_T_UINT) op = CSpvOpConvertFToU;
	else cspv_errorf(ctx, line, "cannot convert '%s' to '%s'", cspv_type_name(from), cspv_type_name(to));
	uint32_t result = cspv_new_id(ctx);
	cspv_emit3(&ctx->body, op, cspv_type_id(ctx, to), result, id);
	return result;
}

// True if `from` implicitly converts to `to` (per GLSL 450: int -> uint -> float,
// same component counts).
static bool cspv_implicitly_converts(cspv_type* from, cspv_type* to)
{
	if (from == to) return true;
	if (cspv_num_components(from) != cspv_num_components(to)) return false;
	if (cspv_is_scalar(from) != cspv_is_scalar(to) && !(cspv_is_vector(from) && cspv_is_vector(to))) return false;
	int fr = cspv_promo_rank(cspv_elem_type(from)->kind);
	int tr = cspv_promo_rank(cspv_elem_type(to)->kind);
	return fr != 0 && tr != 0 && fr <= tr;
}

// Splat a scalar rvalue into a vector of n copies.
static uint32_t cspv_splat(cspv_ctx* ctx, uint32_t scalar_id, cspv_type* scalar_type, int n, cspv_type** out_type)
{
	cspv_type* vt = cspv_vec_type(ctx, scalar_type, n);
	uint32_t result = cspv_new_id(ctx);
	uint32_t w[2 + 4];
	int c = 0;
	w[c++] = cspv_type_id(ctx, vt);
	w[c++] = result;
	for (int i = 0; i < n; i++) w[c++] = scalar_id;
	cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, c);
	if (out_type) *out_type = vt;
	return result;
}

//--------------------------------------------------------------------------------------------------
// Expression codegen.

static cspv_value cspv_gen_expr(cspv_ctx* ctx, cspv_expr* e);

static uint32_t cspv_gen_rvalue(cspv_ctx* ctx, cspv_expr* e, cspv_type** out_type)
{
	cspv_value v = cspv_gen_expr(ctx, e);
	if (out_type) *out_type = v.type;
	return cspv_load(ctx, &v);
}

// Spill a value into a Function-storage variable so it can be indexed with
// OpAccessChain. Returns a pointer lvalue (mutations write to the copy).
static cspv_value cspv_spill(cspv_ctx* ctx, cspv_value* v)
{
	uint32_t loaded = cspv_load(ctx, v);
	uint32_t var = cspv_new_id(ctx);
	uint32_t ptr_tid = cspv_ptr_type_id(ctx, v->type, CSpvStorageFunction);
	cspv_emit3(&ctx->local_vars, CSpvOpVariable, ptr_tid, var, CSpvStorageFunction);
	cspv_emit2(&ctx->body, CSpvOpStore, var, loaded);
	cspv_value out;
	memset(&out, 0, sizeof(out));
	out.kind = CSPV_V_PTR;
	out.type = v->type;
	out.id = var;
	out.storage = CSpvStorageFunction;
	return out;
}

// Generate an rvalue converted to an expected type.
static uint32_t cspv_gen_rvalue_as(cspv_ctx* ctx, cspv_expr* e, cspv_type* want)
{
	cspv_type* type = NULL;
	uint32_t id = cspv_gen_rvalue(ctx, e, &type);
	if (type != want && !cspv_implicitly_converts(type, want)) {
		cspv_errorf(ctx, e->line, "cannot convert '%s' to '%s'", cspv_type_name(type), cspv_type_name(want));
	}
	e->want = want; // Recorded for the transpiler backends (see cspv_expr).
	return cspv_convert(ctx, id, type, want, e->line);
}

// Balance two numeric operands: promote scalar element types, splat scalars against
// vectors. Outputs matching ids/types.
static void cspv_balance(cspv_ctx* ctx, int line, uint32_t* a_id, cspv_type** a_type, uint32_t* b_id, cspv_type** b_type)
{
	cspv_type* at = *a_type;
	cspv_type* bt = *b_type;
	cspv_type_kind ak = cspv_elem_type(at)->kind;
	cspv_type_kind bk = cspv_elem_type(bt)->kind;
	int ar = cspv_promo_rank(ak);
	int br = cspv_promo_rank(bk);
	if (ar == 0 || br == 0) {
		cspv_errorf(ctx, line, "invalid operands ('%s' and '%s')", cspv_type_name(at), cspv_type_name(bt));
	}

	// Promote element types to the higher rank.
	cspv_type* elem = ar >= br ? cspv_elem_type(at) : cspv_elem_type(bt);
	if (cspv_elem_type(at) != elem) {
		cspv_type* want = cspv_vec_type(ctx, elem, cspv_num_components(at));
		*a_id = cspv_convert(ctx, *a_id, at, want, line);
		at = want;
	}
	if (cspv_elem_type(bt) != elem) {
		cspv_type* want = cspv_vec_type(ctx, elem, cspv_num_components(bt));
		*b_id = cspv_convert(ctx, *b_id, bt, want, line);
		bt = want;
	}

	// Splat scalars against vectors.
	if (cspv_is_vector(at) && cspv_is_scalar(bt)) {
		*b_id = cspv_splat(ctx, *b_id, bt, at->cols, &bt);
	} else if (cspv_is_scalar(at) && cspv_is_vector(bt)) {
		*a_id = cspv_splat(ctx, *a_id, at, bt->cols, &at);
	} else if (cspv_is_vector(at) && cspv_is_vector(bt) && at->cols != bt->cols) {
		cspv_errorf(ctx, line, "vector size mismatch ('%s' and '%s')", cspv_type_name(at), cspv_type_name(bt));
	}

	*a_type = at;
	*b_type = bt;
}

// Generate an expression just to learn its type, then drop what it emitted. The
// instructions never reach the module; ids allocated during the dry run are simply
// wasted (harmless).
static cspv_type* cspv_dry_run_type(cspv_ctx* ctx, cspv_expr* e)
{
	int body_size = (int)asize(ctx->body);
	int locals_size = (int)asize(ctx->local_vars);
	bool saved_terminated = ctx->block_terminated;
	cspv_value v = cspv_gen_expr(ctx, e);
	if (ctx->body) asetlen(ctx->body, body_size);
	if (ctx->local_vars) asetlen(ctx->local_vars, locals_size);
	ctx->block_terminated = saved_terminated;
	return v.type;
}

// The common type two operands promote to (int -> uint -> float, scalars splat
// against vectors), without emitting any conversion code.
static cspv_type* cspv_unify_types(cspv_ctx* ctx, cspv_type* at, cspv_type* bt, int line)
{
	if (at == bt) return at;
	int ar = cspv_promo_rank(cspv_elem_type(at)->kind);
	int br = cspv_promo_rank(cspv_elem_type(bt)->kind);
	if (ar == 0 || br == 0) {
		cspv_errorf(ctx, line, "mismatched types ('%s' and '%s')", cspv_type_name(at), cspv_type_name(bt));
	}
	cspv_type* elem = ar >= br ? cspv_elem_type(at) : cspv_elem_type(bt);
	int cols_a = cspv_num_components(at);
	int cols_b = cspv_num_components(bt);
	if (cspv_is_vector(at) && cspv_is_vector(bt) && cols_a != cols_b) {
		cspv_errorf(ctx, line, "vector size mismatch ('%s' and '%s')", cspv_type_name(at), cspv_type_name(bt));
	}
	return cspv_vec_type(ctx, elem, cols_a > cols_b ? cols_a : cols_b);
}

// Emit an arithmetic/bitwise/comparison binary op on balanced operands.
static cspv_value cspv_gen_binop(cspv_ctx* ctx, int op, int line, uint32_t a, cspv_type* at, uint32_t b, cspv_type* bt)
{
	// Matrix operations (square matrices only).
	if (at->kind == CSPV_T_MAT || bt->kind == CSPV_T_MAT) {
		// Addition/subtraction: SPIR-V has no matrix OpFAdd/OpFSub, so decompose into
		// per-column vector ops and reassemble. The transpilers print `m + m` natively.
		if ((op == '+' || op == '-') && at->kind == CSPV_T_MAT && bt->kind == CSPV_T_MAT) {
			if (at != bt) cspv_errorf(ctx, line, "matrix size mismatch");
			cspv_type* col_t = ctx->t_vec[at->rows - 2];
			uint32_t col_tid = cspv_type_id(ctx, col_t);
			uint32_t cols[4];
			for (int c = 0; c < at->cols; ++c) {
				uint32_t ca = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, col_tid, ca, a, (uint32_t)c);
				uint32_t cb = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, col_tid, cb, b, (uint32_t)c);
				uint32_t cr = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, op == '+' ? CSpvOpFAdd : CSpvOpFSub, col_tid, cr, ca, cb);
				cols[c] = cr;
			}
			uint32_t result = cspv_new_id(ctx);
			uint32_t w[2 + 4] = { cspv_type_id(ctx, at), result };
			for (int c = 0; c < at->cols; ++c) w[2 + c] = cols[c];
			cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, 2 + at->cols);
			return cspv_rvalue(at, result);
		}
		if (op != '*') {
			cspv_errorf(ctx, line, "only '*', '+', and '-' are supported with matrix operands");
		}
		uint32_t result = cspv_new_id(ctx);
		if (at->kind == CSPV_T_MAT && bt->kind == CSPV_T_MAT) {
			if (at != bt) cspv_errorf(ctx, line, "matrix size mismatch");
			cspv_emit4(&ctx->body, CSpvOpMatrixTimesMatrix, cspv_type_id(ctx, at), result, a, b);
			return cspv_rvalue(at, result);
		}
		if (at->kind == CSPV_T_MAT && cspv_is_vector(bt)) {
			if (bt->elem->kind != CSPV_T_FLOAT || bt->cols != at->cols) cspv_errorf(ctx, line, "matrix/vector size mismatch");
			cspv_type* rt = ctx->t_vec[at->rows - 2];
			cspv_emit4(&ctx->body, CSpvOpMatrixTimesVector, cspv_type_id(ctx, rt), result, a, b);
			return cspv_rvalue(rt, result);
		}
		if (cspv_is_vector(at) && bt->kind == CSPV_T_MAT) {
			if (at->elem->kind != CSPV_T_FLOAT || at->cols != bt->rows) cspv_errorf(ctx, line, "vector/matrix size mismatch");
			cspv_type* rt = ctx->t_vec[bt->cols - 2];
			cspv_emit4(&ctx->body, CSpvOpVectorTimesMatrix, cspv_type_id(ctx, rt), result, a, b);
			return cspv_rvalue(rt, result);
		}
		// Matrix * scalar (either order).
		uint32_t mat = at->kind == CSPV_T_MAT ? a : b;
		cspv_type* mat_type = at->kind == CSPV_T_MAT ? at : bt;
		uint32_t scalar = at->kind == CSPV_T_MAT ? b : a;
		cspv_type* scalar_type = at->kind == CSPV_T_MAT ? bt : at;
		if (!cspv_is_scalar(scalar_type) || scalar_type->kind == CSPV_T_BOOL) cspv_errorf(ctx, line, "invalid matrix operand");
		scalar = cspv_convert(ctx, scalar, scalar_type, ctx->t_float, line);
		cspv_emit4(&ctx->body, CSpvOpMatrixTimesScalar, cspv_type_id(ctx, mat_type), result, mat, scalar);
		return cspv_rvalue(mat_type, result);
	}

	cspv_balance(ctx, line, &a, &at, &b, &bt);
	cspv_type_kind ek = cspv_elem_type(at)->kind;
	bool is_float = ek == CSPV_T_FLOAT;
	bool is_signed = ek == CSPV_T_INT;

	int opcode = 0;
	cspv_type* result_type = at;
	switch (op) {
	case '+': opcode = is_float ? CSpvOpFAdd : CSpvOpIAdd; break;
	case '-': opcode = is_float ? CSpvOpFSub : CSpvOpISub; break;
	case '*': opcode = is_float ? CSpvOpFMul : CSpvOpIMul; break;
	case '/': opcode = is_float ? CSpvOpFDiv : (is_signed ? CSpvOpSDiv : CSpvOpUDiv); break;
	case '%': opcode = is_float ? CSpvOpFMod : (is_signed ? CSpvOpSMod : CSpvOpUMod); break;
	case '&': opcode = CSpvOpBitwiseAnd; break;
	case '|': opcode = CSpvOpBitwiseOr; break;
	case '^': opcode = CSpvOpBitwiseXor; break;
	case CSPV_P_SHL: opcode = CSpvOpShiftLeftLogical; break;
	case CSPV_P_SHR: opcode = is_signed ? CSpvOpShiftRightArithmetic : CSpvOpShiftRightLogical; break;
	case '<': opcode = is_float ? CSpvOpFOrdLessThan : (is_signed ? CSpvOpSLessThan : CSpvOpULessThan); result_type = ctx->t_bool; break;
	case '>': opcode = is_float ? CSpvOpFOrdGreaterThan : (is_signed ? CSpvOpSGreaterThan : CSpvOpUGreaterThan); result_type = ctx->t_bool; break;
	case CSPV_P_LE: opcode = is_float ? CSpvOpFOrdLessThanEqual : (is_signed ? CSpvOpSLessThanEqual : CSpvOpULessThanEqual); result_type = ctx->t_bool; break;
	case CSPV_P_GE: opcode = is_float ? CSpvOpFOrdGreaterThanEqual : (is_signed ? CSpvOpSGreaterThanEqual : CSpvOpUGreaterThanEqual); result_type = ctx->t_bool; break;
	case CSPV_P_EQ: opcode = is_float ? CSpvOpFOrdEqual : CSpvOpIEqual; result_type = ctx->t_bool; break;
	case CSPV_P_NE: opcode = is_float ? CSpvOpFUnordNotEqual : CSpvOpINotEqual; result_type = ctx->t_bool; break;
	default:
		cspv_errorf(ctx, line, "unsupported binary operator");
	}

	if (result_type == ctx->t_bool && cspv_is_vector(at)) {
		cspv_errorf(ctx, line, "comparison operators require scalar operands (use lessThan()/equal() for vectors)");
	}
	if ((op == '&' || op == '|' || op == '^' || op == CSPV_P_SHL || op == CSPV_P_SHR) && is_float) {
		cspv_errorf(ctx, line, "bitwise operators require integer operands");
	}

	uint32_t result = cspv_new_id(ctx);
	cspv_emit4(&ctx->body, opcode, cspv_type_id(ctx, result_type), result, a, b);
	return cspv_rvalue(result_type, result);
}

// Map a compound-assignment punct to its base binary op ('+' for +=, etc.).
static int cspv_compound_base_op(int punct)
{
	switch (punct) {
	case CSPV_P_ADD_ASSIGN: return '+';
	case CSPV_P_SUB_ASSIGN: return '-';
	case CSPV_P_MUL_ASSIGN: return '*';
	case CSPV_P_DIV_ASSIGN: return '/';
	case CSPV_P_MOD_ASSIGN: return '%';
	case CSPV_P_AND_ASSIGN: return '&';
	case CSPV_P_OR_ASSIGN: return '|';
	case CSPV_P_XOR_ASSIGN: return '^';
	case CSPV_P_SHL_ASSIGN: return CSPV_P_SHL;
	case CSPV_P_SHR_ASSIGN: return CSPV_P_SHR;
	default: return 0;
	}
}

//--------------------------------------------------------------------------------------------------
// Swizzles.

static bool cspv_swizzle_indices(const char* s, uint8_t* out, int* count)
{
	int n = (int)strlen(s);
	if (n < 1 || n > 4) return false;
	for (int i = 0; i < n; i++) {
		int idx;
		switch (s[i]) {
		case 'x': case 'r': case 's': idx = 0; break;
		case 'y': case 'g': case 't': idx = 1; break;
		case 'z': case 'b': case 'p': idx = 2; break;
		case 'w': case 'a': case 'q': idx = 3; break;
		default: return false;
		}
		out[i] = (uint8_t)idx;
	}
	*count = n;
	return true;
}

static cspv_value cspv_gen_member(cspv_ctx* ctx, cspv_expr* e)
{
	cspv_value base = cspv_gen_expr(ctx, e->u.member.base);

	// Struct field access.
	if (base.type->kind == CSPV_T_STRUCT) {
		cspv_type* st = base.type;
		int field = -1;
		for (int i = 0; i < (int)asize(st->field_names); i++) {
			if (st->field_names[i] == e->u.member.member) { field = i; break; }
		}
		if (field < 0) cspv_errorf(ctx, e->line, "'%s' has no field '%s'", st->name, e->u.member.member);
		cspv_type* ft = st->field_types[field];
		if (base.kind == CSPV_V_PTR) {
			// Inside a buffer block, struct/struct-array fields keep their laid-out
			// pointee types; scalar/vector fields use the shared types.
			uint32_t field_laid = 0;
			if (base.layout_tid) {
				if (ft->kind == CSPV_T_STRUCT) field_laid = cspv_laid_struct_tid(ctx, ft, e->line);
				else if (ft->kind == CSPV_T_ARRAY && ft->cols == -1 && ft->elem->kind == CSPV_T_STRUCT) field_laid = cspv_laid_runtime_array_tid(ctx, ft->elem, e->line);
			}
			uint32_t ptr_tid = field_laid ? cspv_ptr_type_id_raw(ctx, field_laid, base.storage)
			                              : cspv_ptr_type_id(ctx, ft, base.storage);
			uint32_t ptr = cspv_new_id(ctx);
			uint32_t index = cspv_const_int(ctx, field);
			cspv_emit4(&ctx->body, CSpvOpAccessChain, ptr_tid, ptr, base.id, index);
			cspv_value v;
			memset(&v, 0, sizeof(v));
			v.kind = CSPV_V_PTR;
			v.type = ft;
			v.id = ptr;
			v.storage = base.storage;
			v.layout_tid = field_laid;
			return v;
		}
		uint32_t loaded = cspv_load(ctx, &base);
		uint32_t result = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, ft), result, loaded, (uint32_t)field);
		return cspv_rvalue(ft, result);
	}

	if (!cspv_is_vector(base.type)) {
		cspv_errorf(ctx, e->line, "'%s' is not a member of '%s'", e->u.member.member, cspv_type_name(base.type));
	}
	uint8_t swiz[4];
	int count = 0;
	if (!cspv_swizzle_indices(e->u.member.member, swiz, &count)) {
		cspv_errorf(ctx, e->line, "invalid swizzle '.%s'", e->u.member.member);
	}
	for (int i = 0; i < count; i++) {
		if (swiz[i] >= base.type->cols) {
			cspv_errorf(ctx, e->line, "swizzle '.%s' out of range for '%s'", e->u.member.member, cspv_type_name(base.type));
		}
	}
	cspv_type* result_type = cspv_vec_type(ctx, base.type->elem, count);

	if (base.kind == CSPV_V_PTR) {
		// Single components become component pointers (works for atomics too);
		// multi-component swizzles stay load/shuffle/store lvalues.
		if (count == 1) {
			uint32_t ptr = cspv_new_id(ctx);
			uint32_t ptr_tid = cspv_ptr_type_id(ctx, base.type->elem, base.storage);
			uint32_t index = cspv_const_int(ctx, swiz[0]);
			cspv_emit4(&ctx->body, CSpvOpAccessChain, ptr_tid, ptr, base.id, index);
			cspv_value v;
			memset(&v, 0, sizeof(v));
			v.kind = CSPV_V_PTR;
			v.type = base.type->elem;
			v.id = ptr;
			v.storage = base.storage;
			return v;
		}
		// Keep it an lvalue so it can be stored through.
		cspv_value v;
		memset(&v, 0, sizeof(v));
		v.kind = CSPV_V_SWIZZLE;
		v.type = result_type;
		v.id = base.id;
		v.storage = base.storage;
		v.base_type = base.type;
		memcpy(v.swiz, swiz, sizeof(swiz));
		v.swiz_count = count;
		return v;
	}

	// rvalue (or nested swizzle): load and extract/shuffle.
	uint32_t loaded = cspv_load(ctx, &base);
	uint32_t result = cspv_new_id(ctx);
	if (count == 1) {
		cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, result_type), result, loaded, swiz[0]);
	} else {
		uint32_t w[4 + 4];
		int n = 0;
		w[n++] = cspv_type_id(ctx, result_type);
		w[n++] = result;
		w[n++] = loaded;
		w[n++] = loaded;
		for (int i = 0; i < count; i++) w[n++] = swiz[i];
		cspv_emit(&ctx->body, CSpvOpVectorShuffle, w, n);
	}
	return cspv_rvalue(result_type, result);
}

//--------------------------------------------------------------------------------------------------
// References.

// gl_FragDepth is declared on first use, so a shader that never writes depth carries no depth
// output (and no DepthReplacing). The first use can sit inside a helper or a branch, so the
// symbol goes in the global scope where every later function sees the same output.
static cspv_symbol* cspv_declare_frag_depth(cspv_ctx* ctx)
{
	uint32_t ptr_tid = cspv_ptr_type_id(ctx, ctx->t_float, CSpvStorageOutput);
	uint32_t var = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStorageOutput);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationBuiltIn, 22); // BuiltIn FragDepth
	cspv_name_id(ctx, var, "gl_FragDepth");
	apush(ctx->interface_ids, var);
	ctx->frag_depth_var = var;

	cspv_symbol* sym = (cspv_symbol*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_symbol));
	memset(sym, 0, sizeof(*sym));
	sym->kind = CSPV_SYM_VAR;
	sym->name = g_cspv_kw.kw_gl_FragDepth;
	sym->type = ctx->t_float;
	sym->id = var;
	sym->storage = CSpvStorageOutput;
	map_set(ctx->scopes[0].syms, (uint64_t)(uintptr_t)sym->name, sym);
	return sym;
}

static cspv_value cspv_gen_ref(cspv_ctx* ctx, cspv_expr* e)
{
	cspv_symbol* sym = cspv_find_symbol(ctx, e->u.name);
	if (!sym && ctx->stage == CSPV_STAGE_FRAGMENT && e->u.name == g_cspv_kw.kw_gl_FragDepth) {
		sym = cspv_declare_frag_depth(ctx);
	}
	if (!sym) cspv_errorf(ctx, e->line, "undeclared identifier '%s'", e->u.name);

	cspv_value v;
	memset(&v, 0, sizeof(v));
	switch (sym->kind) {
	case CSPV_SYM_VAR:
		v.kind = CSPV_V_PTR;
		v.type = sym->type;
		v.id = sym->id;
		v.storage = sym->storage;
		// Named block instances point at the block's laid-out struct.
		if (sym->type->kind == CSPV_T_STRUCT &&
		    (sym->storage == CSpvStorageStorageBuffer || sym->storage == CSpvStorageUniform)) {
			v.layout_tid = cspv_type_id(ctx, sym->type);
		}
		return v;
	case CSPV_SYM_BLOCK_MEMBER: {
		uint32_t ptr = cspv_new_id(ctx);
		uint32_t ptr_tid = sym->laid_tid ? cspv_ptr_type_id_raw(ctx, sym->laid_tid, sym->storage)
		                                 : cspv_ptr_type_id(ctx, sym->type, sym->storage);
		uint32_t index = cspv_const_int(ctx, sym->member_index);
		cspv_emit4(&ctx->body, CSpvOpAccessChain, ptr_tid, ptr, sym->id, index);
		v.kind = CSPV_V_PTR;
		v.type = sym->type;
		v.id = ptr;
		v.storage = sym->storage;
		v.layout_tid = sym->laid_tid;
		return v;
	}
	case CSPV_SYM_GL_POSITION: {
		uint32_t ptr = cspv_new_id(ctx);
		uint32_t ptr_tid = cspv_ptr_type_id(ctx, ctx->t_vec[2], CSpvStorageOutput);
		uint32_t index = cspv_const_int(ctx, 0);
		cspv_emit4(&ctx->body, CSpvOpAccessChain, ptr_tid, ptr, ctx->gl_pervertex_var, index);
		v.kind = CSPV_V_PTR;
		v.type = ctx->t_vec[2]; // vec4
		v.id = ptr;
		v.storage = CSpvStorageOutput;
		return v;
	}
	default:
		cspv_errorf(ctx, e->line, "'%s' is a function", e->u.name);
	}
	return v;
}

//--------------------------------------------------------------------------------------------------
// Constructors: vecN(...), matN(...), float(x), etc.

static cspv_value cspv_gen_constructor(cspv_ctx* ctx, cspv_expr* e, cspv_type* type)
{
	int argc = (int)asize(e->u.call.args);
	if (argc == 0) cspv_errorf(ctx, e->line, "constructor '%s' requires arguments", cspv_type_name(type));

	if (cspv_is_scalar(type)) {
		// Scalar conversion: float(x), int(x), uint(x), bool(x).
		if (argc != 1) cspv_errorf(ctx, e->line, "scalar constructor takes exactly one argument");
		cspv_type* at = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[0], &at);
		if (cspv_is_vector(at)) {
			// Take the first component.
			uint32_t x = cspv_new_id(ctx);
			cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, at->elem), x, a, 0);
			a = x;
			at = at->elem;
		}
		return cspv_rvalue(type, cspv_convert(ctx, a, at, type, e->line));
	}

	if (type->kind == CSPV_T_MAT) {
		// matN(scalar): diagonal. matN(matM): the overlapping elements, the rest from the
		// identity. matN(columns or N*N scalars): column-major fill.
		int rows = type->rows;
		int cols = type->cols;
		uint32_t comps[16];
		int n = 0;
		for (int i = 0; i < argc; i++) {
			cspv_type* at = NULL;
			uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[i], &at);
			if (argc == 1 && cspv_is_scalar(at)) {
				uint32_t d = cspv_convert(ctx, a, at, ctx->t_float, e->line);
				uint32_t zero = cspv_const_float(ctx, 0.0f);
				for (int c = 0; c < cols; c++) {
					for (int r = 0; r < rows; r++) {
						comps[n++] = (c == r) ? d : zero;
					}
				}
			} else if (argc == 1 && at->kind == CSPV_T_MAT) {
				uint32_t float_tid = cspv_type_id(ctx, ctx->t_float);
				for (int c = 0; c < cols; c++) {
					for (int r = 0; r < rows; r++) {
						if (c < at->cols && r < at->rows) {
							uint32_t x = cspv_new_id(ctx);
							uint32_t w[5] = { float_tid, x, a, (uint32_t)c, (uint32_t)r };
							cspv_emit(&ctx->body, CSpvOpCompositeExtract, w, 5);
							comps[n++] = x;
						} else {
							comps[n++] = cspv_const_float(ctx, c == r ? 1.0f : 0.0f);
						}
					}
				}
			} else if (cspv_is_scalar(at)) {
				if (n >= 16) cspv_errorf(ctx, e->line, "too many components for '%s'", cspv_type_name(type));
				comps[n++] = cspv_convert(ctx, a, at, ctx->t_float, e->line);
			} else if (cspv_is_vector(at)) {
				for (int j = 0; j < at->cols; j++) {
					if (n >= 16) cspv_errorf(ctx, e->line, "too many components for '%s'", cspv_type_name(type));
					uint32_t x = cspv_new_id(ctx);
					cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, at->elem), x, a, (uint32_t)j);
					comps[n++] = cspv_convert(ctx, x, at->elem, ctx->t_float, e->line);
				}
			} else {
				cspv_errorf(ctx, e->line, "invalid constructor argument of type '%s'", cspv_type_name(at));
			}
		}
		if (n != rows * cols) {
			cspv_errorf(ctx, e->line, "'%s' constructor requires %d components, got %d", cspv_type_name(type), rows * cols, n);
		}
		// Build columns, then the matrix.
		cspv_type* col_type = ctx->t_vec[rows - 2];
		uint32_t col_tid = cspv_type_id(ctx, col_type);
		uint32_t col_ids[4];
		for (int c = 0; c < cols; c++) {
			uint32_t w[2 + 4];
			int cw = 0;
			uint32_t cid = cspv_new_id(ctx);
			w[cw++] = col_tid;
			w[cw++] = cid;
			for (int r = 0; r < rows; r++) w[cw++] = comps[c * rows + r];
			cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, cw);
			col_ids[c] = cid;
		}
		uint32_t result = cspv_new_id(ctx);
		uint32_t w[2 + 4];
		int cw = 0;
		w[cw++] = cspv_type_id(ctx, type);
		w[cw++] = result;
		for (int c = 0; c < cols; c++) w[cw++] = col_ids[c];
		cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, cw);
		return cspv_rvalue(type, result);
	}

	if (type->kind == CSPV_T_STRUCT) {
		if (argc != (int)asize(type->field_types)) {
			cspv_errorf(ctx, e->line, "'%s' constructor requires %d argument(s), got %d", type->name, (int)asize(type->field_types), argc);
		}
		uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 2 + argc);
		int n = 0;
		w[n++] = cspv_type_id(ctx, type);
		uint32_t result = cspv_new_id(ctx);
		w[n++] = result;
		for (int i = 0; i < argc; i++) {
			w[n++] = cspv_gen_rvalue_as(ctx, e->u.call.args[i], type->field_types[i]);
		}
		cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, n);
		return cspv_rvalue(type, result);
	}

	if (!cspv_is_vector(type)) {
		cspv_errorf(ctx, e->line, "unsupported constructor '%s'", cspv_type_name(type));
	}

	// Vector constructor. Flatten arguments into converted components.
	cspv_type* elem = type->elem;
	uint32_t comps[4];
	int n = 0;

	// Single scalar arg: splat.
	if (argc == 1) {
		cspv_type* at = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[0], &at);
		if (cspv_is_scalar(at)) {
			uint32_t conv = cspv_convert(ctx, a, at, elem, e->line);
			cspv_type* vt = NULL;
			uint32_t id = cspv_splat(ctx, conv, elem, type->cols, &vt);
			return cspv_rvalue(type, id);
		}
		if (cspv_is_vector(at) && at->cols >= type->cols) {
			// vecN(vecM) with M >= N: shrink (e.g. vec3(v4) or same-size element conversion).
			for (int i = 0; i < type->cols; i++) {
				uint32_t x = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, at->elem), x, a, (uint32_t)i);
				comps[n++] = cspv_convert(ctx, x, at->elem, elem, e->line);
			}
			uint32_t result = cspv_new_id(ctx);
			uint32_t w[2 + 4];
			int c = 0;
			w[c++] = cspv_type_id(ctx, type);
			w[c++] = result;
			for (int i = 0; i < n; i++) w[c++] = comps[i];
			cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, c);
			return cspv_rvalue(type, result);
		}
		cspv_errorf(ctx, e->line, "cannot construct '%s' from '%s'", cspv_type_name(type), cspv_type_name(at));
	}

	// Multiple args: flatten components in order.
	for (int i = 0; i < argc; i++) {
		cspv_type* at = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[i], &at);
		if (cspv_is_scalar(at)) {
			if (n >= 4) cspv_errorf(ctx, e->line, "too many components for '%s'", cspv_type_name(type));
			comps[n++] = cspv_convert(ctx, a, at, elem, e->line);
		} else if (cspv_is_vector(at)) {
			for (int j = 0; j < at->cols; j++) {
				if (n >= 4) cspv_errorf(ctx, e->line, "too many components for '%s'", cspv_type_name(type));
				uint32_t x = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, at->elem), x, a, (uint32_t)j);
				comps[n++] = cspv_convert(ctx, x, at->elem, elem, e->line);
			}
		} else {
			cspv_errorf(ctx, e->line, "invalid constructor argument of type '%s'", cspv_type_name(at));
		}
	}
	if (n != type->cols) {
		cspv_errorf(ctx, e->line, "'%s' constructor requires %d components, got %d", cspv_type_name(type), type->cols, n);
	}
	uint32_t result = cspv_new_id(ctx);
	uint32_t w[2 + 4];
	int c = 0;
	w[c++] = cspv_type_id(ctx, type);
	w[c++] = result;
	for (int i = 0; i < n; i++) w[c++] = comps[i];
	cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, c);
	return cspv_rvalue(type, result);
}

//--------------------------------------------------------------------------------------------------
// Intrinsics.

typedef enum cspv_intrin_kind
{
	CSPV_INTRIN_EXT,        // GLSL.std.450 genType op; float by default, int/uint via op_s/op_u.
	CSPV_INTRIN_EXT_RET_F,  // GLSL.std.450, result is scalar float (length, distance).
	CSPV_INTRIN_CORE_UNARY, // Core opcode, one operand, result = operand type (fwidth, dFdx...).
	CSPV_INTRIN_DOT,
	CSPV_INTRIN_TEXTURE,        // texture(sampler, uv)
	CSPV_INTRIN_TEXTURE_OFFSET, // textureOffset(sampler, uv, const ivec2)
	CSPV_INTRIN_TEXTURE_LOD,  // textureLod(sampler, uv, lod)
	CSPV_INTRIN_TEXTURE_GRAD, // textureGrad(sampler, uv, dPdx, dPdy)
	CSPV_INTRIN_TEXEL_FETCH,  // texelFetch(sampler, ivec2, lod)
	CSPV_INTRIN_TEXTURE_SIZE, // textureSize(sampler, lod) -> ivec2
	CSPV_INTRIN_RELATIONAL,   // lessThan & friends: (vecN, vecN) -> bvecN.
	CSPV_INTRIN_BOOL_REDUCE,  // all/any: bvecN -> bool.
	CSPV_INTRIN_BOOL_NOT,     // not(bvecN) -> bvecN.
	CSPV_INTRIN_FLOAT_TEST,   // isnan/isinf: float genType -> bool genType.
	CSPV_INTRIN_BITCAST,      // floatBitsToInt etc.: op is the target scalar kind.
	CSPV_INTRIN_PACK,         // pack/unpack fixed signatures (see cspv_pack_shape).
	CSPV_INTRIN_MATRIX,       // transpose/inverse/determinant.
	CSPV_INTRIN_BARRIER,      // barrier/memoryBarrier* family; op selects the flavor.
	CSPV_INTRIN_ATOMIC,       // atomic*; op = opcode (or op_s/op_u for min/max), shape 1 = compSwap.
	CSPV_INTRIN_IMAGE,        // imageLoad/imageStore/imageSize; op: 0 load, 1 store, 2 size.
	CSPV_INTRIN_BITS,         // Integer bit ops; op is a CSPV_BITS_* value.
} cspv_intrin_kind;

typedef enum cspv_bits_op
{
	CSPV_BITS_COUNT,   // bitCount -> genIType
	CSPV_BITS_LSB,     // findLSB -> genIType
	CSPV_BITS_MSB,     // findMSB -> genIType
	CSPV_BITS_EXTRACT, // bitfieldExtract(value, int offset, int bits)
	CSPV_BITS_INSERT,  // bitfieldInsert(base, insert, int offset, int bits)
	CSPV_BITS_REVERSE, // bitfieldReverse
} cspv_bits_op;

typedef enum cspv_pack_shape
{
	CSPV_PACK_V4_TO_U,
	CSPV_PACK_V2_TO_U,
	CSPV_PACK_U_TO_V4,
	CSPV_PACK_U_TO_V2,
} cspv_pack_shape;

typedef struct cspv_intrin
{
	cspv_intrin_kind kind;
	int op;    // Ext inst number, core opcode, or kind-specific payload.
	int op_s;  // CSPV_INTRIN_EXT/RELATIONAL: signed-int variant (0 = float only).
	int op_u;  // CSPV_INTRIN_EXT/RELATIONAL: unsigned variant.
	int nargs; // -1: 1 or 2 args (atan).
	int shape; // CSPV_INTRIN_PACK: cspv_pack_shape.
} cspv_intrin;

static CK_MAP(cspv_intrin) g_cspv_intrins;

static void cspv_add_intrin_full(const char* name, cspv_intrin_kind kind, int op, int op_s, int op_u, int nargs, int shape)
{
	cspv_intrin in;
	in.kind = kind;
	in.op = op;
	in.op_s = op_s;
	in.op_u = op_u;
	in.nargs = nargs;
	in.shape = shape;
	map_set(g_cspv_intrins, (uint64_t)(uintptr_t)sintern(name), in);
}

static void cspv_add_intrin(const char* name, cspv_intrin_kind kind, int op, int nargs)
{
	cspv_add_intrin_full(name, kind, op, 0, 0, nargs, 0);
}

static void cspv_init_intrins(void)
{
	if (g_cspv_intrins) return;
	cspv_add_intrin("radians", CSPV_INTRIN_EXT, 11, 1);
	cspv_add_intrin("degrees", CSPV_INTRIN_EXT, 12, 1);
	cspv_add_intrin("sin", CSPV_INTRIN_EXT, GLSLstd450Sin, 1);
	cspv_add_intrin("cos", CSPV_INTRIN_EXT, GLSLstd450Cos, 1);
	cspv_add_intrin("tan", CSPV_INTRIN_EXT, GLSLstd450Tan, 1);
	cspv_add_intrin("asin", CSPV_INTRIN_EXT, GLSLstd450Asin, 1);
	cspv_add_intrin("acos", CSPV_INTRIN_EXT, GLSLstd450Acos, 1);
	cspv_add_intrin("atan", CSPV_INTRIN_EXT, GLSLstd450Atan, -1); // atan(y_over_x) or atan(y, x).
	cspv_add_intrin("pow", CSPV_INTRIN_EXT, GLSLstd450Pow, 2);
	cspv_add_intrin("exp", CSPV_INTRIN_EXT, GLSLstd450Exp, 1);
	cspv_add_intrin("log", CSPV_INTRIN_EXT, GLSLstd450Log, 1);
	cspv_add_intrin("exp2", CSPV_INTRIN_EXT, GLSLstd450Exp2, 1);
	cspv_add_intrin("log2", CSPV_INTRIN_EXT, GLSLstd450Log2, 1);
	cspv_add_intrin("sqrt", CSPV_INTRIN_EXT, GLSLstd450Sqrt, 1);
	cspv_add_intrin("inversesqrt", CSPV_INTRIN_EXT, GLSLstd450InverseSqrt, 1);
	cspv_add_intrin_full("abs", CSPV_INTRIN_EXT, GLSLstd450FAbs, GLSLstd450SAbs, GLSLstd450SAbs, 1, 0);
	cspv_add_intrin_full("sign", CSPV_INTRIN_EXT, GLSLstd450FSign, GLSLstd450SSign, GLSLstd450SSign, 1, 0);
	cspv_add_intrin("floor", CSPV_INTRIN_EXT, GLSLstd450Floor, 1);
	cspv_add_intrin("ceil", CSPV_INTRIN_EXT, GLSLstd450Ceil, 1);
	cspv_add_intrin("fract", CSPV_INTRIN_EXT, GLSLstd450Fract, 1);
	cspv_add_intrin("round", CSPV_INTRIN_EXT, GLSLstd450Round, 1);
	cspv_add_intrin("trunc", CSPV_INTRIN_EXT, GLSLstd450Trunc, 1);
	cspv_add_intrin_full("min", CSPV_INTRIN_EXT, GLSLstd450FMin, GLSLstd450SMin, GLSLstd450UMin, 2, 0);
	cspv_add_intrin_full("max", CSPV_INTRIN_EXT, GLSLstd450FMax, GLSLstd450SMax, GLSLstd450UMax, 2, 0);
	cspv_add_intrin_full("clamp", CSPV_INTRIN_EXT, GLSLstd450FClamp, GLSLstd450SClamp, GLSLstd450UClamp, 3, 0);
	cspv_add_intrin("mix", CSPV_INTRIN_EXT, GLSLstd450FMix, 3);
	cspv_add_intrin("step", CSPV_INTRIN_EXT, GLSLstd450Step, 2);
	cspv_add_intrin("smoothstep", CSPV_INTRIN_EXT, GLSLstd450SmoothStep, 3);
	cspv_add_intrin("mod", CSPV_INTRIN_EXT, -1, 2); // Handled specially: core OpFMod.
	cspv_add_intrin("normalize", CSPV_INTRIN_EXT, GLSLstd450Normalize, 1);
	cspv_add_intrin("cross", CSPV_INTRIN_EXT, GLSLstd450Cross, 2);
	cspv_add_intrin("reflect", CSPV_INTRIN_EXT, GLSLstd450Reflect, 2);
	cspv_add_intrin("refract", CSPV_INTRIN_EXT, GLSLstd450Refract, 3);
	cspv_add_intrin("length", CSPV_INTRIN_EXT_RET_F, GLSLstd450Length, 1);
	cspv_add_intrin("distance", CSPV_INTRIN_EXT_RET_F, GLSLstd450Distance, 2);
	cspv_add_intrin("dot", CSPV_INTRIN_DOT, CSpvOpDot, 2);
	cspv_add_intrin("dFdx", CSPV_INTRIN_CORE_UNARY, CSpvOpDPdx, 1);
	cspv_add_intrin("dFdy", CSPV_INTRIN_CORE_UNARY, CSpvOpDPdy, 1);
	cspv_add_intrin("fwidth", CSPV_INTRIN_CORE_UNARY, CSpvOpFwidth, 1);
	cspv_add_intrin("texture", CSPV_INTRIN_TEXTURE, 0, 2);
	cspv_add_intrin("textureOffset", CSPV_INTRIN_TEXTURE_OFFSET, 0, 3);
	cspv_add_intrin("textureLod", CSPV_INTRIN_TEXTURE_LOD, 0, 3);
	cspv_add_intrin("textureGrad", CSPV_INTRIN_TEXTURE_GRAD, 0, 4);
	cspv_add_intrin("texelFetch", CSPV_INTRIN_TEXEL_FETCH, 0, 3);
	cspv_add_intrin("textureSize", CSPV_INTRIN_TEXTURE_SIZE, 0, 2);
	cspv_add_intrin_full("lessThan", CSPV_INTRIN_RELATIONAL, CSpvOpFOrdLessThan, CSpvOpSLessThan, CSpvOpULessThan, 2, 0);
	cspv_add_intrin_full("lessThanEqual", CSPV_INTRIN_RELATIONAL, CSpvOpFOrdLessThanEqual, CSpvOpSLessThanEqual, CSpvOpULessThanEqual, 2, 0);
	cspv_add_intrin_full("greaterThan", CSPV_INTRIN_RELATIONAL, CSpvOpFOrdGreaterThan, CSpvOpSGreaterThan, CSpvOpUGreaterThan, 2, 0);
	cspv_add_intrin_full("greaterThanEqual", CSPV_INTRIN_RELATIONAL, CSpvOpFOrdGreaterThanEqual, CSpvOpSGreaterThanEqual, CSpvOpUGreaterThanEqual, 2, 0);
	cspv_add_intrin_full("equal", CSPV_INTRIN_RELATIONAL, CSpvOpFOrdEqual, CSpvOpIEqual, CSpvOpIEqual, 2, 0);
	cspv_add_intrin_full("notEqual", CSPV_INTRIN_RELATIONAL, CSpvOpFUnordNotEqual, CSpvOpINotEqual, CSpvOpINotEqual, 2, 0);
	cspv_add_intrin("all", CSPV_INTRIN_BOOL_REDUCE, CSpvOpAll, 1);
	cspv_add_intrin("any", CSPV_INTRIN_BOOL_REDUCE, CSpvOpAny, 1);
	cspv_add_intrin("not", CSPV_INTRIN_BOOL_NOT, CSpvOpLogicalNot, 1);
	cspv_add_intrin("isnan", CSPV_INTRIN_FLOAT_TEST, 156, 1); // OpIsNan
	cspv_add_intrin("isinf", CSPV_INTRIN_FLOAT_TEST, 157, 1); // OpIsInf
	cspv_add_intrin("floatBitsToInt", CSPV_INTRIN_BITCAST, CSPV_T_INT, 1);
	cspv_add_intrin("floatBitsToUint", CSPV_INTRIN_BITCAST, CSPV_T_UINT, 1);
	cspv_add_intrin("intBitsToFloat", CSPV_INTRIN_BITCAST, CSPV_T_FLOAT, 1);
	cspv_add_intrin("uintBitsToFloat", CSPV_INTRIN_BITCAST, CSPV_T_FLOAT, 1);
	cspv_add_intrin_full("packUnorm4x8", CSPV_INTRIN_PACK, 55, 0, 0, 1, CSPV_PACK_V4_TO_U);
	cspv_add_intrin_full("packSnorm4x8", CSPV_INTRIN_PACK, 54, 0, 0, 1, CSPV_PACK_V4_TO_U);
	cspv_add_intrin_full("packUnorm2x16", CSPV_INTRIN_PACK, 57, 0, 0, 1, CSPV_PACK_V2_TO_U);
	cspv_add_intrin_full("packSnorm2x16", CSPV_INTRIN_PACK, 56, 0, 0, 1, CSPV_PACK_V2_TO_U);
	cspv_add_intrin_full("packHalf2x16", CSPV_INTRIN_PACK, 58, 0, 0, 1, CSPV_PACK_V2_TO_U);
	cspv_add_intrin_full("unpackUnorm4x8", CSPV_INTRIN_PACK, 64, 0, 0, 1, CSPV_PACK_U_TO_V4);
	cspv_add_intrin_full("unpackSnorm4x8", CSPV_INTRIN_PACK, 63, 0, 0, 1, CSPV_PACK_U_TO_V4);
	cspv_add_intrin_full("unpackUnorm2x16", CSPV_INTRIN_PACK, 61, 0, 0, 1, CSPV_PACK_U_TO_V2);
	cspv_add_intrin_full("unpackSnorm2x16", CSPV_INTRIN_PACK, 60, 0, 0, 1, CSPV_PACK_U_TO_V2);
	cspv_add_intrin_full("unpackHalf2x16", CSPV_INTRIN_PACK, 62, 0, 0, 1, CSPV_PACK_U_TO_V2);
	cspv_add_intrin_full("transpose", CSPV_INTRIN_MATRIX, -1, 0, 0, 1, 0);
	cspv_add_intrin_full("inverse", CSPV_INTRIN_MATRIX, GLSLstd450MatrixInverse, 0, 0, 1, 0);
	cspv_add_intrin_full("determinant", CSPV_INTRIN_MATRIX, GLSLstd450Determinant, 0, 0, 1, 0);
	cspv_add_intrin("barrier", CSPV_INTRIN_BARRIER, 0, 0);
	cspv_add_intrin("memoryBarrier", CSPV_INTRIN_BARRIER, 1, 0);
	cspv_add_intrin("memoryBarrierShared", CSPV_INTRIN_BARRIER, 2, 0);
	cspv_add_intrin("memoryBarrierBuffer", CSPV_INTRIN_BARRIER, 3, 0);
	cspv_add_intrin("groupMemoryBarrier", CSPV_INTRIN_BARRIER, 4, 0);
	cspv_add_intrin("atomicAdd", CSPV_INTRIN_ATOMIC, CSpvOpAtomicIAdd, 2);
	cspv_add_intrin_full("atomicMin", CSPV_INTRIN_ATOMIC, 0, CSpvOpAtomicSMin, CSpvOpAtomicUMin, 2, 0);
	cspv_add_intrin_full("atomicMax", CSPV_INTRIN_ATOMIC, 0, CSpvOpAtomicSMax, CSpvOpAtomicUMax, 2, 0);
	cspv_add_intrin("atomicAnd", CSPV_INTRIN_ATOMIC, CSpvOpAtomicAnd, 2);
	cspv_add_intrin("atomicOr", CSPV_INTRIN_ATOMIC, CSpvOpAtomicOr, 2);
	cspv_add_intrin("atomicXor", CSPV_INTRIN_ATOMIC, CSpvOpAtomicXor, 2);
	cspv_add_intrin("atomicExchange", CSPV_INTRIN_ATOMIC, CSpvOpAtomicExchange, 2);
	cspv_add_intrin_full("atomicCompSwap", CSPV_INTRIN_ATOMIC, CSpvOpAtomicCompareExchange, 0, 0, 3, 1);
	cspv_add_intrin("imageLoad", CSPV_INTRIN_IMAGE, 0, 2);
	cspv_add_intrin("imageStore", CSPV_INTRIN_IMAGE, 1, 3);
	cspv_add_intrin("imageSize", CSPV_INTRIN_IMAGE, 2, 1);
	cspv_add_intrin("bitCount", CSPV_INTRIN_BITS, CSPV_BITS_COUNT, 1);
	cspv_add_intrin("findLSB", CSPV_INTRIN_BITS, CSPV_BITS_LSB, 1);
	cspv_add_intrin("findMSB", CSPV_INTRIN_BITS, CSPV_BITS_MSB, 1);
	cspv_add_intrin("bitfieldExtract", CSPV_INTRIN_BITS, CSPV_BITS_EXTRACT, 3);
	cspv_add_intrin("bitfieldInsert", CSPV_INTRIN_BITS, CSPV_BITS_INSERT, 4);
	cspv_add_intrin("bitfieldReverse", CSPV_INTRIN_BITS, CSPV_BITS_REVERSE, 1);
}

static uint32_t cspv_const_expr(cspv_ctx* ctx, cspv_expr* e, cspv_type* want);
static void cspv_begin_block(cspv_ctx* ctx, uint32_t label_id);
static void cspv_branch(cspv_ctx* ctx, uint32_t target);

// Emit a single ExtInst.
static uint32_t cspv_ext_inst(cspv_ctx* ctx, cspv_type* result_type, int inst, const uint32_t* args, int nargs)
{
	uint32_t result = cspv_new_id(ctx);
	uint32_t w[4 + 3];
	int n = 0;
	w[n++] = cspv_type_id(ctx, result_type);
	w[n++] = result;
	w[n++] = ctx->glsl_ext_id;
	w[n++] = (uint32_t)inst;
	for (int i = 0; i < nargs; i++) w[n++] = args[i];
	cspv_emit(&ctx->body, CSpvOpExtInst, w, n);
	return result;
}

static cspv_value cspv_gen_intrin(cspv_ctx* ctx, cspv_expr* e, cspv_intrin* in)
{
	int argc = (int)asize(e->u.call.args);
	if (in->nargs >= 0 && argc != in->nargs) {
		cspv_errorf(ctx, e->line, "'%s' expects %d argument(s), got %d", e->u.call.name, in->nargs, argc);
	}
	if (in->nargs == -1 && argc != 1 && argc != 2) {
		cspv_errorf(ctx, e->line, "'%s' expects 1 or 2 arguments, got %d", e->u.call.name, argc);
	}

	// Sampler-based intrinsics.
	if (in->kind == CSPV_INTRIN_TEXTURE || in->kind == CSPV_INTRIN_TEXTURE_OFFSET ||
	    in->kind == CSPV_INTRIN_TEXTURE_LOD || in->kind == CSPV_INTRIN_TEXTURE_GRAD ||
	    in->kind == CSPV_INTRIN_TEXEL_FETCH || in->kind == CSPV_INTRIN_TEXTURE_SIZE) {
		cspv_type* st = NULL;
		uint32_t sampler = cspv_gen_rvalue(ctx, e->u.call.args[0], &st);
		if (st->kind != CSPV_T_SAMPLER2D) cspv_errorf(ctx, e->line, "'%s' requires a sampler type", e->u.call.name);
		int sdim = st->cols;
		bool shadow = sdim == CSPV_SDIM_2D_SHADOW || sdim == CSPV_SDIM_CUBE_SHADOW ||
		              sdim == CSPV_SDIM_2D_ARRAY_SHADOW;
		// texelFetch/textureOffset cover the dims GLSL defines them for (textureSize
		// works on every dim); the sampled-image ops below handle every dim.
		if (in->kind == CSPV_INTRIN_TEXEL_FETCH &&
		    sdim != CSPV_SDIM_2D && sdim != CSPV_SDIM_2D_ARRAY && sdim != CSPV_SDIM_3D) {
			cspv_errorf(ctx, e->line, "texelFetch requires a sampler2D, sampler2DArray, or sampler3D (GLSL defines no texelFetch for %s)", cspv_type_name(st));
		}
		if (in->kind == CSPV_INTRIN_TEXTURE_OFFSET && sdim != CSPV_SDIM_2D && sdim != CSPV_SDIM_2D_ARRAY) {
			cspv_errorf(ctx, e->line, "textureOffset requires a sampler2D or sampler2DArray");
		}
		bool uint_sampler = st->elem && st->elem->kind == CSPV_T_UINT;
		cspv_type* vec4_t = uint_sampler ? ctx->t_uvec[2] : ctx->t_vec[2];
		// Coordinate: vec2 for 2D, vec3 for cube/3D/array, vec3 for 2D shadow (xy + z
		// reference), and vec4 for cube shadow (xyz direction + w reference) and 2D array
		// shadow (xy + z layer + w reference); shadow references split below for SPIR-V's
		// separate Dref operand.
		cspv_type* coord_t = sdim == CSPV_SDIM_2D ? ctx->t_vec[0] :
		                     (sdim == CSPV_SDIM_CUBE_SHADOW || sdim == CSPV_SDIM_2D_ARRAY_SHADOW) ? ctx->t_vec[2] : ctx->t_vec[1];

		if (in->kind == CSPV_INTRIN_TEXTURE) {
			uint32_t coord = cspv_gen_rvalue_as(ctx, e->u.call.args[1], coord_t);
			uint32_t result = cspv_new_id(ctx);
			if (shadow) {
				// texture(sampler2DShadow, vec3(uv, ref)) / texture(samplerCubeShadow,
				// vec4(dir, ref)) / texture(sampler2DArrayShadow, vec4(uv, layer, ref))
				// yield a float visibility factor. Split the reference off the trailing
				// coordinate component.
				bool wide = sdim == CSPV_SDIM_CUBE_SHADOW || sdim == CSPV_SDIM_2D_ARRAY_SHADOW;
				uint32_t xy = cspv_new_id(ctx);
				uint32_t sw[8] = { cspv_type_id(ctx, wide ? ctx->t_vec[1] : ctx->t_vec[0]), xy, coord, coord, 0, 1, 2 };
				cspv_emit(&ctx->body, CSpvOpVectorShuffle, sw, wide ? 7 : 6);
				uint32_t dref = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, ctx->t_float), dref, coord, wide ? 3u : 2u);
				if (ctx->stage == CSPV_STAGE_FRAGMENT) {
					uint32_t w[5] = { cspv_type_id(ctx, ctx->t_float), result, sampler, xy, dref };
					cspv_emit(&ctx->body, CSpvOpImageSampleDrefImplicitLod, w, 5);
				} else {
					uint32_t lod = cspv_const_float(ctx, 0.0f);
					uint32_t w[7] = { cspv_type_id(ctx, ctx->t_float), result, sampler, xy, dref, 0x2 /* Lod */, lod };
					cspv_emit(&ctx->body, CSpvOpImageSampleDrefExplicitLod, w, 7);
				}
				return cspv_rvalue(ctx->t_float, result);
			}
			if (ctx->stage == CSPV_STAGE_FRAGMENT) {
				cspv_emit4(&ctx->body, CSpvOpImageSampleImplicitLod, cspv_type_id(ctx, vec4_t), result, sampler, coord);
			} else {
				// Outside fragment shaders an explicit LOD is required.
				uint32_t lod = cspv_const_float(ctx, 0.0f);
				uint32_t w[6] = { cspv_type_id(ctx, vec4_t), result, sampler, coord, 0x2 /* Lod */, lod };
				cspv_emit(&ctx->body, CSpvOpImageSampleExplicitLod, w, 6);
			}
			return cspv_rvalue(vec4_t, result);
		}

		if (in->kind == CSPV_INTRIN_TEXTURE_OFFSET) {
			// The offset must be a constant expression (SPIR-V ConstOffset operand). It
			// stays ivec2 for array textures too: ConstOffset excludes the layer component.
			uint32_t coord = cspv_gen_rvalue_as(ctx, e->u.call.args[1], coord_t);
			uint32_t offset = cspv_const_expr(ctx, e->u.call.args[2], ctx->t_ivec[0]);
			uint32_t result = cspv_new_id(ctx);
			if (ctx->stage == CSPV_STAGE_FRAGMENT) {
				uint32_t w[6] = { cspv_type_id(ctx, vec4_t), result, sampler, coord, 0x8 /* ConstOffset */, offset };
				cspv_emit(&ctx->body, CSpvOpImageSampleImplicitLod, w, 6);
			} else {
				uint32_t lod = cspv_const_float(ctx, 0.0f);
				uint32_t w[8] = { cspv_type_id(ctx, vec4_t), result, sampler, coord, 0x2 | 0x8 /* Lod|ConstOffset */, lod, offset };
				cspv_emit(&ctx->body, CSpvOpImageSampleExplicitLod, w, 7);
			}
			return cspv_rvalue(vec4_t, result);
		}

		if (in->kind == CSPV_INTRIN_TEXTURE_LOD) {
			if (sdim == CSPV_SDIM_CUBE_SHADOW || sdim == CSPV_SDIM_2D_ARRAY_SHADOW) {
				cspv_errorf(ctx, e->line, "textureLod is not supported with %s (GLSL has no such overload)", cspv_type_name(st));
			}
			uint32_t coord = cspv_gen_rvalue_as(ctx, e->u.call.args[1], coord_t);
			uint32_t lod = cspv_gen_rvalue_as(ctx, e->u.call.args[2], ctx->t_float);
			uint32_t result = cspv_new_id(ctx);
			if (shadow) {
				uint32_t xy = cspv_new_id(ctx);
				uint32_t sw[7] = { cspv_type_id(ctx, ctx->t_vec[0]), xy, coord, coord, 0, 1 };
				cspv_emit(&ctx->body, CSpvOpVectorShuffle, sw, 6);
				uint32_t dref = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, ctx->t_float), dref, coord, 2);
				uint32_t w[7] = { cspv_type_id(ctx, ctx->t_float), result, sampler, xy, dref, 0x2 /* Lod */, lod };
				cspv_emit(&ctx->body, CSpvOpImageSampleDrefExplicitLod, w, 7);
				return cspv_rvalue(ctx->t_float, result);
			}
			uint32_t w[6] = { cspv_type_id(ctx, vec4_t), result, sampler, coord, 0x2 /* Lod */, lod };
			cspv_emit(&ctx->body, CSpvOpImageSampleExplicitLod, w, 6);
			return cspv_rvalue(vec4_t, result);
		}

		if (in->kind == CSPV_INTRIN_TEXTURE_GRAD) {
			// textureGrad(sampler, P, dPdx, dPdy): sampling with caller-supplied screen-space
			// gradients. The hardware derives the mip level and the anisotropic footprint
			// from them instead of from implicit derivatives, which makes it the way to
			// sample through a uv the shader has warped (pixel-art snapping, atlas wrapping)
			// without breaking mip selection, and legal in every stage. Gradients span the
			// sampled dims: vec3 for cube/3D, vec2 otherwise (an array layer takes no
			// derivative). The wide shadow dims are rejected like textureLod: comparison
			// fetches are level-zero on every backend.
			if (sdim == CSPV_SDIM_CUBE_SHADOW || sdim == CSPV_SDIM_2D_ARRAY_SHADOW) {
				cspv_errorf(ctx, e->line, "textureGrad is not supported with %s (comparison fetches are level-zero on every backend; use texture())", cspv_type_name(st));
			}
			cspv_type* grad_t = (sdim == CSPV_SDIM_CUBE || sdim == CSPV_SDIM_3D) ? ctx->t_vec[1] : ctx->t_vec[0];
			uint32_t coord = cspv_gen_rvalue_as(ctx, e->u.call.args[1], coord_t);
			uint32_t dx = cspv_gen_rvalue_as(ctx, e->u.call.args[2], grad_t);
			uint32_t dy = cspv_gen_rvalue_as(ctx, e->u.call.args[3], grad_t);
			uint32_t result = cspv_new_id(ctx);
			if (shadow) {
				uint32_t xy = cspv_new_id(ctx);
				uint32_t sw[7] = { cspv_type_id(ctx, ctx->t_vec[0]), xy, coord, coord, 0, 1 };
				cspv_emit(&ctx->body, CSpvOpVectorShuffle, sw, 6);
				uint32_t dref = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpCompositeExtract, cspv_type_id(ctx, ctx->t_float), dref, coord, 2);
				uint32_t w[8] = { cspv_type_id(ctx, ctx->t_float), result, sampler, xy, dref, 0x4 /* Grad */, dx, dy };
				cspv_emit(&ctx->body, CSpvOpImageSampleDrefExplicitLod, w, 8);
				return cspv_rvalue(ctx->t_float, result);
			}
			uint32_t w[7] = { cspv_type_id(ctx, vec4_t), result, sampler, coord, 0x4 /* Grad */, dx, dy };
			cspv_emit(&ctx->body, CSpvOpImageSampleExplicitLod, w, 7);
			return cspv_rvalue(vec4_t, result);
		}

		// texelFetch/textureSize operate on the image, not the sampled image. The
		// OpImage result type is the sampler's OpTypeImage, recorded per sampler
		// type when cspv_type_id emitted it (loading the sampler emitted it).
		cspv_type_id(ctx, st); // Ensures the image tid exists in the map below.
		uint32_t img_tid = *map_get_ptr(ctx->sampler_image_tids, (uint64_t)(uintptr_t)st);
		uint32_t image = cspv_new_id(ctx);
		cspv_emit3(&ctx->body, CSpvOpImage, img_tid, image, sampler);

		// Array and 3D dims carry three integer coordinate/size components.
		bool three = sdim == CSPV_SDIM_2D_ARRAY || sdim == CSPV_SDIM_3D || sdim == CSPV_SDIM_2D_ARRAY_SHADOW;

		if (in->kind == CSPV_INTRIN_TEXEL_FETCH) {
			uint32_t coord = cspv_gen_rvalue_as(ctx, e->u.call.args[1], three ? ctx->t_ivec[1] : ctx->t_ivec[0]);
			uint32_t lod = cspv_gen_rvalue_as(ctx, e->u.call.args[2], ctx->t_int);
			uint32_t result = cspv_new_id(ctx);
			uint32_t w[6] = { cspv_type_id(ctx, vec4_t), result, image, coord, 0x2 /* Lod */, lod };
			cspv_emit(&ctx->body, CSpvOpImageFetch, w, 6);
			return cspv_rvalue(vec4_t, result);
		}

		// textureSize: ivec2 for 2D/cube dims (a cube face's extent), ivec3 for
		// array (width, height, layers) and 3D (width, height, depth).
		ctx->needs_image_query = true;
		cspv_type* size_t_ = three ? ctx->t_ivec[1] : ctx->t_ivec[0];
		uint32_t lod = cspv_gen_rvalue_as(ctx, e->u.call.args[1], ctx->t_int);
		uint32_t result = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, CSpvOpImageQuerySizeLod, cspv_type_id(ctx, size_t_), result, image, lod);
		return cspv_rvalue(size_t_, result);
	}

	if (in->kind == CSPV_INTRIN_BARRIER) {
		if (ctx->stage != CSPV_STAGE_COMPUTE) cspv_errorf(ctx, e->line, "'%s' requires a compute shader", e->u.call.name);
		// Scope Workgroup = 2, Device = 1. Semantics: AcquireRelease | memory class.
		uint32_t wg = cspv_const_uint(ctx, 2);
		uint32_t dev = cspv_const_uint(ctx, 1);
		switch (in->op) {
		case 0: cspv_emit3(&ctx->body, CSpvOpControlBarrier, wg, wg, cspv_const_uint(ctx, 0x108)); break; // barrier()
		case 1: cspv_emit2(&ctx->body, CSpvOpMemoryBarrier, dev, cspv_const_uint(ctx, 0x948)); break;     // memoryBarrier()
		case 2: cspv_emit2(&ctx->body, CSpvOpMemoryBarrier, dev, cspv_const_uint(ctx, 0x108)); break;     // memoryBarrierShared()
		case 3: cspv_emit2(&ctx->body, CSpvOpMemoryBarrier, dev, cspv_const_uint(ctx, 0x48)); break;      // memoryBarrierBuffer()
		case 4: cspv_emit2(&ctx->body, CSpvOpMemoryBarrier, wg, cspv_const_uint(ctx, 0x948)); break;      // groupMemoryBarrier()
		}
		return cspv_rvalue(ctx->t_void, 0);
	}

	if (in->kind == CSPV_INTRIN_ATOMIC) {
		cspv_value mem = cspv_gen_expr(ctx, e->u.call.args[0]);
		if (mem.kind != CSPV_V_PTR || (mem.type != ctx->t_int && mem.type != ctx->t_uint)) {
			cspv_errorf(ctx, e->line, "'%s' requires an int or uint buffer/shared variable", e->u.call.name);
		}
		bool is_uint = mem.type == ctx->t_uint;
		int opcode = in->op ? in->op : (is_uint ? in->op_u : in->op_s);
		uint32_t scope = cspv_const_uint(ctx, 1);     // Device
		uint32_t semantics = cspv_const_uint(ctx, 0); // Relaxed
		uint32_t result = cspv_new_id(ctx);
		uint32_t tid = cspv_type_id(ctx, mem.type);
		if (in->shape == 1) {
			// atomicCompSwap(mem, compare, value)
			uint32_t cmp = cspv_gen_rvalue_as(ctx, e->u.call.args[1], mem.type);
			uint32_t val = cspv_gen_rvalue_as(ctx, e->u.call.args[2], mem.type);
			uint32_t w[8] = { tid, result, mem.id, scope, semantics, semantics, val, cmp };
			cspv_emit(&ctx->body, opcode, w, 8);
		} else {
			uint32_t val = cspv_gen_rvalue_as(ctx, e->u.call.args[1], mem.type);
			uint32_t w[6] = { tid, result, mem.id, scope, semantics, val };
			cspv_emit(&ctx->body, opcode, w, 6);
		}
		return cspv_rvalue(mem.type, result);
	}

	if (in->kind == CSPV_INTRIN_IMAGE) {
		cspv_type* it = NULL;
		uint32_t img = cspv_gen_rvalue(ctx, e->u.call.args[0], &it);
		if (it->kind != CSPV_T_IMAGE2D) cspv_errorf(ctx, e->line, "'%s' requires an image2D or image3D", e->u.call.name);
		if (in->op != 2 && e->u.call.args[0]->kind == CSPV_E_REF) {
			for (int i = 0; i < (int)asize(ctx->decls); i++) {
				cspv_decl* d = ctx->decls + i;
				if (d->kind != CSPV_D_OPAQUE || d->name != e->u.call.args[0]->u.name) continue;
				if (in->op == 0 && d->writeonly) cspv_errorf(ctx, e->line, "'imageLoad' of writeonly image '%s'", d->name);
				if (in->op == 1 && d->readonly) cspv_errorf(ctx, e->line, "'imageStore' to readonly image '%s'", d->name);
				if (in->op == 0) d->loaded = true;
			}
		}
		bool is_uint = it->cols == 32 || it->cols == 33;
		cspv_type* texel_type = is_uint ? ctx->t_uvec[2] : ctx->t_vec[2];
		// Coordinates and sizes: ivec2 for image2D, ivec3 for image3D.
		cspv_type* coord_t = it->rows == CSPV_IDIM_3D ? ctx->t_ivec[1] : ctx->t_ivec[0];
		// A readonly image is a sampled image (see cspv_type_id): sized and
		// fetched at its one level of detail.
		if (in->op == 2) { // imageSize
			ctx->needs_image_query = true;
			uint32_t result = cspv_new_id(ctx);
			if (it->readonly) {
				uint32_t lod = cspv_const_scalar(ctx, ctx->t_int, 0);
				cspv_emit4(&ctx->body, CSpvOpImageQuerySizeLod, cspv_type_id(ctx, coord_t), result, img, lod);
			} else {
				cspv_emit3(&ctx->body, CSpvOpImageQuerySize, cspv_type_id(ctx, coord_t), result, img);
			}
			return cspv_rvalue(coord_t, result);
		}
		uint32_t coord = cspv_gen_rvalue_as(ctx, e->u.call.args[1], coord_t);
		if (in->op == 0) { // imageLoad
			uint32_t result = cspv_new_id(ctx);
			if (it->readonly) {
				uint32_t lod = cspv_const_scalar(ctx, ctx->t_int, 0);
				uint32_t w[6] = { cspv_type_id(ctx, texel_type), result, img, coord, 0x2 /* Lod */, lod };
				cspv_emit(&ctx->body, CSpvOpImageFetch, w, 6);
			} else {
				cspv_emit4(&ctx->body, CSpvOpImageRead, cspv_type_id(ctx, texel_type), result, img, coord);
			}
			return cspv_rvalue(texel_type, result);
		}
		uint32_t texel = cspv_gen_rvalue_as(ctx, e->u.call.args[2], texel_type); // imageStore
		cspv_emit3(&ctx->body, CSpvOpImageWrite, img, coord, texel);
		return cspv_rvalue(ctx->t_void, 0);
	}

	if (in->kind == CSPV_INTRIN_BITS) {
		cspv_type* vt = NULL;
		uint32_t v = cspv_gen_rvalue(ctx, e->u.call.args[0], &vt);
		cspv_type_kind vk = cspv_elem_type(vt)->kind;
		if (vt->kind == CSPV_T_MAT || (vk != CSPV_T_INT && vk != CSPV_T_UINT)) {
			cspv_errorf(ctx, e->line, "'%s' requires an int or uint argument", e->u.call.name);
		}
		uint32_t vtid = cspv_type_id(ctx, vt);
		uint32_t result = 0;
		if (in->op == CSPV_BITS_COUNT) {
			result = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpBitCount, vtid, result, v);
		} else if (in->op == CSPV_BITS_LSB) {
			result = cspv_ext_inst(ctx, vt, GLSLstd450FindILsb, &v, 1);
		} else if (in->op == CSPV_BITS_MSB) {
			result = cspv_ext_inst(ctx, vt, vk == CSPV_T_INT ? GLSLstd450FindSMsb : GLSLstd450FindUMsb, &v, 1);
		} else if (in->op == CSPV_BITS_REVERSE) {
			result = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpBitReverse, vtid, result, v);
			return cspv_rvalue(vt, result);
		} else {
			ctx->uses_bitfield_ops = true;
			uint32_t insert = 0;
			if (in->op == CSPV_BITS_INSERT) insert = cspv_gen_rvalue_as(ctx, e->u.call.args[1], vt);
			int first = in->op == CSPV_BITS_INSERT ? 2 : 1;
			uint32_t offset = cspv_gen_rvalue_as(ctx, e->u.call.args[first], ctx->t_int);
			uint32_t count = cspv_gen_rvalue_as(ctx, e->u.call.args[first + 1], ctx->t_int);
			result = cspv_new_id(ctx);
			if (in->op == CSPV_BITS_INSERT) {
				uint32_t w[6] = { vtid, result, v, insert, offset, count };
				cspv_emit(&ctx->body, CSpvOpBitFieldInsert, w, 6);
			} else {
				cspv_emit5(&ctx->body, vk == CSPV_T_INT ? CSpvOpBitFieldSExtract : CSpvOpBitFieldUExtract, vtid, result, v, offset, count);
			}
			return cspv_rvalue(vt, result);
		}
		// The counts and bit positions are int whatever the operand's signedness; computed
		// in the operand's own type, a uint result reinterprets (findLSB/findMSB's "none" is
		// all ones, -1).
		cspv_type* it = cspv_vec_type(ctx, ctx->t_int, cspv_num_components(vt));
		if (vk == CSPV_T_UINT) {
			uint32_t cast = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpBitcast, cspv_type_id(ctx, it), cast, result);
			result = cast;
		}
		return cspv_rvalue(it, result);
	}

	if (in->kind == CSPV_INTRIN_MATRIX) {
		cspv_type* mt = NULL;
		uint32_t m = cspv_gen_rvalue(ctx, e->u.call.args[0], &mt);
		if (mt->kind != CSPV_T_MAT) cspv_errorf(ctx, e->line, "'%s' requires a matrix", e->u.call.name);
		if (in->op == -1) { // transpose (square matrices: same type).
			uint32_t result = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpTranspose, cspv_type_id(ctx, mt), result, m);
			return cspv_rvalue(mt, result);
		}
		cspv_type* rt = (in->op == GLSLstd450Determinant) ? ctx->t_float : mt;
		return cspv_rvalue(rt, cspv_ext_inst(ctx, rt, in->op, &m, 1));
	}

	if (in->kind == CSPV_INTRIN_BITCAST) {
		cspv_type* at = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[0], &at);
		if (at->kind == CSPV_T_MAT || cspv_elem_type(at)->kind == CSPV_T_BOOL) {
			cspv_errorf(ctx, e->line, "invalid operand for '%s'", e->u.call.name);
		}
		cspv_type* target_elem =
			in->op == CSPV_T_INT ? ctx->t_int :
			in->op == CSPV_T_UINT ? ctx->t_uint : ctx->t_float;
		cspv_type* rt = cspv_vec_type(ctx, target_elem, cspv_num_components(at));
		uint32_t result = cspv_new_id(ctx);
		cspv_emit3(&ctx->body, CSpvOpBitcast, cspv_type_id(ctx, rt), result, a);
		return cspv_rvalue(rt, result);
	}

	if (in->kind == CSPV_INTRIN_PACK) {
		cspv_type* want =
			in->shape == CSPV_PACK_V4_TO_U ? ctx->t_vec[2] :
			in->shape == CSPV_PACK_V2_TO_U ? ctx->t_vec[0] : ctx->t_uint;
		cspv_type* rt =
			in->shape == CSPV_PACK_U_TO_V4 ? ctx->t_vec[2] :
			in->shape == CSPV_PACK_U_TO_V2 ? ctx->t_vec[0] : ctx->t_uint;
		uint32_t a = cspv_gen_rvalue_as(ctx, e->u.call.args[0], want);
		return cspv_rvalue(rt, cspv_ext_inst(ctx, rt, in->op, &a, 1));
	}

	if (in->kind == CSPV_INTRIN_BOOL_REDUCE || in->kind == CSPV_INTRIN_BOOL_NOT) {
		cspv_type* at = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[0], &at);
		if (!cspv_is_vector(at) || at->elem != ctx->t_bool) {
			cspv_errorf(ctx, e->line, "'%s' requires a bvec argument", e->u.call.name);
		}
		cspv_type* rt = in->kind == CSPV_INTRIN_BOOL_NOT ? at : ctx->t_bool;
		uint32_t result = cspv_new_id(ctx);
		cspv_emit3(&ctx->body, in->op, cspv_type_id(ctx, rt), result, a);
		return cspv_rvalue(rt, result);
	}

	if (in->kind == CSPV_INTRIN_FLOAT_TEST) {
		cspv_type* at = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.call.args[0], &at);
		if (cspv_elem_type(at)->kind != CSPV_T_FLOAT) cspv_errorf(ctx, e->line, "'%s' requires float operands", e->u.call.name);
		cspv_type* rt = cspv_vec_type(ctx, ctx->t_bool, cspv_num_components(at));
		uint32_t result = cspv_new_id(ctx);
		cspv_emit3(&ctx->body, in->op, cspv_type_id(ctx, rt), result, a);
		return cspv_rvalue(rt, result);
	}

	// Generic genType handling: evaluate, then balance all args to a common
	// scalar/vector type (scalars splat against the widest vector argument).
	uint32_t ids[3];
	cspv_type* types[3];
	for (int i = 0; i < argc; i++) {
		ids[i] = cspv_gen_rvalue(ctx, e->u.call.args[i], &types[i]);
	}

	// mix(x, y, bvec) selects components: OpSelect.
	if (in->kind == CSPV_INTRIN_EXT && in->op == GLSLstd450FMix && argc == 3 &&
	    cspv_elem_type(types[2])->kind == CSPV_T_BOOL) {
		if (types[0] != types[1] || cspv_num_components(types[2]) != cspv_num_components(types[0])) {
			cspv_errorf(ctx, e->line, "mix() with a bvec selector requires matching operand types");
		}
		uint32_t result = cspv_new_id(ctx);
		cspv_emit5(&ctx->body, CSpvOpSelect, cspv_type_id(ctx, types[0]), result, ids[2], ids[1], ids[0]);
		return cspv_rvalue(types[0], result);
	}

	int target_cols = 1;
	for (int i = 0; i < argc; i++) {
		int n = cspv_num_components(types[i]);
		if (n > target_cols) target_cols = n;
	}

	// Pick the element domain: float unless every argument is an integer and the
	// intrinsic has integer variants.
	bool all_int = in->op_s != 0;
	for (int i = 0; i < argc && all_int; i++) {
		cspv_type_kind k = cspv_elem_type(types[i])->kind;
		if (k != CSPV_T_INT && k != CSPV_T_UINT) all_int = false;
	}
	cspv_type* elem = ctx->t_float;
	int inst = in->op;
	if (all_int) {
		bool any_uint = false;
		for (int i = 0; i < argc; i++) {
			if (cspv_elem_type(types[i])->kind == CSPV_T_UINT) any_uint = true;
		}
		elem = any_uint ? ctx->t_uint : ctx->t_int;
		inst = any_uint ? in->op_u : in->op_s;
	}
	cspv_type* target = cspv_vec_type(ctx, elem, target_cols);

	for (int i = 0; i < argc; i++) {
		cspv_type* ft = cspv_vec_type(ctx, elem, cspv_num_components(types[i]));
		if (!cspv_implicitly_converts(types[i], ft) && !(cspv_elem_type(types[i])->kind == CSPV_T_UINT && elem->kind == CSPV_T_INT)) {
			cspv_errorf(ctx, e->line, "invalid argument type '%s' in call to '%s'", cspv_type_name(types[i]), e->u.call.name);
		}
		e->u.call.args[i]->want = ft; // For the transpiler backends.
		ids[i] = cspv_convert(ctx, ids[i], types[i], ft, e->line);
		types[i] = ft;
		if (cspv_num_components(types[i]) == 1 && target_cols > 1) {
			ids[i] = cspv_splat(ctx, ids[i], elem, target_cols, &types[i]);
		} else if (cspv_num_components(types[i]) != target_cols) {
			cspv_errorf(ctx, e->line, "vector size mismatch in call to '%s'", e->u.call.name);
		}
	}

	if (in->kind == CSPV_INTRIN_RELATIONAL) {
		cspv_type* rt = cspv_vec_type(ctx, ctx->t_bool, target_cols);
		int opcode = elem->kind == CSPV_T_FLOAT ? in->op : (elem->kind == CSPV_T_UINT ? in->op_u : in->op_s);
		uint32_t result = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, opcode, cspv_type_id(ctx, rt), result, ids[0], ids[1]);
		return cspv_rvalue(rt, result);
	}

	if (in->op == -1 && in->kind == CSPV_INTRIN_EXT) {
		// mod(x, y) -> core OpFMod.
		uint32_t result = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, CSpvOpFMod, cspv_type_id(ctx, target), result, ids[0], ids[1]);
		return cspv_rvalue(target, result);
	}

	if (in->kind == CSPV_INTRIN_DOT) {
		uint32_t result = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, CSpvOpDot, cspv_type_id(ctx, ctx->t_float), result, ids[0], ids[1]);
		return cspv_rvalue(ctx->t_float, result);
	}

	if (in->kind == CSPV_INTRIN_CORE_UNARY) {
		uint32_t result = cspv_new_id(ctx);
		cspv_emit3(&ctx->body, in->op, cspv_type_id(ctx, target), result, ids[0]);
		return cspv_rvalue(target, result);
	}

	// atan with two args is atan2.
	if (in->nargs == -1 && argc == 2) inst = GLSLstd450Atan2;

	cspv_type* result_type = (in->kind == CSPV_INTRIN_EXT_RET_F) ? ctx->t_float : target;
	return cspv_rvalue(result_type, cspv_ext_inst(ctx, result_type, inst, ids, argc));
}

//--------------------------------------------------------------------------------------------------
// Calls (dispatch to constructor / user function / intrinsic).

static cspv_value cspv_gen_call(cspv_ctx* ctx, cspv_expr* e)
{
	const char* name = e->u.call.name;
	int argc = (int)asize(e->u.call.args);

	// Array constructor: T[](...) / T[N](...).
	if (e->u.call.array_size != -1) {
		cspv_type* elem = cspv_lookup_type(ctx, name);
		if (!elem) cspv_errorf(ctx, e->line, "unknown type '%s'", name);
		int len = e->u.call.array_size ? e->u.call.array_size : argc;
		if (argc != len) cspv_errorf(ctx, e->line, "array constructor expects %d element(s), got %d", len, argc);
		if (len <= 0) cspv_errorf(ctx, e->line, "array constructor requires at least one element");
		cspv_type* at = cspv_array_type(ctx, elem, len);
		uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 2 + argc);
		int n = 0;
		w[n++] = cspv_type_id(ctx, at);
		uint32_t result = cspv_new_id(ctx);
		w[n++] = result;
		for (int i = 0; i < argc; i++) {
			w[n++] = cspv_gen_rvalue_as(ctx, e->u.call.args[i], elem);
		}
		cspv_emit(&ctx->body, CSpvOpCompositeConstruct, w, n);
		return cspv_rvalue(at, result);
	}

	// Constructor?
	cspv_type* ctor = cspv_lookup_type(ctx, name);
	if (ctor) return cspv_gen_constructor(ctx, e, ctor);

	// User function? (Users may shadow builtins.)
	cspv_symbol* fn = map_get(ctx->functions, (uint64_t)(uintptr_t)name);
	if (fn) {
		// Overload resolution: prefer exact match, else first implicitly-convertible.
		cspv_symbol* exact = NULL;
		cspv_symbol* convertible = NULL;

		// Evaluate args once, keeping lvalues (needed for out/inout).
		cspv_value* vals = CSPV_SCRATCH(ctx, cspv_value, argc);
		for (int i = 0; i < argc; i++) {
			vals[i] = cspv_gen_expr(ctx, e->u.call.args[i]);
		}

		for (cspv_symbol* o = fn; o; o = o->next_overload) {
			if ((int)asize(o->params) != argc) continue;
			bool all_exact = true;
			bool all_conv = true;
			for (int i = 0; i < argc; i++) {
				if (o->params[i] != vals[i].type) all_exact = false;
				bool conv_ok = o->param_quals && o->param_quals[i]
					? o->params[i] == vals[i].type // out/inout: exact type only.
					: cspv_implicitly_converts(vals[i].type, o->params[i]);
				if (!conv_ok) all_conv = false;
			}
			if (all_exact) { exact = o; break; }
			if (all_conv && !convertible) convertible = o;
		}
		cspv_symbol* chosen = exact ? exact : convertible;
		if (!chosen) cspv_errorf(ctx, e->line, "no matching overload for '%s'", name);
		apush(ctx->calls, ctx->cur_func_id);
		apush(ctx->calls, chosen->id);

		// out/inout arguments use glslang's copy-in/copy-out protocol: a Function
		// temp pointer is passed, then copied back into the argument lvalue.
		typedef struct { uint32_t temp; int arg; } cspv_copy_out;
		cspv_copy_out* copy_outs = CSPV_SCRATCH(ctx, cspv_copy_out, argc);
		int num_copy_outs = 0;

		// 3 header words (type, result, callee) + up to 16 call arguments.
		uint32_t w[3 + 16];
		int n = 0;
		uint32_t result = cspv_new_id(ctx);
		w[n++] = cspv_type_id(ctx, chosen->type);
		w[n++] = result;
		w[n++] = chosen->id;
		for (int i = 0; i < argc; i++) {
			if (n >= (int)(sizeof(w) / sizeof(w[0]))) cspv_errorf(ctx, e->line, "too many arguments");
			int qual = chosen->param_quals ? chosen->param_quals[i] : 0;
			if (qual) {
				if (vals[i].kind == CSPV_V_RVALUE) {
					cspv_errorf(ctx, e->line, "argument %d of '%s' must be assignable (out/inout parameter)", i + 1, name);
				}
				uint32_t temp = cspv_new_id(ctx);
				uint32_t ptr_tid = cspv_ptr_type_id(ctx, chosen->params[i], CSpvStorageFunction);
				cspv_emit3(&ctx->local_vars, CSpvOpVariable, ptr_tid, temp, CSpvStorageFunction);
				if (qual == 2) { // inout: copy the current value in.
					cspv_value lv = vals[i];
					uint32_t cur = cspv_load(ctx, &lv);
					cspv_emit2(&ctx->body, CSpvOpStore, temp, cur);
				}
				cspv_copy_out co;
				co.temp = temp;
				co.arg = i;
				copy_outs[num_copy_outs++] = co;
				w[n++] = temp;
			} else {
				cspv_value lv = vals[i];
				uint32_t id = cspv_load(ctx, &lv);
				e->u.call.args[i]->want = chosen->params[i]; // For the transpiler backends.
				w[n++] = cspv_convert(ctx, id, vals[i].type, chosen->params[i], e->line);
			}
		}
		cspv_emit(&ctx->body, CSpvOpFunctionCall, w, n);

		// Copy out/inout temps back into their argument lvalues.
		for (int i = 0; i < num_copy_outs; i++) {
			int arg = copy_outs[i].arg;
			uint32_t loaded = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpLoad, cspv_type_id(ctx, chosen->params[arg]), loaded, copy_outs[i].temp);
			cspv_store(ctx, &vals[arg], loaded, e->line);
		}
		return cspv_rvalue(chosen->type, result);
	}

	// Intrinsic?
	cspv_intrin* in = map_get_ptr(g_cspv_intrins, (uint64_t)(uintptr_t)name);
	if (in) return cspv_gen_intrin(ctx, e, in);

	cspv_errorf(ctx, e->line, "unknown function '%s'", name);
	cspv_value dummy;
	memset(&dummy, 0, sizeof(dummy));
	return dummy;
}

//--------------------------------------------------------------------------------------------------
// Full expression dispatch.

static cspv_value cspv_gen_expr_impl(cspv_ctx* ctx, cspv_expr* e);

// Wrapper so every generated expression records its resolved type on the AST
// node, for the transpiler backends. Codegen is the type checker, so by the
// time any transpiler runs, every reachable expression has been stamped.
static cspv_value cspv_gen_expr(cspv_ctx* ctx, cspv_expr* e)
{
	cspv_value v = cspv_gen_expr_impl(ctx, e);
	e->rtype = v.type;
	return v;
}

static cspv_value cspv_gen_expr_impl(cspv_ctx* ctx, cspv_expr* e)
{
	switch (e->kind) {
	case CSPV_E_FLOAT_LIT:
		return cspv_rvalue(ctx->t_float, cspv_const_float(ctx, (float)e->u.fval));
	case CSPV_E_INT_LIT:
		return cspv_rvalue(ctx->t_int, cspv_const_int(ctx, (int32_t)e->u.ival));
	case CSPV_E_UINT_LIT:
		return cspv_rvalue(ctx->t_uint, cspv_const_uint(ctx, (uint32_t)e->u.ival));
	case CSPV_E_BOOL_LIT:
		return cspv_rvalue(ctx->t_bool, cspv_const_scalar(ctx, ctx->t_bool, e->u.bval ? 1 : 0));
	case CSPV_E_REF:
		return cspv_gen_ref(ctx, e);
	case CSPV_E_MEMBER:
		return cspv_gen_member(ctx, e);
	case CSPV_E_CALL:
		return cspv_gen_call(ctx, e);

	case CSPV_E_LENGTH: {
		// Runtime array in a buffer block: OpArrayLength on the block variable.
		if (e->u.member.base->kind == CSPV_E_REF) {
			cspv_symbol* sym = cspv_find_symbol(ctx, e->u.member.base->u.name);
			if (sym && sym->kind == CSPV_SYM_BLOCK_MEMBER &&
			    sym->type->kind == CSPV_T_ARRAY && sym->type->cols == -1) {
				uint32_t len = cspv_new_id(ctx);
				cspv_emit4(&ctx->body, CSpvOpArrayLength, cspv_type_id(ctx, ctx->t_uint), len, sym->id, (uint32_t)sym->member_index);
				uint32_t result = cspv_new_id(ctx);
				cspv_emit3(&ctx->body, CSpvOpBitcast, cspv_type_id(ctx, ctx->t_int), result, len);
				return cspv_rvalue(ctx->t_int, result);
			}
		}
		// Same, through a named block instance: `instance.member.length()`.
		if (e->u.member.base->kind == CSPV_E_MEMBER && e->u.member.base->u.member.base->kind == CSPV_E_REF) {
			cspv_symbol* sym = cspv_find_symbol(ctx, e->u.member.base->u.member.base->u.name);
			if (sym && sym->kind == CSPV_SYM_VAR && sym->type->kind == CSPV_T_STRUCT &&
			    (sym->storage == CSpvStorageStorageBuffer || sym->storage == CSpvStorageUniform)) {
				const char* field = e->u.member.base->u.member.member;
				for (int i = 0; i < (int)asize(sym->type->field_names); i++) {
					if (sym->type->field_names[i] == field &&
					    sym->type->field_types[i]->kind == CSPV_T_ARRAY && sym->type->field_types[i]->cols == -1) {
						uint32_t len = cspv_new_id(ctx);
						cspv_emit4(&ctx->body, CSpvOpArrayLength, cspv_type_id(ctx, ctx->t_uint), len, sym->id, (uint32_t)i);
						uint32_t result = cspv_new_id(ctx);
						cspv_emit3(&ctx->body, CSpvOpBitcast, cspv_type_id(ctx, ctx->t_int), result, len);
						return cspv_rvalue(ctx->t_int, result);
					}
				}
			}
		}
		cspv_value base = cspv_gen_expr(ctx, e->u.member.base);
		if (base.type->kind != CSPV_T_ARRAY || base.type->cols == -1) {
			cspv_errorf(ctx, e->line, ".length() requires an array");
		}
		return cspv_rvalue(ctx->t_int, cspv_const_int(ctx, base.type->cols));
	}

	case CSPV_E_INDEX: {
		cspv_value base = cspv_gen_expr(ctx, e->u.index.base);
		cspv_type* bt = base.type;
		if (bt->kind != CSPV_T_VEC && bt->kind != CSPV_T_MAT && bt->kind != CSPV_T_ARRAY) {
			cspv_errorf(ctx, e->line, "cannot index '%s'", cspv_type_name(bt));
		}
		cspv_type* it = NULL;
		uint32_t idx = cspv_gen_rvalue(ctx, e->u.index.index, &it);
		if (it != ctx->t_int && it != ctx->t_uint) cspv_errorf(ctx, e->line, "index must be an integer");
		cspv_type* elem = bt->kind == CSPV_T_VEC ? bt->elem :
		                  bt->kind == CSPV_T_ARRAY ? bt->elem : ctx->t_vec[bt->rows - 2];

		// Index through a pointer with OpAccessChain; spill rvalues (and swizzle
		// lvalues) into a Function temp first.
		cspv_value ptrv = base;
		if (base.kind != CSPV_V_PTR) ptrv = cspv_spill(ctx, &base);
		// Runtime arrays of structs in buffer blocks index into laid-out elements.
		uint32_t elem_laid = ptrv.layout_tid ? map_get(ctx->laid_elem_tids, ptrv.layout_tid) : 0;
		uint32_t ptr_tid = elem_laid ? cspv_ptr_type_id_raw(ctx, elem_laid, ptrv.storage)
		                             : cspv_ptr_type_id(ctx, elem, ptrv.storage);
		uint32_t ptr = cspv_new_id(ctx);
		cspv_emit4(&ctx->body, CSpvOpAccessChain, ptr_tid, ptr, ptrv.id, idx);
		cspv_value v;
		memset(&v, 0, sizeof(v));
		v.kind = CSPV_V_PTR;
		v.type = elem;
		v.id = ptr;
		v.storage = ptrv.storage;
		v.layout_tid = elem_laid;
		return v;
	}

	case CSPV_E_UNARY: {
		int op = e->u.un.op;
		if (op == CSPV_P_INC || op == CSPV_P_DEC) {
			cspv_value lv = cspv_gen_expr(ctx, e->u.un.e);
			if (lv.kind == CSPV_V_RVALUE) cspv_errorf(ctx, e->line, "operand of '%s' must be assignable", op == CSPV_P_INC ? "++" : "--");
			cspv_value loaded_lv = lv;
			uint32_t old_id = cspv_load(ctx, &loaded_lv);
			cspv_type* t = lv.type;
			cspv_type_kind ek = cspv_elem_type(t)->kind;
			uint32_t one;
			if (ek == CSPV_T_FLOAT) one = cspv_const_float(ctx, 1.0f);
			else if (ek == CSPV_T_UINT) one = cspv_const_uint(ctx, 1);
			else one = cspv_const_int(ctx, 1);
			if (cspv_is_vector(t)) {
				cspv_type* dummy = NULL;
				one = cspv_splat(ctx, one, cspv_elem_type(t), t->cols, &dummy);
			}
			uint32_t result = cspv_new_id(ctx);
			int opcode = (ek == CSPV_T_FLOAT) ? (op == CSPV_P_INC ? CSpvOpFAdd : CSpvOpFSub)
			                                  : (op == CSPV_P_INC ? CSpvOpIAdd : CSpvOpISub);
			cspv_emit4(&ctx->body, opcode, cspv_type_id(ctx, t), result, old_id, one);
			cspv_store(ctx, &lv, result, e->line);
			return cspv_rvalue(t, e->u.un.postfix ? old_id : result);
		}

		cspv_type* t = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.un.e, &t);
		cspv_type_kind ek = cspv_elem_type(t)->kind;
		uint32_t result = cspv_new_id(ctx);
		if (op == '-') {
			if (t->kind == CSPV_T_MAT) {
				// OpFNegate only takes scalars/vectors; negate via m * -1.0.
				uint32_t neg_one = cspv_const_float(ctx, -1.0f);
				cspv_emit4(&ctx->body, CSpvOpMatrixTimesScalar, cspv_type_id(ctx, t), result, a, neg_one);
			}
			else if (ek == CSPV_T_FLOAT) cspv_emit3(&ctx->body, CSpvOpFNegate, cspv_type_id(ctx, t), result, a);
			else if (ek == CSPV_T_INT || ek == CSPV_T_UINT) cspv_emit3(&ctx->body, CSpvOpSNegate, cspv_type_id(ctx, t), result, a);
			else cspv_errorf(ctx, e->line, "cannot negate '%s'", cspv_type_name(t));
		} else if (op == '!') {
			if (t != ctx->t_bool) cspv_errorf(ctx, e->line, "'!' requires a bool operand");
			cspv_emit3(&ctx->body, CSpvOpLogicalNot, cspv_type_id(ctx, t), result, a);
		} else if (op == '~') {
			if (ek != CSPV_T_INT && ek != CSPV_T_UINT) cspv_errorf(ctx, e->line, "'~' requires integer operands");
			cspv_emit3(&ctx->body, CSpvOpNot, cspv_type_id(ctx, t), result, a);
		} else {
			cspv_errorf(ctx, e->line, "unsupported unary operator");
		}
		return cspv_rvalue(t, result);
	}

	case CSPV_E_BINARY: {
		int op = e->u.bin.op;

		if (op == ',') {
			// Sequence: evaluate left for effects, result is the right side.
			cspv_gen_expr(ctx, e->u.bin.l);
			return cspv_gen_expr(ctx, e->u.bin.r);
		}

		if (op == '=') {
			cspv_value lv = cspv_gen_expr(ctx, e->u.bin.l);
			if (lv.kind == CSPV_V_RVALUE) cspv_errorf(ctx, e->line, "left side of '=' is not assignable");
			uint32_t src = cspv_gen_rvalue_as(ctx, e->u.bin.r, lv.type);
			cspv_store(ctx, &lv, src, e->line);
			return cspv_rvalue(lv.type, src);
		}

		int base = cspv_compound_base_op(op);
		if (base) {
			cspv_value lv = cspv_gen_expr(ctx, e->u.bin.l);
			if (lv.kind == CSPV_V_RVALUE) cspv_errorf(ctx, e->line, "left side of assignment is not assignable");
			cspv_value loaded_lv = lv;
			uint32_t a = cspv_load(ctx, &loaded_lv);
			cspv_type* bt = NULL;
			uint32_t b = cspv_gen_rvalue(ctx, e->u.bin.r, &bt);
			cspv_value r = cspv_gen_binop(ctx, base, e->line, a, lv.type, b, bt);
			if (r.type != lv.type && !cspv_implicitly_converts(r.type, lv.type)) {
				cspv_errorf(ctx, e->line, "cannot assign '%s' to '%s'", cspv_type_name(r.type), cspv_type_name(lv.type));
			}
			uint32_t conv = cspv_convert(ctx, r.id, r.type, lv.type, e->line);
			cspv_store(ctx, &lv, conv, e->line);
			return cspv_rvalue(lv.type, conv);
		}

		if (op == CSPV_P_AND || op == CSPV_P_OR) {
			// Short-circuit: `a && b` is `tmp = a; if (a) tmp = b;` and `a || b`
			// is `tmp = a; if (!a) tmp = b;`.
			cspv_type* at = NULL;
			uint32_t a = cspv_gen_rvalue(ctx, e->u.bin.l, &at);
			if (at != ctx->t_bool) cspv_errorf(ctx, e->line, "'&&'/'||' require bool operands");

			uint32_t tmp = cspv_new_id(ctx);
			uint32_t bool_ptr_tid = cspv_ptr_type_id(ctx, ctx->t_bool, CSpvStorageFunction);
			cspv_emit3(&ctx->local_vars, CSpvOpVariable, bool_ptr_tid, tmp, CSpvStorageFunction);
			cspv_emit2(&ctx->body, CSpvOpStore, tmp, a);

			uint32_t rhs_label = cspv_new_id(ctx);
			uint32_t merge = cspv_new_id(ctx);
			cspv_emit2(&ctx->body, CSpvOpSelectionMerge, merge, 0);
			if (op == CSPV_P_AND) cspv_emit3(&ctx->body, CSpvOpBranchConditional, a, rhs_label, merge);
			else cspv_emit3(&ctx->body, CSpvOpBranchConditional, a, merge, rhs_label);
			ctx->block_terminated = true;

			cspv_begin_block(ctx, rhs_label);
			cspv_type* bt = NULL;
			uint32_t b = cspv_gen_rvalue(ctx, e->u.bin.r, &bt);
			if (bt != ctx->t_bool) cspv_errorf(ctx, e->line, "'&&'/'||' require bool operands");
			cspv_emit2(&ctx->body, CSpvOpStore, tmp, b);
			cspv_branch(ctx, merge);

			cspv_begin_block(ctx, merge);
			uint32_t result = cspv_new_id(ctx);
			cspv_emit3(&ctx->body, CSpvOpLoad, cspv_type_id(ctx, ctx->t_bool), result, tmp);
			return cspv_rvalue(ctx->t_bool, result);
		}

		cspv_type* at = NULL;
		cspv_type* bt = NULL;
		uint32_t a = cspv_gen_rvalue(ctx, e->u.bin.l, &at);
		uint32_t b = cspv_gen_rvalue(ctx, e->u.bin.r, &bt);
		return cspv_gen_binop(ctx, op, e->line, a, at, b, bt);
	}

	case CSPV_E_COND: {
		// Branch-based ternary: only the taken arm evaluates (GLSL semantics).
		// The result type comes from a discarded dry run of both arms.
		cspv_type* ct = NULL;
		uint32_t c = cspv_gen_rvalue(ctx, e->u.cond.c, &ct);
		if (ct != ctx->t_bool) cspv_errorf(ctx, e->line, "ternary condition must be bool");

		cspv_type* at = cspv_dry_run_type(ctx, e->u.cond.a);
		cspv_type* bt = cspv_dry_run_type(ctx, e->u.cond.b);
		cspv_type* rt = cspv_unify_types(ctx, at, bt, e->line);

		uint32_t tmp = cspv_new_id(ctx);
		uint32_t ptr_tid = cspv_ptr_type_id(ctx, rt, CSpvStorageFunction);
		cspv_emit3(&ctx->local_vars, CSpvOpVariable, ptr_tid, tmp, CSpvStorageFunction);

		uint32_t then_label = cspv_new_id(ctx);
		uint32_t else_label = cspv_new_id(ctx);
		uint32_t merge = cspv_new_id(ctx);
		cspv_emit2(&ctx->body, CSpvOpSelectionMerge, merge, 0);
		cspv_emit3(&ctx->body, CSpvOpBranchConditional, c, then_label, else_label);
		ctx->block_terminated = true;

		cspv_begin_block(ctx, then_label);
		cspv_emit2(&ctx->body, CSpvOpStore, tmp, cspv_gen_rvalue_as(ctx, e->u.cond.a, rt));
		cspv_branch(ctx, merge);

		cspv_begin_block(ctx, else_label);
		cspv_emit2(&ctx->body, CSpvOpStore, tmp, cspv_gen_rvalue_as(ctx, e->u.cond.b, rt));
		cspv_branch(ctx, merge);

		cspv_begin_block(ctx, merge);
		uint32_t result = cspv_new_id(ctx);
		cspv_emit3(&ctx->body, CSpvOpLoad, cspv_type_id(ctx, rt), result, tmp);
		return cspv_rvalue(rt, result);
	}
	}

	cspv_errorf(ctx, e->line, "internal: unhandled expression");
	cspv_value dummy;
	memset(&dummy, 0, sizeof(dummy));
	return dummy;
}

//--------------------------------------------------------------------------------------------------
// Statement codegen.

static cspv_type* cspv_make_type(cspv_ctx* ctx, cspv_type_kind kind, cspv_type* elem, int cols, int rows);

// Map a cspv type to the reflection data-type enum (CF_ShaderInfoDataType values).
static CSPV_DataType cspv_reflect_type(cspv_type* t)
{
	switch (t->kind) {
	case CSPV_T_FLOAT: return CSPV_TYPE_FLOAT;
	case CSPV_T_INT:   return CSPV_TYPE_SINT;
	case CSPV_T_UINT:  return CSPV_TYPE_UINT;
	case CSPV_T_MAT:   return t->cols == 4 ? CSPV_TYPE_MAT4 : CSPV_TYPE_UNKNOWN;
	case CSPV_T_VEC:
		switch (t->elem->kind) {
		case CSPV_T_FLOAT: return (CSPV_DataType)(CSPV_TYPE_FLOAT2 + (t->cols - 2) * 3);
		case CSPV_T_INT:   return (CSPV_DataType)(CSPV_TYPE_SINT2 + (t->cols - 2) * 3);
		case CSPV_T_UINT:  return (CSPV_DataType)(CSPV_TYPE_UINT2 + (t->cols - 2) * 3);
		default: return CSPV_TYPE_UNKNOWN;
		}
	default: return CSPV_TYPE_UNKNOWN;
	}
}

static void cspv_begin_block(cspv_ctx* ctx, uint32_t label_id)
{
	cspv_emit1(&ctx->body, CSpvOpLabel, label_id);
	ctx->block_terminated = false;
}

static void cspv_branch(cspv_ctx* ctx, uint32_t target)
{
	cspv_emit1(&ctx->body, CSpvOpBranch, target);
	ctx->block_terminated = true;
}

static void cspv_gen_stmt(cspv_ctx* ctx, cspv_stmt* s)
{
	// Code after a terminator (e.g. statements after `return`) goes into a fresh
	// unreachable block, same as glslang.
	if (ctx->block_terminated) {
		cspv_begin_block(ctx, cspv_new_id(ctx));
	}

	switch (s->kind) {
	case CSPV_S_BLOCK: {
		cspv_push_scope(ctx);
		for (int i = 0; i < (int)asize(s->u.block); i++) {
			cspv_gen_stmt(ctx, s->u.block[i]);
		}
		cspv_pop_scope(ctx);
		break;
	}

	case CSPV_S_DECL: {
		cspv_type* type = s->u.decl.type;
		uint32_t var = cspv_new_id(ctx);
		uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, CSpvStorageFunction);
		cspv_emit3(&ctx->local_vars, CSpvOpVariable, ptr_tid, var, CSpvStorageFunction);
		cspv_name_id(ctx, var, s->u.decl.name);
		cspv_add_symbol(ctx, s->u.decl.name, CSPV_SYM_VAR, type, var, CSpvStorageFunction, s->line);
		if (s->u.decl.init) {
			uint32_t init = cspv_gen_rvalue_as(ctx, s->u.decl.init, type);
			cspv_emit2(&ctx->body, CSpvOpStore, var, init);
		}
		if (s->u.decl.next_decl) cspv_gen_stmt(ctx, s->u.decl.next_decl);
		break;
	}

	case CSPV_S_EXPR:
		cspv_gen_expr(ctx, s->u.expr);
		break;

	case CSPV_S_IF: {
		cspv_type* ct = NULL;
		uint32_t cond = cspv_gen_rvalue(ctx, s->u.if_s.cond, &ct);
		if (ct != ctx->t_bool) cspv_errorf(ctx, s->line, "if condition must be bool");
		uint32_t merge = cspv_new_id(ctx);
		uint32_t then_label = cspv_new_id(ctx);
		uint32_t else_label = s->u.if_s.else_s ? cspv_new_id(ctx) : merge;
		cspv_emit2(&ctx->body, CSpvOpSelectionMerge, merge, 0);
		cspv_emit3(&ctx->body, CSpvOpBranchConditional, cond, then_label, else_label);
		ctx->block_terminated = true;

		cspv_begin_block(ctx, then_label);
		cspv_push_scope(ctx);
		cspv_gen_stmt(ctx, s->u.if_s.then_s);
		cspv_pop_scope(ctx);
		if (!ctx->block_terminated) cspv_branch(ctx, merge);

		if (s->u.if_s.else_s) {
			cspv_begin_block(ctx, else_label);
			cspv_push_scope(ctx);
			cspv_gen_stmt(ctx, s->u.if_s.else_s);
			cspv_pop_scope(ctx);
			if (!ctx->block_terminated) cspv_branch(ctx, merge);
		}

		cspv_begin_block(ctx, merge);
		break;
	}

	case CSPV_S_FOR:
	case CSPV_S_WHILE: {
		bool is_for = s->kind == CSPV_S_FOR;
		cspv_push_scope(ctx); // Loop-header declarations live in their own scope.
		if (is_for && s->u.for_s.init) cspv_gen_stmt(ctx, s->u.for_s.init);

		uint32_t header = cspv_new_id(ctx);
		uint32_t cond_label = cspv_new_id(ctx);
		uint32_t body_label = cspv_new_id(ctx);
		uint32_t continue_label = cspv_new_id(ctx);
		uint32_t merge = cspv_new_id(ctx);

		cspv_branch(ctx, header);
		cspv_begin_block(ctx, header);
		cspv_emit3(&ctx->body, CSpvOpLoopMerge, merge, continue_label, 0);
		cspv_branch(ctx, cond_label);

		cspv_begin_block(ctx, cond_label);
		cspv_expr* cond_expr = is_for ? s->u.for_s.cond : s->u.while_s.cond;
		uint32_t cond;
		if (cond_expr) {
			cspv_type* ct = NULL;
			cond = cspv_gen_rvalue(ctx, cond_expr, &ct);
			if (ct != ctx->t_bool) cspv_errorf(ctx, s->line, "loop condition must be bool");
		} else {
			cond = cspv_const_scalar(ctx, ctx->t_bool, 1);
		}
		cspv_emit3(&ctx->body, CSpvOpBranchConditional, cond, body_label, merge);
		ctx->block_terminated = true;

		uint32_t saved_break = ctx->break_target;
		uint32_t saved_continue = ctx->continue_target;
		ctx->break_target = merge;
		ctx->continue_target = continue_label;

		cspv_begin_block(ctx, body_label);
		cspv_push_scope(ctx);
		cspv_gen_stmt(ctx, is_for ? s->u.for_s.body : s->u.while_s.body);
		cspv_pop_scope(ctx);
		if (!ctx->block_terminated) cspv_branch(ctx, continue_label);

		ctx->break_target = saved_break;
		ctx->continue_target = saved_continue;

		cspv_begin_block(ctx, continue_label);
		if (is_for && s->u.for_s.iter) cspv_gen_expr(ctx, s->u.for_s.iter);
		cspv_branch(ctx, header);

		cspv_begin_block(ctx, merge);
		cspv_pop_scope(ctx);
		break;
	}

	case CSPV_S_DO: {
		cspv_push_scope(ctx);
		uint32_t header = cspv_new_id(ctx);
		uint32_t body_label = cspv_new_id(ctx);
		uint32_t continue_label = cspv_new_id(ctx);
		uint32_t merge = cspv_new_id(ctx);

		cspv_branch(ctx, header);
		cspv_begin_block(ctx, header);
		cspv_emit3(&ctx->body, CSpvOpLoopMerge, merge, continue_label, 0);
		cspv_branch(ctx, body_label);

		uint32_t saved_break = ctx->break_target;
		uint32_t saved_continue = ctx->continue_target;
		ctx->break_target = merge;
		ctx->continue_target = continue_label;

		cspv_begin_block(ctx, body_label);
		cspv_gen_stmt(ctx, s->u.while_s.body);
		if (!ctx->block_terminated) cspv_branch(ctx, continue_label);

		ctx->break_target = saved_break;
		ctx->continue_target = saved_continue;

		// The condition lives in the continue block; the back edge is conditional.
		cspv_begin_block(ctx, continue_label);
		cspv_type* ct = NULL;
		uint32_t cond = cspv_gen_rvalue(ctx, s->u.while_s.cond, &ct);
		if (ct != ctx->t_bool) cspv_errorf(ctx, s->line, "loop condition must be bool");
		cspv_emit3(&ctx->body, CSpvOpBranchConditional, cond, header, merge);
		ctx->block_terminated = true;

		cspv_begin_block(ctx, merge);
		cspv_pop_scope(ctx);
		break;
	}

	case CSPV_S_SWITCH: {
		cspv_type* st = NULL;
		uint32_t sel = cspv_gen_rvalue(ctx, s->u.switch_s.sel, &st);
		if (st != ctx->t_int && st != ctx->t_uint) cspv_errorf(ctx, s->line, "switch selector must be int or uint");

		int num_groups = (int)asize(s->u.switch_s.groups);
		uint32_t merge = cspv_new_id(ctx);
		uint32_t* group_labels = CSPV_SCRATCH(ctx, uint32_t, num_groups);
		uint32_t default_label = merge;
		for (int i = 0; i < num_groups; i++) {
			uint32_t label = cspv_new_id(ctx);
			group_labels[i] = label;
			if (s->u.switch_s.groups[i].is_default) default_label = label;
		}

		cspv_emit2(&ctx->body, CSpvOpSelectionMerge, merge, 0);
		CK_DYNA uint32_t* w = NULL;
		apush(w, sel);
		apush(w, default_label);
		for (int i = 0; i < num_groups; i++) {
			cspv_switch_group* g = &s->u.switch_s.groups[i];
			for (int j = 0; j < (int)asize(g->labels); j++) {
				apush(w, (uint32_t)(int32_t)g->labels[j]);
				apush(w, group_labels[i]);
			}
		}
		cspv_emit(&ctx->body, CSpvOpSwitch, w, (int)asize(w));
		afree(w);
		ctx->block_terminated = true;

		uint32_t saved_break = ctx->break_target;
		ctx->break_target = merge; // `continue` still targets the enclosing loop.

		for (int i = 0; i < num_groups; i++) {
			cspv_switch_group* g = &s->u.switch_s.groups[i];
			cspv_begin_block(ctx, group_labels[i]);
			cspv_push_scope(ctx);
			for (int j = 0; j < (int)asize(g->stmts); j++) {
				cspv_gen_stmt(ctx, g->stmts[j]);
			}
			cspv_pop_scope(ctx);
			if (!ctx->block_terminated) {
				// Fallthrough to the next group, or exit the switch after the last.
				cspv_branch(ctx, i + 1 < num_groups ? group_labels[i + 1] : merge);
			}
		}

		ctx->break_target = saved_break;
		cspv_begin_block(ctx, merge);
		break;
	}

	case CSPV_S_RETURN: {
		ctx->func_has_return = true;
		cspv_type* ret_type = ctx->cur_func ? ctx->cur_func->type : ctx->t_void;
		if (s->u.ret) {
			if (ret_type == ctx->t_void) cspv_errorf(ctx, s->line, "void function cannot return a value");
			uint32_t v = cspv_gen_rvalue_as(ctx, s->u.ret, ret_type);
			cspv_emit1(&ctx->body, CSpvOpReturnValue, v);
		} else {
			if (ret_type != ctx->t_void) cspv_errorf(ctx, s->line, "non-void function must return a value");
			cspv_emit(&ctx->body, CSpvOpReturn, NULL, 0);
		}
		ctx->block_terminated = true;
		break;
	}

	case CSPV_S_DISCARD:
		if (ctx->stage != CSPV_STAGE_FRAGMENT) cspv_errorf(ctx, s->line, "discard is only valid in fragment shaders");
		cspv_emit(&ctx->body, CSpvOpKill, NULL, 0);
		ctx->block_terminated = true;
		break;

	case CSPV_S_BREAK:
		if (!ctx->break_target) cspv_errorf(ctx, s->line, "break outside of a loop");
		cspv_branch(ctx, ctx->break_target);
		break;

	case CSPV_S_CONTINUE:
		if (!ctx->continue_target) cspv_errorf(ctx, s->line, "continue outside of a loop");
		cspv_branch(ctx, ctx->continue_target);
		break;
	}
}

//--------------------------------------------------------------------------------------------------
// Function definitions.

// Append a zeroed top-level declaration record for the transpiler backends.
static cspv_decl* cspv_record_decl(cspv_ctx* ctx, cspv_decl_kind kind, int line)
{
	cspv_decl d;
	memset(&d, 0, sizeof(d));
	d.kind = kind;
	d.line = line;
	apush(ctx->decls, d);
	return &alast(ctx->decls);
}

static uint32_t cspv_fn_type_id(cspv_ctx* ctx, cspv_type* ret, CK_DYNA cspv_param* params)
{
	// OpTypeFunction must also be unique. Key on an FNV-1a hash of the type ids.
	// out/inout parameters are Function-storage pointers.
	uint32_t ret_tid = cspv_type_id(ctx, ret);
	int num_params = (int)asize(params);
	uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 2 + num_params); // Result id, return type, parameter types.
	uint32_t* param_tids = w + 2;
	for (int i = 0; i < num_params; i++) {
		param_tids[i] = params[i].qual ? cspv_ptr_type_id(ctx, params[i].type, CSpvStorageFunction)
		                               : cspv_type_id(ctx, params[i].type);
	}
	uint64_t h = 14695981039346656037ull;
	h = (h ^ ret_tid) * 1099511628211ull;
	for (int i = 0; i < num_params; i++) {
		h = (h ^ param_tids[i]) * 1099511628211ull;
	}
	uint32_t* found = map_get_ptr(ctx->fn_type_ids, h);
	if (found) return *found;
	uint32_t id = cspv_new_id(ctx);
	w[0] = id;
	w[1] = ret_tid;
	cspv_emit(&ctx->globals, CSpvOpTypeFunction, w, 2 + num_params);
	map_set(ctx->fn_type_ids, h, id);
	return id;
}

// The overload in `head`'s chain with exactly these parameter types, if any.
static cspv_symbol* cspv_find_overload(cspv_symbol* head, CK_DYNA cspv_param* params)
{
	for (cspv_symbol* o = head; o; o = o->next_overload) {
		if ((int)asize(o->params) != (int)asize(params)) continue;
		bool same = true;
		for (int i = 0; i < (int)asize(params); i++) {
			if (o->params[i] != params[i].type) { same = false; break; }
		}
		if (same) return o;
	}
	return NULL;
}

// A function declared again, by a prototype or its definition, must keep its return type and
// parameter qualifiers.
static void cspv_check_redeclaration(cspv_ctx* ctx, cspv_symbol* o, cspv_type* ret, CK_DYNA cspv_param* params, int line)
{
	if (o->type != ret) {
		cspv_errorf(ctx, line, "'%s' is declared returning '%s' and '%s'", o->name, cspv_type_name(o->type), cspv_type_name(ret));
	}
	for (int i = 0; i < (int)asize(params); i++) {
		if (o->param_quals[i] != params[i].qual) {
			cspv_errorf(ctx, line, "'%s' is declared with different in/out/inout qualifiers for parameter %d", o->name, i + 1);
		}
	}
}

// A function prototype: the function's id is allocated here, for the calls that precede its
// definition, and the definition takes it over. Declaring a function again, or after its
// definition, changes nothing.
static void cspv_declare_function(cspv_ctx* ctx, cspv_type* ret, const char* name, CK_DYNA cspv_param* params, int line)
{
	cspv_symbol* head = map_get(ctx->functions, (uint64_t)(uintptr_t)name);
	cspv_symbol* o = cspv_find_overload(head, params);
	if (o) {
		cspv_check_redeclaration(ctx, o, ret, params, line);
		return;
	}
	cspv_symbol* sym = (cspv_symbol*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_symbol));
	memset(sym, 0, sizeof(*sym));
	sym->kind = CSPV_SYM_FUNC;
	sym->name = name;
	sym->type = ret;
	sym->id = cspv_new_id(ctx);
	sym->prototype = true;
	sym->line = line;
	for (int i = 0; i < (int)asize(params); i++) {
		apush(sym->params, params[i].type);
		apush(sym->param_quals, params[i].qual);
	}
	sym->next_overload = head;
	map_set(ctx->functions, (uint64_t)(uintptr_t)name, sym);

	int n = (int)asize(params);
	cspv_decl* d = cspv_record_decl(ctx, CSPV_D_PROTO, line);
	d->type = ret;
	d->name = name;
	d->num_params = n;
	if (n) {
		d->params = (cspv_param*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_param) * n);
		memcpy(d->params, params, sizeof(cspv_param) * n);
	}
}

// The function (if any) whose OpFunction is `id`.
static cspv_symbol* cspv_function_by_id(cspv_ctx* ctx, uint32_t id)
{
	for (int i = 0; i < (int)map_size(ctx->functions); i++) {
		for (cspv_symbol* o = map_val(ctx->functions, i); o; o = o->next_overload) {
			if (o->id == id) return o;
		}
	}
	return NULL;
}

// Rejects a call path from `f` back to itself, which prototypes make possible: no target
// runs recursion.
static void cspv_check_recursion(cspv_ctx* ctx, cspv_symbol* f)
{
	if (f->visit == 2) return;
	if (f->visit == 1) {
		cspv_errorf(ctx, f->line, "'%s' calls itself, directly or through other functions; recursion is not supported", f->name);
	}
	f->visit = 1;
	for (int i = 0; i + 1 < (int)asize(ctx->calls); i += 2) {
		if (ctx->calls[i] != f->id) continue;
		cspv_symbol* callee = cspv_function_by_id(ctx, ctx->calls[i + 1]);
		if (callee) cspv_check_recursion(ctx, callee);
	}
	f->visit = 2;
}

// After the whole shader: every declared function was defined, and none recurses.
static void cspv_check_functions(cspv_ctx* ctx)
{
	for (int i = 0; i < (int)map_size(ctx->functions); i++) {
		for (cspv_symbol* o = map_val(ctx->functions, i); o; o = o->next_overload) {
			if (o->prototype) cspv_errorf(ctx, o->line, "function '%s' is declared but never defined", o->name);
		}
	}
	for (int i = 0; i < (int)map_size(ctx->functions); i++) {
		for (cspv_symbol* o = map_val(ctx->functions, i); o; o = o->next_overload) cspv_check_recursion(ctx, o);
	}
}

static void cspv_gen_function(cspv_ctx* ctx, cspv_type* ret, const char* name, CK_DYNA cspv_param* params, cspv_stmt* body, int line)
{
	// A definition after a prototype of the same signature takes over its id and symbol.
	cspv_symbol* head = map_get(ctx->functions, (uint64_t)(uintptr_t)name);
	cspv_symbol* proto = cspv_find_overload(head, params);
	if (proto && !proto->prototype) cspv_errorf(ctx, line, "redefinition of '%s'", name);
	if (proto) cspv_check_redeclaration(ctx, proto, ret, params, line);

	// Collect param types and qualifiers.
	for (int i = 0; i < (int)asize(params); i++) {
		apush(ctx->tmp_param_types, params[i].type);
		apush(ctx->tmp_param_quals, params[i].qual);
	}

	uint32_t fid = proto ? proto->id : cspv_new_id(ctx);
	uint32_t saved_func_id = ctx->cur_func_id;
	ctx->cur_func_id = fid;
	uint32_t fn_tid = cspv_fn_type_id(ctx, ret, params);
	uint32_t ret_tid = cspv_type_id(ctx, ret);
	cspv_name_id(ctx, fid, name);

	// Allocate parameter value ids.
	for (int i = 0; i < (int)asize(params); i++) {
		apush(ctx->tmp_param_ids, cspv_new_id(ctx));
	}

	// Generate the body into fresh buffers.
	ctx->outer_body = ctx->body;
	ctx->outer_local_vars = ctx->local_vars;
	ctx->body = NULL;
	ctx->local_vars = NULL;
	ctx->block_terminated = false;

	cspv_symbol fn_sym_tmp;
	memset(&fn_sym_tmp, 0, sizeof(fn_sym_tmp));
	fn_sym_tmp.type = ret;
	cspv_symbol* saved_func = ctx->cur_func;
	ctx->cur_func = &fn_sym_tmp;
	bool saved_has_return = ctx->func_has_return;
	ctx->func_has_return = false;

	cspv_push_scope(ctx);
	// `in` parameters are mutable in GLSL: copy each into a Function-storage
	// variable. `out`/`inout` parameters are already Function-storage pointers.
	for (int i = 0; i < (int)asize(params); i++) {
		if (params[i].qual) {
			cspv_name_id(ctx, ctx->tmp_param_ids[i], params[i].name);
			cspv_add_symbol(ctx, params[i].name, CSPV_SYM_VAR, params[i].type, ctx->tmp_param_ids[i], CSpvStorageFunction, line);
			continue;
		}
		uint32_t var = cspv_new_id(ctx);
		uint32_t ptr_tid = cspv_ptr_type_id(ctx, params[i].type, CSpvStorageFunction);
		cspv_emit3(&ctx->local_vars, CSpvOpVariable, ptr_tid, var, CSpvStorageFunction);
		cspv_emit2(&ctx->body, CSpvOpStore, var, ctx->tmp_param_ids[i]);
		cspv_name_id(ctx, var, params[i].name);
		cspv_add_symbol(ctx, params[i].name, CSPV_SYM_VAR, params[i].type, var, CSpvStorageFunction, line);
	}
	cspv_gen_stmt(ctx, body);
	cspv_pop_scope(ctx);

	if (!ctx->block_terminated) {
		if (ret == ctx->t_void) {
			cspv_emit(&ctx->body, CSpvOpReturn, NULL, 0);
		} else if (ctx->func_has_return) {
			// e.g. a function ending in an if/else where both branches return: the
			// merge block exists but is unreachable.
			cspv_emit(&ctx->body, CSpvOpUnreachable, NULL, 0);
		} else {
			cspv_errorf(ctx, line, "function '%s' is missing a return statement", name);
		}
	}

	// Splice the function together.
	uint32_t fn_header[4] = { ret_tid, fid, 0 /* FunctionControlNone */, fn_tid };
	cspv_emit(&ctx->funcs, CSpvOpFunction, fn_header, 4);
	for (int i = 0; i < (int)asize(params); i++) {
		uint32_t param_tid = params[i].qual ? cspv_ptr_type_id(ctx, params[i].type, CSpvStorageFunction)
		                                    : cspv_type_id(ctx, params[i].type);
		cspv_emit2(&ctx->funcs, CSpvOpFunctionParameter, param_tid, ctx->tmp_param_ids[i]);
	}
	cspv_emit1(&ctx->funcs, CSpvOpLabel, cspv_new_id(ctx));
	for (int i = 0; i < (int)asize(ctx->local_vars); i++) apush(ctx->funcs, ctx->local_vars[i]);
	for (int i = 0; i < (int)asize(ctx->body); i++) apush(ctx->funcs, ctx->body[i]);
	cspv_emit(&ctx->funcs, CSpvOpFunctionEnd, NULL, 0);

	afree(ctx->body);
	afree(ctx->local_vars);
	ctx->body = ctx->outer_body;
	ctx->local_vars = ctx->outer_local_vars;
	ctx->outer_body = NULL;
	ctx->outer_local_vars = NULL;
	ctx->cur_func = saved_func;
	ctx->cur_func_id = saved_func_id;
	ctx->func_has_return = saved_has_return;

	// Register after body gen, so that without a prototype recursion is rejected as
	// undeclared (cspv_check_functions catches it through one).
	if (proto) {
		proto->prototype = false;
		proto->line = line;
		afree(ctx->tmp_param_types);
		afree(ctx->tmp_param_quals);
	} else {
		cspv_symbol* sym = (cspv_symbol*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_symbol));
		memset(sym, 0, sizeof(*sym));
		sym->kind = CSPV_SYM_FUNC;
		sym->name = name;
		sym->type = ret;
		sym->id = fid;
		sym->params = ctx->tmp_param_types;
		sym->param_quals = ctx->tmp_param_quals;
		ctx->tmp_param_types = NULL;
		ctx->tmp_param_quals = NULL;
		sym->next_overload = head;
		sym->line = line;
		map_set(ctx->functions, (uint64_t)(uintptr_t)name, sym);
	}

	if (name == g_cspv_kw.kw_main) {
		if (ret != ctx->t_void || asize(params) != 0) cspv_errorf(ctx, line, "main must be 'void main()'");
		ctx->entry_func_id = fid;
	}
	afree(ctx->tmp_param_ids);

	{
		int n = (int)asize(params);
		cspv_decl* d = cspv_record_decl(ctx, CSPV_D_FUNC, line);
		d->type = ret;
		d->name = name;
		d->num_params = n;
		if (n) {
			d->params = (cspv_param*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_param) * n);
			memcpy(d->params, params, sizeof(cspv_param) * n);
		}
		d->body = body;
	}
}

//--------------------------------------------------------------------------------------------------
// Global declarations.

// std140 layout rules for the supported uniform block member types.
static void cspv_std140_layout(cspv_ctx* ctx, cspv_type* t, int line, int* align, int* size)
{
	switch (t->kind) {
	case CSPV_T_FLOAT: case CSPV_T_INT: case CSPV_T_UINT:
		*align = 4; *size = 4;
		return;
	case CSPV_T_VEC:
		if (t->cols == 2) { *align = 8; *size = 8; }
		else if (t->cols == 3) { *align = 16; *size = 12; }
		else { *align = 16; *size = 16; }
		return;
	case CSPV_T_MAT:
		// Column-major with vec4-aligned columns (std140).
		*align = 16;
		*size = t->cols * 16;
		return;
	case CSPV_T_ARRAY:
		// Sized block arrays (vec4/mat4 elements, enforced at parse): the stride is
		// the element's own size, so std140 and std430 agree and match every backend.
		cspv_std140_layout(ctx, t->elem, line, align, size);
		*align = 16;
		*size = *size * t->cols;
		return;
	default:
		cspv_errorf(ctx, line, "type '%s' is not supported in uniform blocks yet", cspv_type_name(t));
	}
}

// std430 layout for buffer-block member types (scalars, vectors, and structs of
// those). Struct alignment is the max member alignment; size rounds up to it.
static void cspv_std430_layout(cspv_ctx* ctx, cspv_type* t, int line, int* align, int* size)
{
	switch (t->kind) {
	case CSPV_T_FLOAT: case CSPV_T_INT: case CSPV_T_UINT:
		*align = 4; *size = 4;
		return;
	case CSPV_T_VEC:
		if (t->cols == 2) { *align = 8; *size = 8; }
		else if (t->cols == 3) { *align = 16; *size = 12; }
		else { *align = 16; *size = 16; }
		return;
	case CSPV_T_STRUCT: {
		int max_align = 4;
		int offset = 0;
		for (int i = 0; i < (int)asize(t->field_types); i++) {
			int fa = 0, fs = 0;
			cspv_std430_layout(ctx, t->field_types[i], line, &fa, &fs);
			offset = (offset + fa - 1) / fa * fa + fs;
			if (fa > max_align) max_align = fa;
		}
		*align = max_align;
		*size = (offset + max_align - 1) / max_align * max_align;
		return;
	}
	case CSPV_T_ARRAY:
		// Sized block arrays: vec4/mat4 elements only (see the uniform-block parser),
		// where std430 and std140 strides coincide.
		cspv_std430_layout(ctx, t->elem, line, align, size);
		*align = 16;
		*size = *size * t->cols;
		return;
	default:
		cspv_errorf(ctx, line, "type '%s' is not supported in buffer blocks", cspv_type_name(t));
	}
}

// Laid-out spirv struct type for buffer-block interiors: same fields as the plain
// struct, plus std430 Offset decorations. Distinct from the plain type because
// offset-decorated types may not be used in Function storage.
static uint32_t cspv_laid_struct_tid(cspv_ctx* ctx, cspv_type* t, int line)
{
	uint32_t* found = map_get_ptr(ctx->laid_struct_tids, (uint64_t)(uintptr_t)t);
	if (found) return *found;

	uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 1 + asize(t->field_types));
	int n = 0;
	uint32_t id = cspv_new_id(ctx);
	w[n++] = id;
	for (int i = 0; i < (int)asize(t->field_types); i++) {
		cspv_type* ft = t->field_types[i];
		if (!cspv_is_scalar(ft) && !cspv_is_vector(ft)) {
			cspv_errorf(ctx, line, "buffer-block struct fields must be scalars or vectors ('%s.%s')", t->name, t->field_names[i]);
		}
		w[n++] = cspv_type_id(ctx, ft);
	}
	cspv_emit(&ctx->globals, CSpvOpTypeStruct, w, n);

	int offset = 0;
	for (int i = 0; i < (int)asize(t->field_types); i++) {
		int fa = 0, fs = 0;
		cspv_std430_layout(ctx, t->field_types[i], line, &fa, &fs);
		offset = (offset + fa - 1) / fa * fa;
		uint32_t deco[4] = { id, (uint32_t)i, CSpvDecorationOffset, (uint32_t)offset };
		cspv_emit(&ctx->decos, CSpvOpMemberDecorate, deco, 4);
		uint32_t mn[2] = { id, (uint32_t)i };
		cspv_emit_str(&ctx->names, CSpvOpMemberName, mn, 2, t->field_names[i]);
		offset += fs;
	}
	cspv_name_id(ctx, id, t->name);

	map_set(ctx->laid_struct_tids, (uint64_t)(uintptr_t)t, id);
	return id;
}

// Runtime array of a laid-out struct (SSBO tails), with its std430 ArrayStride.
static uint32_t cspv_laid_runtime_array_tid(cspv_ctx* ctx, cspv_type* elem, int line)
{
	uint32_t* found = map_get_ptr(ctx->laid_array_tids, (uint64_t)(uintptr_t)elem);
	if (found) return *found;
	uint32_t elem_tid = cspv_laid_struct_tid(ctx, elem, line);
	int align = 0, stride = 0;
	cspv_std430_layout(ctx, elem, line, &align, &stride);
	uint32_t id = cspv_new_id(ctx);
	cspv_emit2(&ctx->globals, CSpvOpTypeRuntimeArray, id, elem_tid);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, id, CSpvDecorationArrayStride, (uint32_t)stride);
	map_set(ctx->laid_array_tids, (uint64_t)(uintptr_t)elem, id);
	map_set(ctx->laid_elem_tids, id, elem_tid);
	return id;
}

// Sized array block member (vec4/mat4 elements), with its ArrayStride decoration. A
// distinct id from the canonical array type: the same (elem, len) can also appear as a
// function-local array, where stride decorations are forbidden. Cached in laid_array_tids
// keyed by the array type itself -- runtime arrays key by element type, so the two key
// spaces never collide.
static uint32_t cspv_laid_sized_array_tid(cspv_ctx* ctx, cspv_type* arr, int line)
{
	uint32_t* found = map_get_ptr(ctx->laid_array_tids, (uint64_t)(uintptr_t)arr);
	if (found) return *found;
	uint32_t elem_tid = cspv_type_id(ctx, arr->elem);
	int align = 0, stride = 0;
	cspv_std140_layout(ctx, arr->elem, line, &align, &stride);
	uint32_t len = cspv_const_scalar(ctx, ctx->t_uint, (uint32_t)arr->cols);
	uint32_t id = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpTypeArray, id, elem_tid, len);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, id, CSpvDecorationArrayStride, (uint32_t)stride);
	map_set(ctx->laid_array_tids, (uint64_t)(uintptr_t)arr, id);
	map_set(ctx->laid_elem_tids, id, elem_tid);
	return id;
}

static void cspv_gen_global_inout(cspv_ctx* ctx, cspv_layout* layout, bool is_input, bool flat, cspv_type* type, const char* name, int line)
{
	if (layout->location < 0) {
		cspv_errorf(ctx, line, "'%s' requires an explicit layout(location = N)", name);
	}
	int storage = is_input ? CSpvStorageInput : CSpvStorageOutput;
	uint32_t var = cspv_new_id(ctx);
	uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, storage);
	cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, (uint32_t)storage);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationLocation, (uint32_t)layout->location);
	// Integer varyings must interpolate flat. Decorate them implicitly on both the
	// vertex-output and fragment-input sides (vertex *inputs* are attributes and
	// must not be decorated) so downstream consumers -- Vulkan validation and the
	// GLSL ES output -- see correct decorations without any runtime fixups.
	bool integer_varying = cspv_elem_type(type)->kind != CSPV_T_FLOAT &&
		((is_input && ctx->stage == CSPV_STAGE_FRAGMENT) ||
		 (!is_input && ctx->stage == CSPV_STAGE_VERTEX));
	if (flat || integer_varying) {
		cspv_emit2(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationFlat);
	}
	cspv_name_id(ctx, var, name);
	cspv_add_symbol(ctx, name, CSPV_SYM_VAR, type, var, storage, line);
	apush(ctx->interface_ids, var);

	if (is_input && ctx->stage == CSPV_STAGE_VERTEX) {
		CSPV_ReflectionInput ri;
		ri.name = name;
		ri.location = layout->location;
		ri.type = cspv_reflect_type(type);
		apush(ctx->reflection.inputs, ri);
	}

	cspv_decl* d = cspv_record_decl(ctx, CSPV_D_INOUT, line);
	d->type = type;
	d->name = name;
	d->is_input = is_input;
	d->flat = flat || integer_varying;
	d->location = layout->location;
}

// Shared generator for uniform (std140, Uniform storage) and buffer (std430,
// StorageBuffer storage) blocks. Buffer blocks may end with a runtime array member.
static void cspv_gen_uniform_block(cspv_ctx* ctx, cspv_layout* layout, const char* block_name, bool is_buffer, bool readonly, int line)
{
	if (layout->set < 0 || layout->binding < 0) {
		cspv_errorf(ctx, line, "%s block '%s' requires layout(set = N, binding = M)", is_buffer ? "buffer" : "uniform", block_name);
	}

	cspv_expect_punct(ctx, '{');
	while (!cspv_is_punct(ctx, '}')) {
		int mline = ctx->tok.line;
		cspv_type* mtype = cspv_parse_type(ctx);
		const char* mname = cspv_expect_any_ident(ctx);
		// `type name[];` declares a runtime array (buffer blocks only, last member).
		if (cspv_accept_punct(ctx, '[')) {
			if (cspv_accept_punct(ctx, ']')) {
				if (!is_buffer) cspv_errorf(ctx, mline, "runtime arrays are only allowed in buffer blocks");
				if (mtype->kind != CSPV_T_FLOAT && mtype->kind != CSPV_T_INT && mtype->kind != CSPV_T_UINT &&
				    mtype->kind != CSPV_T_VEC && mtype->kind != CSPV_T_STRUCT) {
					cspv_errorf(ctx, mline, "runtime array elements must be scalars, vectors, or structs");
				}
				mtype = cspv_array_type(ctx, mtype, -1);
			} else {
				// `type name[N];` -- a sized array member (bone palettes and friends).
				// Elements are vec4s or mat4s only: std140 pads every element out to 16
				// bytes anyway, and this exact set keeps the native array stride identical
				// across all four backends (SPIR-V, GLSL-ES, HLSL cbuffers, MSL) with no
				// padding games. Widen a float[] to a vec4[] and index .x/.y/.z/.w.
				cspv_expr* size_expr = cspv_parse_assign(ctx);
				cspv_type* st = NULL;
				uint32_t bits = 0;
				cspv_const_fold_scalar(ctx, size_expr, &st, &bits);
				if (st->kind != CSPV_T_INT && st->kind != CSPV_T_UINT) {
					cspv_errorf(ctx, mline, "array size must be an integer constant expression");
				}
				int alen = (int)(int32_t)bits;
				if (alen <= 0) cspv_errorf(ctx, mline, "array size must be positive");
				cspv_expect_punct(ctx, ']');
				bool vec4ish = mtype->kind == CSPV_T_VEC && mtype->cols == 4;
				bool mat4ish = mtype->kind == CSPV_T_MAT && mtype->cols == 4 && mtype->rows == 4;
				if (!vec4ish && !mat4ish) {
					cspv_errorf(ctx, mline, "sized array block members must have vec4, ivec4, uvec4, or mat4 elements");
				}
				mtype = cspv_array_type(ctx, mtype, alen);
			}
		}
		if (mtype->kind == CSPV_T_STRUCT && !is_buffer) {
			cspv_errorf(ctx, mline, "struct members are only supported in buffer blocks");
		}
		cspv_expect_punct(ctx, ';');
		if (asize(ctx->tmp_member_types) && alast(ctx->tmp_member_types)->kind == CSPV_T_ARRAY && alast(ctx->tmp_member_types)->cols == -1) {
			cspv_errorf(ctx, mline, "a runtime array must be the last member of its block");
		}
		apush(ctx->tmp_member_types, mtype);
		apush(ctx->tmp_member_names, mname);
		apush(ctx->tmp_member_lines, mline);
	}
	cspv_advance(ctx); // '}'
	// The lists are complete, and stay the context's to free.
	cspv_type** member_types = ctx->tmp_member_types;
	const char** member_names = ctx->tmp_member_names;
	int* member_lines = ctx->tmp_member_lines;
	// Optional instance name: members are then accessed as `instance.member`
	// instead of as bare names.
	const char* instance_name = NULL;
	if (ctx->tok.kind == CSPV_TOK_IDENT) {
		instance_name = ctx->tok.ident;
		cspv_advance(ctx);
	}
	cspv_expect_punct(ctx, ';');

	if (asize(member_types) == 0) cspv_errorf(ctx, line, "%s block '%s' is empty", is_buffer ? "buffer" : "uniform", block_name);

	// Struct type (aggregate types are not deduped; each block gets its own).
	// Struct-typed members and runtime arrays of structs use laid-out (std430
	// offset-decorated) interior types.
	int num_members = (int)asize(member_types);
	uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 1 + num_members); // Struct id, member types.
	uint32_t* member_tids = w + 1;
	for (int i = 0; i < num_members; i++) {
		cspv_type* mt = member_types[i];
		if (mt->kind == CSPV_T_STRUCT) {
			member_tids[i] = cspv_laid_struct_tid(ctx, mt, member_lines[i]);
		} else if (mt->kind == CSPV_T_ARRAY && mt->cols == -1 && mt->elem->kind == CSPV_T_STRUCT) {
			member_tids[i] = cspv_laid_runtime_array_tid(ctx, mt->elem, member_lines[i]);
		} else if (mt->kind == CSPV_T_ARRAY && mt->cols >= 0) {
			member_tids[i] = cspv_laid_sized_array_tid(ctx, mt, member_lines[i]);
		} else {
			member_tids[i] = cspv_type_id(ctx, mt);
		}
	}
	uint32_t struct_id = cspv_new_id(ctx);
	w[0] = struct_id;
	cspv_emit(&ctx->globals, CSpvOpTypeStruct, w, 1 + num_members);

	// Offsets: std140 for uniform blocks, std430 for buffer blocks. For the types
	// allowed here the only difference is that std430 does not round array/struct
	// strides up to 16, which cspv_std140_layout's supported set never triggers --
	// except runtime arrays, which are handled explicitly.
	int offset = 0;
	int first_member = (int)asize(ctx->reflection.uniform_members);
	for (int i = 0; i < (int)asize(member_types); i++) {
		int align = 0, size = 0;
		if (member_types[i]->kind == CSPV_T_ARRAY && member_types[i]->cols == -1) {
			int elem_size = 0;
			cspv_std430_layout(ctx, member_types[i]->elem, member_lines[i], &align, &elem_size);
			size = 0; // Runtime-sized; nothing follows (enforced above).
		} else if (is_buffer) {
			cspv_std430_layout(ctx, member_types[i], member_lines[i], &align, &size);
		} else {
			cspv_std140_layout(ctx, member_types[i], member_lines[i], &align, &size);
		}
		offset = (offset + align - 1) / align * align;
		if (!is_buffer) {
			CSPV_ReflectionMember rm;
			rm.name = member_names[i];
			if (member_types[i]->kind == CSPV_T_ARRAY && member_types[i]->cols >= 0) {
				rm.type = cspv_reflect_type(member_types[i]->elem);
				rm.array_length = member_types[i]->cols;
			} else {
				rm.type = cspv_reflect_type(member_types[i]);
				rm.array_length = 1;
			}
			rm.offset = offset;
			apush(ctx->reflection.uniform_members, rm);
		}
		uint32_t deco[4] = { struct_id, (uint32_t)i, CSpvDecorationOffset, (uint32_t)offset };
		cspv_emit(&ctx->decos, CSpvOpMemberDecorate, deco, 4);
		// Matrix layout decorations sit on the struct member and reach through arrays.
		cspv_type* deco_mt = member_types[i]->kind == CSPV_T_ARRAY && member_types[i]->cols >= 0
			? member_types[i]->elem : member_types[i];
		if (deco_mt->kind == CSPV_T_MAT) {
			uint32_t cm[3] = { struct_id, (uint32_t)i, CSpvDecorationColMajor };
			cspv_emit(&ctx->decos, CSpvOpMemberDecorate, cm, 3);
			uint32_t ms[4] = { struct_id, (uint32_t)i, CSpvDecorationMatrixStride, 16 };
			cspv_emit(&ctx->decos, CSpvOpMemberDecorate, ms, 4);
		}
		uint32_t mn[2] = { struct_id, (uint32_t)i };
		cspv_emit_str(&ctx->names, CSpvOpMemberName, mn, 2, member_names[i]);
		offset += size;
	}
	cspv_emit2(&ctx->decos, CSpvOpDecorate, struct_id, CSpvDecorationBlock);
	cspv_name_id(ctx, struct_id, block_name);
	if (is_buffer && readonly) {
		for (int i = 0; i < (int)asize(member_types); i++) {
			uint32_t nw[3] = { struct_id, (uint32_t)i, CSpvDecorationNonWritable };
			cspv_emit(&ctx->decos, CSpvOpMemberDecorate, nw, 3);
		}
	}

	// Variable.
	int storage = is_buffer ? CSpvStorageStorageBuffer : CSpvStorageUniform;
	uint32_t ptr_id = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpTypePointer, ptr_id, (uint32_t)storage, struct_id);
	uint32_t var = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_id, var, (uint32_t)storage);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationDescriptorSet, (uint32_t)layout->set);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationBinding, (uint32_t)layout->binding);

	if (instance_name) {
		// Named instance: register one symbol whose type is a struct view of the
		// block; field access reuses the regular struct AccessChain path. Sized array
		// members would need laid types threaded through that path -- defer until asked.
		for (int i = 0; i < (int)asize(member_types); i++) {
			if (member_types[i]->kind == CSPV_T_ARRAY && member_types[i]->cols >= 0) {
				cspv_errorf(ctx, member_lines[i], "sized array members are not supported in named block instances yet");
			}
		}
		cspv_type* view = (cspv_type*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_type));
		memset(view, 0, sizeof(*view));
		view->kind = CSPV_T_STRUCT;
		view->name = block_name;
		apush(ctx->types_with_fields, view);
		for (int i = 0; i < (int)asize(member_types); i++) {
			apush(view->field_names, member_names[i]);
			apush(view->field_types, member_types[i]);
		}
		// The struct's spirv id must be the block's laid-out struct, not a fresh one.
		map_set(ctx->type_ids, (uint64_t)(uintptr_t)view, struct_id);
		cspv_symbol* sym = cspv_add_symbol(ctx, instance_name, CSPV_SYM_VAR, view, var, storage, line);
		(void)sym;
	} else {
		// Anonymous: members resolve as bare names at global scope.
		for (int i = 0; i < (int)asize(member_types); i++) {
			cspv_symbol* sym = cspv_add_symbol(ctx, member_names[i], CSPV_SYM_BLOCK_MEMBER, member_types[i], var, storage, member_lines[i]);
			sym->member_index = i;
			cspv_type* mt = member_types[i];
			bool laid = mt->kind == CSPV_T_STRUCT || (mt->kind == CSPV_T_ARRAY && mt->cols == -1 && mt->elem->kind == CSPV_T_STRUCT)
				|| (mt->kind == CSPV_T_ARRAY && mt->cols >= 0);
			sym->laid_tid = laid ? member_tids[i] : 0;
		}
	}

	if (is_buffer) {
		CSPV_ReflectionResource res;
		res.name = block_name;
		res.set = layout->set;
		res.binding = layout->binding;
		res.readonly = readonly;
		apush(ctx->reflection.storage_buffers, res);
	} else {
		CSPV_ReflectionBlock rb;
		rb.name = block_name;
		rb.set = layout->set;
		rb.binding = layout->binding;
		rb.size = (offset + 15) / 16 * 16; // Round to vec4, matching std140 block sizing.
		rb.num_members = (int)asize(member_types);
		rb.first_member = first_member;
		apush(ctx->reflection.uniform_blocks, rb);
	}

	{
		int n = (int)asize(member_types);
		cspv_decl* d = cspv_record_decl(ctx, CSPV_D_BLOCK, line);
		d->name = block_name;
		d->set = layout->set;
		d->binding = layout->binding;
		d->readonly = readonly;
		d->is_buffer = is_buffer;
		d->instance_name = instance_name;
		d->num_members = n;
		d->member_types = (cspv_type**)cspv_arena_alloc(&ctx->arena, sizeof(cspv_type*) * n);
		d->member_names = (const char**)cspv_arena_alloc(&ctx->arena, sizeof(const char*) * n);
		memcpy(d->member_types, member_types, sizeof(cspv_type*) * n);
		memcpy(d->member_names, member_names, sizeof(const char*) * n);
	}

	afree(ctx->tmp_member_types);
	afree(ctx->tmp_member_names);
	afree(ctx->tmp_member_lines);
}

static void cspv_gen_uniform_opaque(cspv_ctx* ctx, cspv_layout* layout, cspv_type* type, const char* name, bool readonly, bool writeonly, int line)
{
	if (type->kind == CSPV_T_IMAGE2D) {
		if (layout->format < 0) cspv_errorf(ctx, line, "image '%s' requires a format layout qualifier (e.g. rgba8)", name);
		int f = layout->format;
		bool uint_format = f == 32 || f == 33;
		if (type->elem && type->elem->kind == CSPV_T_UINT && !uint_format) {
			cspv_errorf(ctx, line, "uimage2D '%s' needs an unsigned integer format (r32ui or rgba8ui)", name);
		}
		if (type->elem && type->elem->kind == CSPV_T_INT) {
			cspv_errorf(ctx, line, "iimage2D '%s' needs a signed integer format, which this dialect does not have; use uimage2D with r32ui or rgba8ui", name);
		}
		if (!readonly && (f == 6 || f == 7 || f == 9 || f == 13 || f == 15)) ctx->needs_extended_formats = true;
		// Resolve the formatless placeholder to the canonical per-dim, per-format,
		// per-access type.
		uint64_t key = (uint64_t)(type->rows * 2 + readonly) << 32 | (uint32_t)f;
		cspv_type* found = map_get(ctx->image_types, key);
		if (!found) {
			found = cspv_make_type(ctx, CSPV_T_IMAGE2D, NULL, f, type->rows);
			found->readonly = readonly;
			map_set(ctx->image_types, key, found);
		}
		type = found;
	} else if (type->kind != CSPV_T_SAMPLER2D) {
		cspv_errorf(ctx, line, "uniforms outside blocks must be opaque types (sampler2D, image2D, image3D, uimage2D); put '%s' in a uniform block", name);
	}
	if (layout->set < 0 || layout->binding < 0) {
		cspv_errorf(ctx, line, "'%s' requires layout(set = N, binding = M)", name);
	}
	uint32_t var = cspv_new_id(ctx);
	uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, CSpvStorageUniformConstant);
	cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStorageUniformConstant);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationDescriptorSet, (uint32_t)layout->set);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationBinding, (uint32_t)layout->binding);
	if (writeonly) cspv_emit2(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationNonReadable);
	cspv_name_id(ctx, var, name);
	cspv_add_symbol(ctx, name, CSPV_SYM_VAR, type, var, CSpvStorageUniformConstant, line);

	CSPV_ReflectionResource res;
	res.name = name;
	res.set = layout->set;
	res.binding = layout->binding;
	res.readonly = readonly;
	if (type->kind == CSPV_T_SAMPLER2D) apush(ctx->reflection.samplers, res);
	else apush(ctx->reflection.storage_images, res);

	cspv_decl* d = cspv_record_decl(ctx, CSPV_D_OPAQUE, line);
	d->type = type;
	d->name = name;
	d->set = layout->set;
	d->binding = layout->binding;
	d->readonly = readonly;
	d->writeonly = writeonly;
}

//--------------------------------------------------------------------------------------------------
// Constant expression evaluation (for global initializers).

// Fold a constant scalar expression. Returns the value as (type, bits).
static void cspv_const_fold_scalar(cspv_ctx* ctx, cspv_expr* e, cspv_type** out_type, uint32_t* out_bits)
{
	switch (e->kind) {
	case CSPV_E_FLOAT_LIT: {
		float f = (float)e->u.fval;
		*out_type = ctx->t_float;
		memcpy(out_bits, &f, 4);
		return;
	}
	case CSPV_E_INT_LIT:
		*out_type = ctx->t_int;
		*out_bits = (uint32_t)(int32_t)e->u.ival;
		return;
	case CSPV_E_UINT_LIT:
		*out_type = ctx->t_uint;
		*out_bits = (uint32_t)e->u.ival;
		return;
	case CSPV_E_BOOL_LIT:
		*out_type = ctx->t_bool;
		*out_bits = e->u.bval ? 1 : 0;
		return;
	case CSPV_E_UNARY: {
		if (e->u.un.op != '-' && e->u.un.op != '~') break;
		cspv_type* t = NULL;
		uint32_t bits = 0;
		cspv_const_fold_scalar(ctx, e->u.un.e, &t, &bits);
		if (e->u.un.op == '~') {
			if (t != ctx->t_int && t != ctx->t_uint) cspv_errorf(ctx, e->line, "'~' requires integer operands");
			bits = ~bits;
		} else if (t == ctx->t_float) {
			float f;
			memcpy(&f, &bits, 4);
			f = -f;
			memcpy(&bits, &f, 4);
		} else {
			bits = (uint32_t)(-(int32_t)bits);
		}
		*out_type = t;
		*out_bits = bits;
		return;
	}
	case CSPV_E_REF: {
		// const global scalars fold to their value.
		cspv_symbol* sym = cspv_find_symbol(ctx, e->u.name);
		if (sym && sym->has_const_value) {
			*out_type = sym->type;
			*out_bits = sym->const_bits;
			return;
		}
		break;
	}
	case CSPV_E_BINARY: {
		int op = e->u.bin.op;
		bool int_only = op == '%' || op == CSPV_P_SHL || op == CSPV_P_SHR || op == '&' || op == '|' || op == '^';
		if (op != '+' && op != '-' && op != '*' && op != '/' && !int_only) break;
		cspv_type* lt = NULL;
		cspv_type* rt = NULL;
		uint32_t lb = 0;
		uint32_t rb = 0;
		cspv_const_fold_scalar(ctx, e->u.bin.l, &lt, &lb);
		cspv_const_fold_scalar(ctx, e->u.bin.r, &rt, &rb);
		if (lt == ctx->t_float || rt == ctx->t_float) {
			if (int_only) cspv_errorf(ctx, e->line, "integer operator on float constants");
			float a = lt == ctx->t_float ? 0 : (float)(int32_t)lb;
			float b = rt == ctx->t_float ? 0 : (float)(int32_t)rb;
			if (lt == ctx->t_float) memcpy(&a, &lb, 4);
			if (rt == ctx->t_float) memcpy(&b, &rb, 4);
			float r = op == '+' ? a + b : op == '-' ? a - b : op == '*' ? a * b : (b != 0 ? a / b : 0);
			*out_type = ctx->t_float;
			memcpy(out_bits, &r, 4);
		} else {
			if (lt == ctx->t_bool || rt == ctx->t_bool) cspv_errorf(ctx, e->line, "invalid operands in a constant expression");
			if ((op == '/' || op == '%') && rb == 0) cspv_errorf(ctx, e->line, "division by zero in a constant expression");
			// A shift has its left operand's type; the other operators are uint if either
			// operand is. Arithmetic wraps, as on the GPU.
			bool shift = op == CSPV_P_SHL || op == CSPV_P_SHR;
			bool u = shift ? lt == ctx->t_uint : lt == ctx->t_uint || rt == ctx->t_uint;
			int32_t a = (int32_t)lb;
			int32_t b = (int32_t)rb;
			uint32_t r = 0;
			switch (op) {
			case '+': r = lb + rb; break;
			case '-': r = lb - rb; break;
			case '*': r = lb * rb; break;
			case '/': r = u ? lb / rb : b == -1 ? 0u - lb : (uint32_t)(a / b); break;
			case '%': r = u ? lb % rb : b == -1 ? 0u : (uint32_t)(a % b); break;
			case '&': r = lb & rb; break;
			case '|': r = lb | rb; break;
			case '^': r = lb ^ rb; break;
			case CSPV_P_SHL: r = lb << (rb & 31); break;
			case CSPV_P_SHR: r = u ? lb >> (rb & 31) : (uint32_t)(a >> (rb & 31)); break;
			}
			*out_type = u ? ctx->t_uint : ctx->t_int;
			*out_bits = r;
		}
		return;
	}
	default:
		break;
	}
	cspv_errorf(ctx, e->line, "expected a constant expression");
}

// Convert a folded scalar constant to a wanted scalar type at fold time.
static uint32_t cspv_const_scalar_as(cspv_ctx* ctx, cspv_type* t, uint32_t bits, cspv_type* want, int line)
{
	if (t != want) {
		if (t == ctx->t_int && want == ctx->t_float) {
			float f = (float)(int32_t)bits;
			memcpy(&bits, &f, 4);
		} else if (t == ctx->t_uint && want == ctx->t_float) {
			float f = (float)bits;
			memcpy(&bits, &f, 4);
		} else if ((t == ctx->t_int && want == ctx->t_uint) || (t == ctx->t_uint && want == ctx->t_int)) {
			// Bits carry over.
		} else {
			cspv_errorf(ctx, line, "cannot convert constant to '%s'", cspv_type_name(want));
		}
	}
	return cspv_const_scalar(ctx, want, bits);
}

// Evaluate a constant expression of the given type, returning a constant id
// (OpConstant / OpConstantComposite). Supports scalars, vectors, and arrays.
static uint32_t cspv_const_expr(cspv_ctx* ctx, cspv_expr* e, cspv_type* want)
{
	if (cspv_is_scalar(want)) {
		cspv_type* t = NULL;
		uint32_t bits = 0;
		cspv_const_fold_scalar(ctx, e, &t, &bits);
		return cspv_const_scalar_as(ctx, t, bits, want, e->line);
	}

	if (want->kind == CSPV_T_VEC) {
		if (e->kind != CSPV_E_CALL || cspv_lookup_type(ctx, e->u.call.name) != want) {
			cspv_errorf(ctx, e->line, "constant '%s' initializers must be written as constructors", cspv_type_name(want));
		}
		int argc = (int)asize(e->u.call.args);
		uint32_t comps[4];
		int n = 0;
		if (argc == 1) {
			// Splat.
			uint32_t c = cspv_const_expr(ctx, e->u.call.args[0], want->elem);
			for (int i = 0; i < want->cols; i++) comps[n++] = c;
		} else {
			for (int i = 0; i < argc; i++) {
				if (n >= want->cols) cspv_errorf(ctx, e->line, "too many components");
				comps[n++] = cspv_const_expr(ctx, e->u.call.args[i], want->elem);
			}
			if (n != want->cols) cspv_errorf(ctx, e->line, "wrong number of components for '%s'", cspv_type_name(want));
		}
		uint32_t w[2 + 4];
		int c = 0;
		uint32_t id = cspv_new_id(ctx);
		w[c++] = cspv_type_id(ctx, want);
		w[c++] = id;
		for (int i = 0; i < n; i++) w[c++] = comps[i];
		cspv_emit(&ctx->globals, CSpvOpConstantComposite, w, c);
		return id;
	}

	if (want->kind == CSPV_T_ARRAY) {
		if (e->kind != CSPV_E_CALL || e->u.call.array_size == -1) {
			cspv_errorf(ctx, e->line, "constant array initializers must use the T[](...) constructor form");
		}
		int argc = (int)asize(e->u.call.args);
		if (argc != want->cols) cspv_errorf(ctx, e->line, "array constructor expects %d element(s), got %d", want->cols, argc);
		uint32_t* w = CSPV_SCRATCH(ctx, uint32_t, 2 + argc);
		int n = 0;
		uint32_t id = cspv_new_id(ctx);
		w[n++] = cspv_type_id(ctx, want);
		w[n++] = id;
		for (int i = 0; i < argc; i++) {
			w[n++] = cspv_const_expr(ctx, e->u.call.args[i], want->elem);
		}
		cspv_emit(&ctx->globals, CSpvOpConstantComposite, w, n);
		return id;
	}

	cspv_errorf(ctx, e->line, "unsupported constant initializer type '%s'", cspv_type_name(want));
	return 0;
}

//--------------------------------------------------------------------------------------------------
// Struct declarations and global variables.

static void cspv_gen_struct_decl(cspv_ctx* ctx)
{
	int line = ctx->tok.line;
	const char* name = cspv_expect_any_ident(ctx);
	if (cspv_lookup_type(ctx, name)) cspv_errorf(ctx, line, "redefinition of type '%s'", name);

	cspv_type* t = (cspv_type*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_type));
	memset(t, 0, sizeof(*t));
	t->kind = CSPV_T_STRUCT;
	t->name = name;
	apush(ctx->types_with_fields, t);

	cspv_expect_punct(ctx, '{');
	while (!cspv_is_punct(ctx, '}')) {
		if (ctx->tok.kind == CSPV_TOK_EOF) cspv_errorf(ctx, ctx->tok.line, "unexpected end of file inside struct");
		cspv_type* base_ft = cspv_parse_type(ctx);
		base_ft = cspv_parse_array_suffix(ctx, base_ft);
		// Multiple declarators share the base type: `vec2 a, b, c;`.
		do {
			const char* fname = cspv_expect_any_ident(ctx);
			cspv_type* ft = cspv_parse_array_suffix(ctx, base_ft);
			apush(t->field_names, fname);
			apush(t->field_types, ft);
		} while (cspv_accept_punct(ctx, ','));
		cspv_expect_punct(ctx, ';');
	}
	cspv_advance(ctx); // '}'
	cspv_expect_punct(ctx, ';');

	if (asize(t->field_types) == 0) cspv_errorf(ctx, line, "struct '%s' has no fields", name);
	map_set(ctx->type_names, (uint64_t)(uintptr_t)name, t);

	cspv_decl* d = cspv_record_decl(ctx, CSPV_D_STRUCT, line);
	d->type = t;
	d->name = name;
}

static void cspv_gen_global_var(cspv_ctx* ctx, bool is_const, cspv_type* type, const char* name, int line)
{
	type = cspv_parse_array_suffix(ctx, type);
	uint32_t init_id = 0;
	bool folded = false;
	uint32_t folded_bits = 0;
	cspv_expr* init_expr = NULL;
	if (cspv_accept_punct(ctx, '=')) {
		cspv_expr* init = cspv_parse_assign(ctx);
		init_expr = init;
		if (is_const && cspv_is_scalar(type)) {
			// Fold const scalars so they can participate in later constant
			// expressions (array sizes, other const initializers).
			cspv_type* t = NULL;
			uint32_t bits = 0;
			cspv_const_fold_scalar(ctx, init, &t, &bits);
			init_id = cspv_const_scalar_as(ctx, t, bits, type, line);
			// Re-fold the conversion for the recorded value.
			folded = true;
			if (t == type) folded_bits = bits;
			else if (t == ctx->t_int && type == ctx->t_float) { float f = (float)(int32_t)bits; memcpy(&folded_bits, &f, 4); }
			else if (t == ctx->t_uint && type == ctx->t_float) { float f = (float)bits; memcpy(&folded_bits, &f, 4); }
			else folded_bits = bits;
		} else {
			init_id = cspv_const_expr(ctx, init, type);
		}
	} else if (is_const) {
		cspv_errorf(ctx, line, "const '%s' requires an initializer", name);
	}
	cspv_expect_punct(ctx, ';');

	uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, CSpvStoragePrivate);
	uint32_t var = cspv_new_id(ctx);
	if (init_id) {
		cspv_emit4(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStoragePrivate, init_id);
	} else {
		cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStoragePrivate);
	}
	cspv_name_id(ctx, var, name);
	cspv_symbol* sym = cspv_add_symbol(ctx, name, CSPV_SYM_VAR, type, var, CSpvStoragePrivate, line);
	sym->has_const_value = folded;
	sym->const_bits = folded_bits;

	cspv_decl* d = cspv_record_decl(ctx, CSPV_D_GLOBAL, line);
	d->type = type;
	d->name = name;
	d->is_const = is_const;
	d->init = init_expr;
}

//--------------------------------------------------------------------------------------------------
// Top-level parse + generate.

static void cspv_gen_top_level(cspv_ctx* ctx)
{
	while (ctx->tok.kind != CSPV_TOK_EOF) {
		if (cspv_accept_punct(ctx, ';')) continue; // Stray semicolon.

		int line = ctx->tok.line;

		if (cspv_accept_ident(ctx, g_cspv_kw.kw_struct)) {
			cspv_gen_struct_decl(ctx);
			continue;
		}
		cspv_layout layout;
		layout.location = layout.set = layout.binding = -1;
		bool has_layout = false;
		bool flat = false;

		// Qualifiers may appear in any order (e.g. `in flat int` and `flat in int`).
		bool is_io = false;
		bool is_input = false;
		bool readonly = false;
		bool writeonly = false;
		for (;;) {
			if (cspv_accept_ident(ctx, g_cspv_kw.kw_layout)) {
				layout = cspv_parse_layout(ctx);
				has_layout = true;
			} else if (cspv_accept_ident(ctx, g_cspv_kw.kw_flat)) {
				flat = true;
			} else if (cspv_accept_ident(ctx, g_cspv_kw.kw_readonly)) {
				readonly = true;
			} else if (cspv_accept_ident(ctx, g_cspv_kw.kw_writeonly)) {
				writeonly = true;
			} else if (cspv_accept_ident(ctx, g_cspv_kw.kw_in)) {
				is_io = true;
				is_input = true;
			} else if (cspv_accept_ident(ctx, g_cspv_kw.kw_out)) {
				is_io = true;
				is_input = false;
			} else {
				break;
			}
		}
		(void)writeonly;

		if (is_io) {
			// `layout(local_size_x = ...) in;` declares the compute workgroup size.
			if (is_input && cspv_accept_punct(ctx, ';')) {
				if (ctx->stage != CSPV_STAGE_COMPUTE) cspv_errorf(ctx, line, "local_size layout requires a compute shader");
				ctx->local_size[0] = layout.local_size[0] > 0 ? layout.local_size[0] : 1;
				ctx->local_size[1] = layout.local_size[1] > 0 ? layout.local_size[1] : 1;
				ctx->local_size[2] = layout.local_size[2] > 0 ? layout.local_size[2] : 1;
				continue;
			}
			cspv_type* type = cspv_parse_type(ctx);
			const char* name = cspv_expect_any_ident(ctx);
			cspv_expect_punct(ctx, ';');
			cspv_gen_global_inout(ctx, &layout, is_input, flat, type, name, line);
			continue;
		}

		if (cspv_accept_ident(ctx, g_cspv_kw.kw_buffer)) {
			const char* block_name = cspv_expect_any_ident(ctx);
			cspv_gen_uniform_block(ctx, &layout, block_name, true, readonly, line);
			continue;
		}

		if (cspv_accept_ident(ctx, g_cspv_kw.kw_uniform)) {
			// `readonly`/`writeonly` may also come between `uniform` and the type.
			for (;;) {
				if (cspv_accept_ident(ctx, g_cspv_kw.kw_readonly)) readonly = true;
				else if (cspv_accept_ident(ctx, g_cspv_kw.kw_writeonly)) writeonly = true;
				else break;
			}
			if (cspv_at_type(ctx)) {
				cspv_type* type = cspv_parse_type(ctx);
				const char* name = cspv_expect_any_ident(ctx);
				cspv_expect_punct(ctx, ';');
				cspv_gen_uniform_opaque(ctx, &layout, type, name, readonly, writeonly, line);
			} else {
				const char* block_name = cspv_expect_any_ident(ctx);
				cspv_gen_uniform_block(ctx, &layout, block_name, false, false, line);
			}
			continue;
		}

		// Compute shared memory: `shared type name;`.
		if (cspv_accept_ident(ctx, g_cspv_kw.kw_shared)) {
			if (ctx->stage != CSPV_STAGE_COMPUTE) cspv_errorf(ctx, line, "'shared' variables require a compute shader");
			cspv_type* type = cspv_parse_type(ctx);
			const char* name = cspv_expect_any_ident(ctx);
			type = cspv_parse_array_suffix(ctx, type);
			cspv_expect_punct(ctx, ';');
			uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, CSpvStorageWorkgroup);
			uint32_t var = cspv_new_id(ctx);
			cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStorageWorkgroup);
			cspv_name_id(ctx, var, name);
			cspv_add_symbol(ctx, name, CSPV_SYM_VAR, type, var, CSpvStorageWorkgroup, line);
			cspv_decl* d = cspv_record_decl(ctx, CSPV_D_SHARED, line);
			d->type = type;
			d->name = name;
			continue;
		}

		if (has_layout || flat) {
			// (is_io handled above; reaching here means qualifiers preceded something
			// that is not an in/out/uniform declaration.)
			cspv_errorf(ctx, line, "layout qualifiers must be followed by 'in', 'out', or 'uniform'");
		}

		// Function definition `type name(params) { ... }` or global variable
		// `[const] type name[N]? = init;`.
		bool is_const = cspv_accept_ident(ctx, g_cspv_kw.kw_const);
		if (!cspv_at_type(ctx) && !cspv_is_ident(ctx, g_cspv_kw.kw_void)) {
			cspv_errorf(ctx, line, "unexpected token at global scope");
		}
		cspv_type* ret = cspv_accept_ident(ctx, g_cspv_kw.kw_void) ? ctx->t_void : cspv_parse_type(ctx);
		const char* name = cspv_expect_any_ident(ctx);
		if (!cspv_is_punct(ctx, '(')) {
			if (ret == ctx->t_void) cspv_errorf(ctx, line, "variables cannot be 'void'");
			cspv_gen_global_var(ctx, is_const, ret, name, line);
			continue;
		}
		if (is_const) cspv_errorf(ctx, line, "'const' is not valid on a function");
		cspv_expect_punct(ctx, '(');
		if (!cspv_is_punct(ctx, ')')) {
			// `void` as an empty parameter list.
			if (cspv_is_ident(ctx, g_cspv_kw.kw_void) && cspv_peek(ctx, 1)->kind == CSPV_TOK_PUNCT && cspv_peek(ctx, 1)->punct == ')') {
				cspv_advance(ctx);
			} else {
				do {
					cspv_param p;
					p.qual = 0;
					if (cspv_accept_ident(ctx, g_cspv_kw.kw_in)) p.qual = 0;
					else if (cspv_accept_ident(ctx, g_cspv_kw.kw_out)) p.qual = 1;
					else if (cspv_accept_ident(ctx, g_cspv_kw.kw_inout)) p.qual = 2;
					p.type = cspv_parse_type(ctx);
					p.type = cspv_parse_array_suffix(ctx, p.type); // `vec2[8] v` form.
					p.name = ctx->tok.kind == CSPV_TOK_IDENT ? cspv_expect_any_ident(ctx) : NULL;
					p.type = cspv_parse_array_suffix(ctx, p.type); // `vec2 v[8]` form.
					apush(ctx->tmp_params, p);
				} while (cspv_accept_punct(ctx, ','));
			}
		}
		cspv_expect_punct(ctx, ')');
		if (cspv_accept_punct(ctx, ';')) {
			cspv_declare_function(ctx, ret, name, ctx->tmp_params, line);
			afree(ctx->tmp_params);
			continue;
		}
		// An unnamed parameter of a definition (it goes unused) still needs a name in every
		// output language.
		for (int i = 0; i < (int)asize(ctx->tmp_params); i++) {
			if (ctx->tmp_params[i].name) continue;
			char unnamed[32];
			snprintf(unnamed, sizeof(unnamed), "cf_param%d", i);
			ctx->tmp_params[i].name = sintern(unnamed);
		}
		cspv_stmt* body = cspv_parse_block(ctx);
		cspv_gen_function(ctx, ret, name, ctx->tmp_params, body, line);
		afree(ctx->tmp_params);
	}
}

//--------------------------------------------------------------------------------------------------
// GLSL ES 3.00 transpiler. Replays the module from the recorded declarations
// (cspv_decl) and the retained, type-stamped statement/expression ASTs. Runs
// after SPIR-V generation, so every reachable expression carries its resolved
// type (rtype) and any implicit conversion codegen applied to it (want).
//
// ES-specific transforms:
//   - ES 3.00 has no 450-style implicit int -> float conversions: explicit
//     conversions are inserted wherever codegen recorded one (`want`), and
//     binary/ternary operands are re-balanced with typed literals or
//     constructor casts.
//   - Varyings drop layout(location) (illegal in ES 3.00) and are renamed to
//     canonical location-keyed names so separately-compiled stages link by name.
//   - gl_VertexIndex/gl_InstanceIndex become gl_VertexID/gl_InstanceID.
//   - The vertex entry point is renamed and wrapped by a main() that applies
//     CF's clip-space conventions -- depth [0,w] -> [-w,w] and a y-flip --
//     matching SPIRV-Cross's FIXUP_DEPTH_CONVENTION + FLIP_VERTEX_Y.
//   - Compute shaders, buffer blocks, and storage images are rejected up
//     front (GLES 3.0 has no support for them).

typedef struct cspv_tp
{
	cspv_ctx* ctx;
	int indent;
	bool hlsl;                        // Dialect: HLSL SM 5.1.
	bool msl;                         // Dialect: MSL 2.x. (Neither set: GLSL ES 3.00.)
	CK_DYNA const char** rename_from; // Interned names.
	CK_DYNA const char** rename_to;
	CK_DYNA const char** shadows;     // Locals/params that suppress renames.
	CK_DYNA int* shadow_marks;        // Scope boundaries into `shadows`.
	// GLSL ES 3.00 SSBO emulation: each registered name is the single runtime-array
	// member of an anonymous readonly buffer block, rewritten at its index sites into
	// a texelFetch through u_{vs,fs}_storage_<slot> (see cspv_emit_glsl300).
	CK_DYNA const char** es_ssbo_names; // Interned member names.
	CK_DYNA int* es_ssbo_slots;
	CK_DYNA cspv_type** es_ssbo_elems;  // vec4-family element type.
	// GLSL ES 3.00 compute (the capture pass, see cspv_emit_glsl300): storage-buffer reads
	// print as cspv_ld_<rank>(i), and each write-site statement (index = position here)
	// prints as a capture gated on u_cspv_site.
	bool es_cs;
	CK_DYNA cspv_stmt** cs_sites;
	// HLSL/MSL: atomics computed ahead of their statements, each into cf_at<id>.
	CK_DYNA cspv_expr** hoisted;
	CK_DYNA int* hoisted_ids;
	int hoist_count;
} cspv_tp;

// HLSL spellings of the CF-GLSL types (samplers/images are declared specially
// at resource/parameter sites and never print as value types).
static const char* cspv_hlsl_type_name(cspv_type* t)
{
	switch (t->kind) {
	case CSPV_T_VOID: return "void";
	case CSPV_T_BOOL: return "bool";
	case CSPV_T_INT: return "int";
	case CSPV_T_UINT: return "uint";
	case CSPV_T_FLOAT: return "float";
	case CSPV_T_STRUCT: return t->name;
	case CSPV_T_MAT:
		switch (t->cols) { case 2: return "float2x2"; case 3: return "float3x3"; default: return "float4x4"; }
	case CSPV_T_VEC:
		switch (t->elem->kind) {
		case CSPV_T_FLOAT: switch (t->cols) { case 2: return "float2"; case 3: return "float3"; default: return "float4"; }
		case CSPV_T_INT:   switch (t->cols) { case 2: return "int2"; case 3: return "int3"; default: return "int4"; }
		case CSPV_T_UINT:  switch (t->cols) { case 2: return "uint2"; case 3: return "uint3"; default: return "uint4"; }
		default:           switch (t->cols) { case 2: return "bool2"; case 3: return "bool3"; default: return "bool4"; }
		}
	default: return "?";
	}
}

static const char* cspv_tp_type_name(cspv_tp* g, cspv_type* t)
{
	// MSL shares HLSL's value-type spellings (float4, float4x4, ...).
	return (g->hlsl || g->msl) ? cspv_hlsl_type_name(t) : cspv_type_name(t);
}

static void cspv_tp_rename(cspv_tp* g, const char* from, const char* to)
{
	apush(g->rename_from, from);
	apush(g->rename_to, to);
}

static void cspv_tp_push_shadows(cspv_tp* g)
{
	apush(g->shadow_marks, (int)asize(g->shadows));
}

static void cspv_tp_pop_shadows(cspv_tp* g)
{
	int mark = apop(g->shadow_marks);
	while ((int)asize(g->shadows) > mark) apop(g->shadows);
}

static const char* cspv_tp_name(cspv_tp* g, const char* name)
{
	for (int i = (int)asize(g->shadows) - 1; i >= 0; i--) {
		if (g->shadows[i] == name) return name;
	}
	for (int i = 0; i < (int)asize(g->rename_from); i++) {
		if (g->rename_from[i] == name) return g->rename_to[i];
	}
	return name;
}

// True when `name` is an emulated storage member visible at this point (interned
// compares; a shadowing local or param suppresses the rewrite like any rename).
static bool cspv_tp_es_ssbo(cspv_tp* g, const char* name, int* slot, cspv_type** elem)
{
	for (int i = (int)asize(g->shadows) - 1; i >= 0; i--) {
		if (g->shadows[i] == name) return false;
	}
	for (int i = 0; i < (int)asize(g->es_ssbo_names); i++) {
		if (g->es_ssbo_names[i] == name) {
			*slot = g->es_ssbo_slots[i];
			*elem = g->es_ssbo_elems[i];
			return true;
		}
	}
	return false;
}

static void cspv_tp_indent(cspv_tp* g)
{
	for (int i = 0; i < g->indent; i++) spush(g->ctx->tp_out, '\t');
}

// `type name` with any array suffix after the name.
static void cspv_tp_var(cspv_tp* g, cspv_type* t, const char* name)
{
	if (t->kind == CSPV_T_ARRAY) sfmt_append(g->ctx->tp_out, "%s %s[%d]", cspv_tp_type_name(g, t->elem), name, t->cols);
	else sfmt_append(g->ctx->tp_out, "%s %s", cspv_tp_type_name(g, t), name);
}

static void cspv_tp_float_lit(cspv_tp* g, double v)
{
	char buf[64];
	snprintf(buf, sizeof(buf), "%.9g", v);
	bool has_mark = false;
	for (const char* p = buf; *p; p++) {
		if (*p == '.' || *p == 'e' || *p == 'E') { has_mark = true; break; }
	}
	sfmt_append(g->ctx->tp_out, has_mark ? "%s" : "%s.0", buf);
}

static const char* cspv_tp_op_str(int op)
{
	switch (op) {
	case CSPV_P_SHL: return "<<";
	case CSPV_P_SHR: return ">>";
	case CSPV_P_LE: return "<=";
	case CSPV_P_GE: return ">=";
	case CSPV_P_EQ: return "==";
	case CSPV_P_NE: return "!=";
	case CSPV_P_AND: return "&&";
	case CSPV_P_OR: return "||";
	case CSPV_P_ADD_ASSIGN: return "+=";
	case CSPV_P_SUB_ASSIGN: return "-=";
	case CSPV_P_MUL_ASSIGN: return "*=";
	case CSPV_P_DIV_ASSIGN: return "/=";
	case CSPV_P_MOD_ASSIGN: return "%=";
	case CSPV_P_AND_ASSIGN: return "&=";
	case CSPV_P_OR_ASSIGN: return "|=";
	case CSPV_P_XOR_ASSIGN: return "^=";
	case CSPV_P_SHL_ASSIGN: return "<<=";
	case CSPV_P_SHR_ASSIGN: return ">>=";
	case '=': return "=";
	case '+': return "+";
	case '-': return "-";
	case '*': return "*";
	case '/': return "/";
	case '%': return "%";
	case '&': return "&";
	case '|': return "|";
	case '^': return "^";
	case '<': return "<";
	case '>': return ">";
	case ',': return ",";
	}
	return "?";
}

static bool cspv_tp_is_assign_op(int op)
{
	return op == '=' || (op >= CSPV_P_ADD_ASSIGN && op <= CSPV_P_SHR_ASSIGN);
}

static int cspv_tp_prec(int op)
{
	switch (op) {
	case '*': case '/': case '%': return 13;
	case '+': case '-': return 12;
	case CSPV_P_SHL: case CSPV_P_SHR: return 11;
	case '<': case '>': case CSPV_P_LE: case CSPV_P_GE: return 10;
	case CSPV_P_EQ: case CSPV_P_NE: return 9;
	case '&': return 8;
	case '^': return 7;
	case '|': return 6;
	case CSPV_P_AND: return 5;
	case CSPV_P_OR: return 4;
	case ',': return 1;
	default: return cspv_tp_is_assign_op(op) ? 2 : 0;
	}
}

// Scalar/vector int/uint/float -- the domain of ES's missing implicit conversions.
static bool cspv_tp_numeric(cspv_type* t)
{
	if (!t) return false;
	cspv_type_kind k = cspv_elem_type(t)->kind;
	return k == CSPV_T_INT || k == CSPV_T_UINT || k == CSPV_T_FLOAT;
}

// Resolved type of an expression. Global initializers run through constant
// folding rather than codegen, so literals (and signed literals) may lack an
// rtype stamp; derive those directly.
static cspv_type* cspv_tp_rtype(cspv_tp* g, cspv_expr* e)
{
	if (e->rtype) return e->rtype;
	switch (e->kind) {
	case CSPV_E_FLOAT_LIT: return g->ctx->t_float;
	case CSPV_E_INT_LIT: return g->ctx->t_int;
	case CSPV_E_UINT_LIT: return g->ctx->t_uint;
	case CSPV_E_BOOL_LIT: return g->ctx->t_bool;
	case CSPV_E_UNARY:
		if (e->u.un.op == '-' || e->u.un.op == '+') return cspv_tp_rtype(g, e->u.un.e);
		return NULL;
	default: return NULL;
	}
}

static void cspv_tp_expr(cspv_tp* g, cspv_expr* e, int prec);
static void cspv_tp_expr_to(cspv_tp* g, cspv_expr* e, cspv_type* want, int prec);
static void cspv_tp_expr_node(cspv_tp* g, cspv_expr* e, int prec);
static void cspv_tp_stmt(cspv_tp* g, cspv_stmt* s);
static void cspv_hlsl_call(cspv_tp* g, cspv_expr* e);
static void cspv_msl_call(cspv_tp* g, cspv_expr* e);
static void cspv_hlsl_atomic_hoist(cspv_tp* g, cspv_expr* e, int t);

// Print `e` converted to `want`'s element kind where ES requires an explicit
// conversion. Integer literals convert in place (1 -> 1.0 / 1u); everything
// else wraps in a constructor cast preserving its own component count.
static void cspv_tp_expr_to(cspv_tp* g, cspv_expr* e, cspv_type* want, int prec)
{
	cspv_type* have = cspv_tp_rtype(g, e);
	if (want && have && cspv_tp_numeric(want) && cspv_tp_numeric(have)) {
		cspv_type_kind wk = cspv_elem_type(want)->kind;
		cspv_type_kind hk = cspv_elem_type(have)->kind;
		if (wk != hk) {
			if (e->kind == CSPV_E_INT_LIT || e->kind == CSPV_E_UINT_LIT) {
				if (wk == CSPV_T_FLOAT) { cspv_tp_float_lit(g, (double)e->u.ival); return; }
				if (wk == CSPV_T_UINT) { sfmt_append(g->ctx->tp_out, "%uu", (uint32_t)e->u.ival); return; }
				sfmt_append(g->ctx->tp_out, "%d", (int32_t)e->u.ival); return;
			}
			if (e->kind == CSPV_E_UNARY && e->u.un.op == '-' && wk == CSPV_T_FLOAT &&
			    (e->u.un.e->kind == CSPV_E_INT_LIT || e->u.un.e->kind == CSPV_E_UINT_LIT)) {
				spush(g->ctx->tp_out, '-');
				cspv_tp_float_lit(g, (double)e->u.un.e->u.ival);
				return;
			}
			cspv_type* target = cspv_vec_type(g->ctx, cspv_elem_type(want), cspv_num_components(have));
			// HLSL uses C-style casts (constructor syntax rejects shape-preserving
			// conversions like float3(int3)).
			sfmt_append(g->ctx->tp_out, g->hlsl ? "(%s)(" : "%s(", cspv_tp_type_name(g, target));
			cspv_tp_expr_node(g, e, 0);
			spush(g->ctx->tp_out, ')');
			return;
		}
	}
	cspv_tp_expr_node(g, e, prec);
}

// Print `e`, honoring the implicit conversion codegen recorded on it (if any).
static void cspv_tp_expr(cspv_tp* g, cspv_expr* e, int prec)
{
	cspv_tp_expr_to(g, e, e->want, prec);
}

// Named-instance buffer blocks (`buffer B { T data[]; } inst;`) have no block
// scoping in HLSL/MSL; the single runtime-array member becomes one resource
// named `inst_data`, and `inst.data` accesses collapse to that identifier.
// Returns the owning declaration when `e` is such an access, else NULL.
static cspv_decl* cspv_tp_named_buffer_member(cspv_tp* g, cspv_expr* e)
{
	if (e->kind != CSPV_E_MEMBER || e->u.member.base->kind != CSPV_E_REF) return NULL;
	const char* inst = e->u.member.base->u.name;
	for (int i = 0; i < (int)asize(g->ctx->decls); i++) {
		cspv_decl* d = g->ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK && d->is_buffer && d->instance_name == inst &&
		    d->num_members == 1 && d->member_names[0] == e->u.member.member) {
			return d;
		}
	}
	return NULL;
}

//--------------------------------------------------------------------------------------------------
// GLSL ES 3.00 compute: the capture pass (see cspv_emit_glsl300 for the whole scheme). These
// helpers serve both the up-front validation (tp NULL) and the printer.

static bool cspv_es_name_in(const char** names, const char* name)
{
	for (int i = (int)asize(names) - 1; i >= 0; i--) {
		if (names[i] == name) return true;
	}
	return false;
}

// The buffer block whose runtime array `e` names -- an anonymous block's array member (`data`)
// or a named instance's (`inst.data`) -- or NULL. A local or parameter in `shadows` hides it.
static cspv_decl* cspv_es_buffer_array(cspv_ctx* ctx, cspv_expr* e, const char** shadows)
{
	const char* inst = NULL;
	const char* member = NULL;
	if (e->kind == CSPV_E_REF) {
		member = e->u.name;
	} else if (e->kind == CSPV_E_MEMBER && e->u.member.base->kind == CSPV_E_REF) {
		inst = e->u.member.base->u.name;
		member = e->u.member.member;
	} else {
		return NULL;
	}
	if (cspv_es_name_in(shadows, inst ? inst : member)) return NULL;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || !d->is_buffer || d->instance_name != inst) continue;
		for (int j = 0; j < d->num_members; j++) {
			if (d->member_names[j] == member) return d;
		}
	}
	return NULL;
}

// Rank of a buffer block among the shader's buffer blocks by (set, binding): the N of u_cs_storage_N.
static int cspv_es_buffer_rank(cspv_ctx* ctx, cspv_decl* d)
{
	int rank = 0;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* o = ctx->decls + i;
		if (o->kind != CSPV_D_BLOCK || !o->is_buffer) continue;
		if (o->set < d->set || (o->set == d->set && o->binding < d->binding)) rank++;
	}
	return rank;
}

// Rank of a set-1 (read-write) image among the set-1 images by binding.
static int cspv_es_image_rank(cspv_ctx* ctx, cspv_decl* d)
{
	int rank = 0;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* o = ctx->decls + i;
		if (o->kind == CSPV_D_OPAQUE && o->type->kind == CSPV_T_IMAGE2D && o->set == d->set && o->binding < d->binding) rank++;
	}
	return rank;
}

static cspv_decl* cspv_es_image_decl(cspv_ctx* ctx, cspv_expr* e)
{
	if (e->kind != CSPV_E_REF) return NULL;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_OPAQUE && d->type->kind == CSPV_T_IMAGE2D && d->name == e->u.name) return d;
	}
	return NULL;
}

static int cspv_es_gcd(int a, int b)
{
	while (b) { int t = a % b; a = b; b = t; }
	return a < 0 ? -a : a;
}

// std430 size of `t` in 32-bit words (and its alignment in words, if asked).
static int cspv_es_words(cspv_ctx* ctx, cspv_type* t, int line, int* align_words)
{
	int a = 0, s = 0;
	cspv_std430_layout(ctx, t, line, &a, &s);
	if (align_words) *align_words = a / 4;
	return s / 4;
}

// std430 word offset of struct field `fi`.
static int cspv_es_field_offset(cspv_ctx* ctx, cspv_type* st, int fi, int line)
{
	int off = 0;
	for (int i = 0; i <= fi; i++) {
		int a = 0, s = 0;
		cspv_std430_layout(ctx, st->field_types[i], line, &a, &s);
		off = (off + a - 1) / a * a;
		if (i == fi) break;
		off += s;
	}
	return off / 4;
}

static int cspv_es_field_index(cspv_type* st, const char* name)
{
	for (int i = 0; i < (int)asize(st->field_names); i++) {
		if (st->field_names[i] == name) return i;
	}
	return -1;
}

static bool cspv_es_has_bool(cspv_type* t)
{
	switch (t->kind) {
	case CSPV_T_BOOL: return true;
	case CSPV_T_VEC: case CSPV_T_ARRAY: return cspv_es_has_bool(t->elem);
	case CSPV_T_STRUCT:
		for (int i = 0; i < (int)asize(t->field_types); i++) {
			if (cspv_es_has_bool(t->field_types[i])) return true;
		}
		return false;
	default: return false;
	}
}

static int cspv_es_swizzle_index(char c)
{
	switch (c) {
	case 'x': case 'r': case 's': return 0;
	case 'y': case 'g': case 't': return 1;
	case 'z': case 'b': case 'p': return 2;
	default: return 3;
	}
}

// The element access a buffer write's lvalue is rooted at (`data[i]` within `data[i].m.x`),
// with its block, or NULL when the lvalue is not in a storage buffer.
static cspv_expr* cspv_es_buffer_root(cspv_ctx* ctx, cspv_expr* e, const char** shadows, cspv_decl** out)
{
	while (e->kind == CSPV_E_MEMBER || e->kind == CSPV_E_INDEX) {
		if (e->kind == CSPV_E_INDEX) {
			cspv_decl* d = cspv_es_buffer_array(ctx, e->u.index.base, shadows);
			if (d) { *out = d; return e; }
			e = e->u.index.base;
		} else {
			e = e->u.member.base;
		}
	}
	return NULL;
}

// What kind of storage write expression `e` is at its top: 1 an imageStore call, 2 an
// assignment (plain, compound, ++/--) into a storage buffer (lvalue and block returned), 0 none.
static int cspv_es_cs_write(cspv_ctx* ctx, cspv_expr* e, const char** shadows, cspv_expr** lval, cspv_decl** d)
{
	if (e->kind == CSPV_E_CALL && e->u.call.array_size == -1 && !strcmp(e->u.call.name, "imageStore")) return 1;
	cspv_expr* l = NULL;
	if (e->kind == CSPV_E_BINARY && cspv_tp_is_assign_op(e->u.bin.op)) l = e->u.bin.l;
	else if (e->kind == CSPV_E_UNARY && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) l = e->u.un.e;
	if (l && cspv_es_buffer_root(ctx, l, shadows, d)) {
		*lval = l;
		return 2;
	}
	return 0;
}

// Walks a buffer write's lvalue from the root element outward. Validates the shape (always) and,
// with `g`, prints the dynamic word-offset terms (`int(i) * S + int(j) * K ...`). Accumulates the
// static word offset into *off and the gcd of every stride into *gran (alignment of the result).
// Returns the type at `e`.
static cspv_type* cspv_es_cs_path(cspv_ctx* ctx, cspv_tp* g, cspv_expr* e, cspv_expr* root, cspv_decl* d, int* off, int* gran)
{
	if (e == root) {
		cspv_type* et = d->member_types[0]->elem;
		int stride = cspv_es_words(ctx, et, e->line, NULL);
		*gran = cspv_es_gcd(*gran, stride);
		if (g) {
			sappend(ctx->tp_out, "int(");
			cspv_tp_expr(g, e->u.index.index, 0);
			sfmt_append(ctx->tp_out, ") * %d", stride);
		}
		return et;
	}
	if (e->kind == CSPV_E_MEMBER) {
		cspv_type* t = cspv_es_cs_path(ctx, g, e->u.member.base, root, d, off, gran);
		if (t->kind == CSPV_T_STRUCT) {
			int fi = cspv_es_field_index(t, e->u.member.member);
			if (fi < 0) cspv_errorf(ctx, e->line, "unknown field '%s'", e->u.member.member);
			*off += cspv_es_field_offset(ctx, t, fi, e->line);
			return t->field_types[fi];
		}
		if (t->kind == CSPV_T_VEC) {
			if (strlen(e->u.member.member) != 1) {
				cspv_errorf(ctx, e->line, "a storage-buffer write through a multi-component swizzle cannot run on GLES3 (line %d): write the components one at a time or the whole vector", e->line);
			}
			*off += cspv_es_swizzle_index(e->u.member.member[0]);
			return t->elem;
		}
	} else if (e->kind == CSPV_E_INDEX) {
		cspv_type* t = cspv_es_cs_path(ctx, g, e->u.index.base, root, d, off, gran);
		if (t->kind == CSPV_T_ARRAY || t->kind == CSPV_T_VEC) {
			int stride = t->kind == CSPV_T_ARRAY ? cspv_es_words(ctx, t->elem, e->line, NULL) : 1;
			*gran = cspv_es_gcd(*gran, stride);
			if (g) {
				sappend(ctx->tp_out, " + int(");
				cspv_tp_expr(g, e->u.index.index, 0);
				sfmt_append(ctx->tp_out, ") * %d", stride);
			}
			return t->elem;
		}
	}
	cspv_errorf(ctx, e->line, "this storage-buffer write target cannot run on GLES3 (line %d)", e->line);
	return NULL;
}

// 32-bit words a buffer write of type `t` stores (1, 2 or 4), validating what GLES can scatter:
// one texel's worth, aligned so it never straddles two texels.
static int cspv_es_cs_write_words(cspv_ctx* ctx, cspv_type* t, int line)
{
	if (cspv_es_has_bool(t)) cspv_errorf(ctx, line, "bool values in storage buffers cannot run on GLES3 (line %d)", line);
	switch (t->kind) {
	case CSPV_T_FLOAT: case CSPV_T_INT: case CSPV_T_UINT: return 1;
	case CSPV_T_VEC:
		if (t->cols == 3) cspv_errorf(ctx, line, "writing a vec3 to a storage buffer cannot run on GLES3 (line %d): write a vec4, or the components one at a time", line);
		return t->cols;
	case CSPV_T_STRUCT: {
		// Texel alignment is the caller's check (strides and offsets along the path).
		int n = cspv_es_words(ctx, t, line, NULL);
		if (n != 1 && n != 2 && n != 4) {
			cspv_errorf(ctx, line, "writing a whole struct to a storage buffer cannot run on GLES3 (line %d): write the struct's members one by one", line);
		}
		return n;
	}
	default:
		cspv_errorf(ctx, line, "writing this type to a storage buffer cannot run on GLES3 (line %d)", line);
		return 0;
	}
}

// Validates one buffer write site; returns its word count.
static int cspv_es_cs_check_buffer_write(cspv_ctx* ctx, cspv_expr* lval, const char** shadows)
{
	cspv_decl* d = NULL;
	cspv_expr* root = cspv_es_buffer_root(ctx, lval, shadows, &d);
	int off = 0, gran = 0;
	cspv_type* t = cspv_es_cs_path(ctx, NULL, lval, root, d, &off, &gran);
	int n = cspv_es_cs_write_words(ctx, t, lval->line);
	gran = cspv_es_gcd(gran, off);
	if (n > 1 && gran % n != 0) {
		cspv_errorf(ctx, lval->line, "a %d-word storage-buffer write that is not %d-word aligned cannot run on GLES3 (line %d)", n, n, lval->line);
	}
	return n;
}

// The expression of a buffer element of type `t` at word `w + off` of u_cs_storage_<rank>
// (inside a cspv_ld_<rank> loader, where `w` is the element's first word).
static void cspv_es_load_expr(cspv_tp* g, cspv_type* t, int off, int rank)
{
	cspv_ctx* ctx = g->ctx;
	switch (t->kind) {
	case CSPV_T_FLOAT: case CSPV_T_INT: case CSPV_T_UINT: {
		const char* pre = t->kind == CSPV_T_FLOAT ? "uintBitsToFloat" : t->kind == CSPV_T_INT ? "int" : "";
		sfmt_append(ctx->tp_out, "%s(cspv_word(u_cs_storage_%d, w + %d))", pre, rank, off);
		return;
	}
	case CSPV_T_VEC: {
		cspv_type_kind ek = t->elem->kind;
		if (ek == CSPV_T_FLOAT) sappend(ctx->tp_out, "uintBitsToFloat(");
		else if (ek == CSPV_T_INT) sfmt_append(ctx->tp_out, "ivec%d(", t->cols);
		else spush(ctx->tp_out, '(');
		// std430 aligns vec2 to 8 and vec3/vec4 to 16 bytes: one texel holds the whole vector.
		if (t->cols == 2) {
			sfmt_append(ctx->tp_out, "cspv_pick2(cspv_texel(u_cs_storage_%d, (w + %d) >> 2), w + %d)", rank, off, off);
		} else {
			sfmt_append(ctx->tp_out, "cspv_texel(u_cs_storage_%d, (w + %d) >> 2)%s", rank, off, t->cols == 3 ? ".xyz" : "");
		}
		spush(ctx->tp_out, ')');
		return;
	}
	case CSPV_T_STRUCT:
		sfmt_append(ctx->tp_out, "%s(", t->name);
		for (int i = 0; i < (int)asize(t->field_types); i++) {
			if (i) sappend(ctx->tp_out, ", ");
			cspv_es_load_expr(g, t->field_types[i], off + cspv_es_field_offset(ctx, t, i, 0), rank);
		}
		spush(ctx->tp_out, ')');
		return;
	case CSPV_T_ARRAY: {
		int stride = cspv_es_words(ctx, t->elem, 0, NULL);
		sfmt_append(ctx->tp_out, "%s[%d](", cspv_tp_type_name(g, t->elem), t->cols);
		for (int i = 0; i < t->cols; i++) {
			if (i) sappend(ctx->tp_out, ", ");
			cspv_es_load_expr(g, t->elem, off + i * stride, rank);
		}
		spush(ctx->tp_out, ')');
		return;
	}
	default:
		sappend(ctx->tp_out, "0"); // Unreachable: rejected by validation.
		return;
	}
}

// Word `j` of value `base` (of type `t`) as a uint expression; padding prints 0u.
static void cspv_es_word_expr(cspv_tp* g, cspv_type* t, const char* base, int j)
{
	cspv_ctx* ctx = g->ctx;
	switch (t->kind) {
	case CSPV_T_FLOAT: case CSPV_T_INT: case CSPV_T_UINT: {
		if (j != 0) { sappend(ctx->tp_out, "0u"); return; }
		const char* pre = t->kind == CSPV_T_FLOAT ? "floatBitsToUint" : t->kind == CSPV_T_INT ? "uint" : "";
		sfmt_append(ctx->tp_out, "%s(%s)", pre, base);
		return;
	}
	case CSPV_T_VEC: {
		if (j >= t->cols) { sappend(ctx->tp_out, "0u"); return; }
		char comp[512];
		snprintf(comp, sizeof(comp), "%s.%c", base, "xyzw"[j]);
		cspv_es_word_expr(g, t->elem, comp, 0);
		return;
	}
	case CSPV_T_STRUCT:
		for (int i = 0; i < (int)asize(t->field_types); i++) {
			int fo = cspv_es_field_offset(ctx, t, i, 0);
			int fs = cspv_es_words(ctx, t->field_types[i], 0, NULL);
			if (j >= fo && j < fo + fs) {
				char field[512];
				snprintf(field, sizeof(field), "%s.%s", base, t->field_names[i]);
				cspv_es_word_expr(g, t->field_types[i], field, j - fo);
				return;
			}
		}
		sappend(ctx->tp_out, "0u");
		return;
	default:
		sappend(ctx->tp_out, "0u");
		return;
	}
}

static const char* cspv_es_compound_op(int op)
{
	switch (op) {
	case CSPV_P_ADD_ASSIGN: return "+";
	case CSPV_P_SUB_ASSIGN: return "-";
	case CSPV_P_MUL_ASSIGN: return "*";
	case CSPV_P_DIV_ASSIGN: return "/";
	case CSPV_P_MOD_ASSIGN: return "%";
	case CSPV_P_AND_ASSIGN: return "&";
	case CSPV_P_OR_ASSIGN: return "|";
	case CSPV_P_XOR_ASSIGN: return "^";
	case CSPV_P_SHL_ASSIGN: return "<<";
	case CSPV_P_SHR_ASSIGN: return ">>";
	default: return "+";
	}
}

// Write site `k` as a capture: the destination (coordinate or word offset) and the value are
// evaluated every pass, exactly as the original statement evaluated them; only the active
// site's pass records them into cspv_value/cspv_target.
static void cspv_es_cs_emit_site(cspv_tp* g, cspv_stmt* s, int k)
{
	cspv_ctx* ctx = g->ctx;
	cspv_expr* e = s->u.expr;
	cspv_expr* lval = NULL;
	cspv_decl* d = NULL;
	int kind = cspv_es_cs_write(ctx, e, g->shadows, &lval, &d);
	cspv_tp_indent(g);
	sappend(ctx->tp_out, "{\n");
	g->indent++;
	if (kind == 1) {
		cspv_expr** a = e->u.call.args;
		cspv_decl* img = cspv_es_image_decl(ctx, a[0]);
		bool u = img && (img->type->cols == 32 || img->type->cols == 33);
		cspv_tp_indent(g);
		sappend(ctx->tp_out, "ivec2 cspv_c = ");
		cspv_tp_expr(g, a[1], 2);
		sappend(ctx->tp_out, ";\n");
		cspv_tp_indent(g);
		sappend(ctx->tp_out, u ? "uvec4 cspv_v = " : "vec4 cspv_v = ");
		cspv_tp_expr(g, a[2], 2);
		sappend(ctx->tp_out, ";\n");
		cspv_tp_indent(g);
		sfmt_append(ctx->tp_out, "if (u_cspv_site == %d) { cspv_value = %s; cspv_target = ivec4(cspv_c, 0, 1); }\n",
			k, u ? "cspv_v" : "floatBitsToUint(cspv_v)");
	} else {
		cspv_expr* root = cspv_es_buffer_root(ctx, lval, g->shadows, &d);
		int off = 0, gran = 0;
		cspv_tp_indent(g);
		sappend(ctx->tp_out, "int cspv_w = ");
		cspv_type* t = cspv_es_cs_path(ctx, g, lval, root, d, &off, &gran);
		sfmt_append(ctx->tp_out, " + %d;\n", off);
		int n = cspv_es_cs_write_words(ctx, t, lval->line);
		cspv_tp_indent(g);
		cspv_tp_var(g, t, "cspv_v");
		sappend(ctx->tp_out, " = ");
		if (e->kind == CSPV_E_BINARY && e->u.bin.op == '=') {
			cspv_tp_expr(g, e->u.bin.r, 2);
		} else if (e->kind == CSPV_E_BINARY) {
			// Compound: the current value comes back through the loader.
			int op = e->u.bin.op;
			cspv_expr* r = e->u.bin.r;
			cspv_type* rt = cspv_tp_rtype(g, r);
			cspv_type* target = NULL;
			if (cspv_tp_numeric(t) && cspv_tp_numeric(rt) && cspv_elem_type(t)->kind != cspv_elem_type(rt)->kind &&
			    op != CSPV_P_SHL_ASSIGN && op != CSPV_P_SHR_ASSIGN) {
				target = cspv_vec_type(ctx, cspv_elem_type(t), cspv_num_components(rt));
			}
			spush(ctx->tp_out, '(');
			cspv_tp_expr(g, lval, 0);
			sfmt_append(ctx->tp_out, ") %s (", cspv_es_compound_op(op));
			if (target) cspv_tp_expr_to(g, r, target, 0);
			else cspv_tp_expr(g, r, 0);
			spush(ctx->tp_out, ')');
		} else {
			cspv_type_kind ek = cspv_elem_type(t)->kind;
			spush(ctx->tp_out, '(');
			cspv_tp_expr(g, lval, 0);
			sfmt_append(ctx->tp_out, ") %s %s", e->u.un.op == CSPV_P_INC ? "+" : "-",
				ek == CSPV_T_FLOAT ? "1.0" : ek == CSPV_T_UINT ? "1u" : "1");
		}
		sappend(ctx->tp_out, ";\n");
		cspv_tp_indent(g);
		sappend(ctx->tp_out, "uvec4 cspv_b = uvec4(");
		for (int j = 0; j < 4; j++) {
			if (j) sappend(ctx->tp_out, ", ");
			if (j < n) cspv_es_word_expr(g, t, "cspv_v", j);
			else sappend(ctx->tp_out, "0u");
		}
		sappend(ctx->tp_out, ");\n");
		cspv_tp_indent(g);
		sfmt_append(ctx->tp_out, "if (u_cspv_site == %d)\n", k);
		cspv_tp_indent(g);
		sappend(ctx->tp_out, "{\n");
		g->indent++;
		cspv_tp_indent(g);
		// The words land in the components the destination texel holds them in.
		if (n == 4) {
			sappend(ctx->tp_out, "cspv_value = cspv_b;\n");
		} else if (n == 2) {
			sappend(ctx->tp_out, "cspv_value = (cspv_w & 2) == 0 ? uvec4(cspv_b.xy, 0u, 0u) : uvec4(0u, 0u, cspv_b.xy);\n");
		} else {
			sappend(ctx->tp_out, "int cspv_cc = cspv_w & 3;\n");
			cspv_tp_indent(g);
			sappend(ctx->tp_out, "cspv_value = uvec4(cspv_cc == 0 ? cspv_b.x : 0u, cspv_cc == 1 ? cspv_b.x : 0u, cspv_cc == 2 ? cspv_b.x : 0u, cspv_cc == 3 ? cspv_b.x : 0u);\n");
		}
		cspv_tp_indent(g);
		sappend(ctx->tp_out, "cspv_target = ivec4((cspv_w >> 2) & 1023, (cspv_w >> 2) >> 10, cspv_w & 3, 1);\n");
		g->indent--;
		cspv_tp_indent(g);
		sappend(ctx->tp_out, "}\n");
	}
	g->indent--;
	cspv_tp_indent(g);
	sappend(ctx->tp_out, "}\n");
}

static void cspv_tp_expr_node(cspv_tp* g, cspv_expr* e, int prec)
{
	for (int i = 0; e->kind == CSPV_E_CALL && i < (int)asize(g->hoisted); i++) {
		if (g->hoisted[i] == e) {
			sfmt_append(g->ctx->tp_out, "cf_at%d", g->hoisted_ids[i]);
			return;
		}
	}
	switch (e->kind) {
	case CSPV_E_FLOAT_LIT: cspv_tp_float_lit(g, e->u.fval); break;
	case CSPV_E_INT_LIT: sfmt_append(g->ctx->tp_out, "%d", (int32_t)e->u.ival); break;
	case CSPV_E_UINT_LIT: sfmt_append(g->ctx->tp_out, "%uu", (uint32_t)e->u.ival); break;
	case CSPV_E_BOOL_LIT: sappend(g->ctx->tp_out, e->u.bval ? "true" : "false"); break;
	case CSPV_E_REF: sappend(g->ctx->tp_out, cspv_tp_name(g, e->u.name)); break;

	case CSPV_E_MEMBER:
		if (g->hlsl || g->msl) {
			cspv_decl* bd = cspv_tp_named_buffer_member(g, e);
			if (bd) {
				sfmt_append(g->ctx->tp_out, "%s_%s", bd->instance_name, bd->member_names[0]);
				break;
			}
		}
		cspv_tp_expr(g, e->u.member.base, 15);
		sfmt_append(g->ctx->tp_out, ".%s", e->u.member.member);
		break;

	case CSPV_E_INDEX:
		if (g->es_cs) {
			cspv_decl* bd = cspv_es_buffer_array(g->ctx, e->u.index.base, g->shadows);
			if (bd) {
				// Compute storage read: the element's std430 words come back through the
				// buffer's loader (emitted per buffer in cspv_emit_glsl300).
				sfmt_append(g->ctx->tp_out, "cspv_ld_%d(int(", cspv_es_buffer_rank(g->ctx, bd));
				cspv_tp_expr(g, e->u.index.index, 0);
				sappend(g->ctx->tp_out, "))");
				break;
			}
		}
		if (!g->hlsl && !g->msl && e->u.index.base->kind == CSPV_E_REF) {
			int slot; cspv_type* elem;
			if (cspv_tp_es_ssbo(g, e->u.index.base->u.name, &slot, &elem)) {
				// Emulated SSBO fetch (see cspv_emit_glsl300): element i is texel i of
				// a 1024-wide RGBA32UI texture; float payloads round-trip bit-exactly
				// through uintBitsToFloat. cf_storage_coord evaluates the index once.
				bool f = elem->elem->kind == CSPV_T_FLOAT;
				sfmt_append(g->ctx->tp_out, "%stexelFetch(u_%s_storage_%d, cf_storage_coord(int(",
					f ? "uintBitsToFloat(" : "", g->ctx->stage == CSPV_STAGE_VERTEX ? "vs" : "fs", slot);
				cspv_tp_expr(g, e->u.index.index, 0);
				sappend(g->ctx->tp_out, ")), 0)");
				if (f) spush(g->ctx->tp_out, ')');
				break;
			}
		}
		// HLSL: `m[i]` subscripts ROWS, GLSL subscripts COLUMNS -- printed verbatim, every
		// indexed matrix read comes back transposed (mul() was fine, so a shader that only
		// ever multiplied never noticed; one that indexed read garbage). transpose() flips
		// the access back to columns, and `m[i][j]` rides through the same wrap. Reads only:
		// storing through transpose() is not an lvalue in HLSL, but no output of ours writes
		// into a matrix column either.
		if (g->hlsl) {
			cspv_type* bt = cspv_tp_rtype(g, e->u.index.base);
			if (bt && bt->kind == CSPV_T_MAT) {
				sappend(g->ctx->tp_out, "transpose(");
				cspv_tp_expr(g, e->u.index.base, 0);
				sappend(g->ctx->tp_out, ")[");
				cspv_tp_expr(g, e->u.index.index, 0);
				spush(g->ctx->tp_out, ']');
				break;
			}
		}
		cspv_tp_expr(g, e->u.index.base, 15);
		spush(g->ctx->tp_out, '[');
		cspv_tp_expr(g, e->u.index.index, 0);
		spush(g->ctx->tp_out, ']');
		break;

	case CSPV_E_LENGTH:
		if (g->hlsl || g->msl) {
			// Neither HLSL nor MSL has .length(): sized arrays print their constant
			// length; runtime SSBO tails call the per-buffer _len() helper (HLSL
			// only; MSL rejects runtime .length() in validation -- Metal has no
			// buffer-length query).
			cspv_expr* b = e->u.member.base;
			cspv_type* bt = cspv_tp_rtype(g, b);
			cspv_decl* bd = cspv_tp_named_buffer_member(g, b);
			if (bt && bt->kind == CSPV_T_ARRAY && bt->cols >= 0) {
				sfmt_append(g->ctx->tp_out, "%d", bt->cols);
			} else if (g->hlsl && bd) {
				sfmt_append(g->ctx->tp_out, "int(%s_%s_len())", bd->instance_name, bd->member_names[0]);
			} else if (g->hlsl && b->kind == CSPV_E_REF) {
				sfmt_append(g->ctx->tp_out, "int(%s_len())", b->u.name);
			} else {
				sappend(g->ctx->tp_out, "0"); // Unreachable for the supported subset.
			}
			break;
		}
		cspv_tp_expr(g, e->u.member.base, 15);
		sappend(g->ctx->tp_out, ".length()");
		break;

	case CSPV_E_CALL: {
		if (g->hlsl) {
			cspv_hlsl_call(g, e);
			break;
		}
		if (g->msl) {
			cspv_msl_call(g, e);
			break;
		}
		int argc = (int)asize(e->u.call.args);
		if (g->es_cs && e->u.call.array_size == -1 && (!strcmp(e->u.call.name, "imageLoad") || !strcmp(e->u.call.name, "imageSize"))) {
			// Compute storage images read as plain textures (declared as samplers of the same name).
			bool load = !strcmp(e->u.call.name, "imageLoad");
			sappend(g->ctx->tp_out, load ? "texelFetch(" : "textureSize(");
			cspv_tp_expr(g, e->u.call.args[0], 2);
			if (load) {
				sappend(g->ctx->tp_out, ", ");
				cspv_tp_expr(g, e->u.call.args[1], 2);
			}
			sappend(g->ctx->tp_out, ", 0)");
			break;
		}
		if (e->u.call.array_size != -1) {
			// Array constructor: ES requires arguments to match the element type
			// exactly (no implicit conversions), so convert each explicitly.
			cspv_type* elem = cspv_lookup_type(g->ctx, e->u.call.name);
			int len = e->u.call.array_size ? e->u.call.array_size : argc;
			sfmt_append(g->ctx->tp_out, "%s[%d](", e->u.call.name, len);
			for (int i = 0; i < argc; i++) {
				if (i) sappend(g->ctx->tp_out, ", ");
				cspv_tp_expr_to(g, e->u.call.args[i], elem, 2);
			}
			spush(g->ctx->tp_out, ')');
			break;
		}
		// Type constructors convert their arguments in ES; user function and
		// intrinsic arguments carry `want` stamps from codegen.
		sfmt_append(g->ctx->tp_out, "%s(", e->u.call.name);
		for (int i = 0; i < argc; i++) {
			if (i) sappend(g->ctx->tp_out, ", ");
			cspv_tp_expr(g, e->u.call.args[i], 2);
		}
		spush(g->ctx->tp_out, ')');
		break;
	}

	case CSPV_E_UNARY: {
		int op = e->u.un.op;
		if (op == CSPV_P_INC || op == CSPV_P_DEC) {
			int myprec = e->u.un.postfix ? 15 : 14;
			bool paren = myprec < prec;
			if (paren) spush(g->ctx->tp_out, '(');
			if (e->u.un.postfix) {
				cspv_tp_expr(g, e->u.un.e, 15);
				sappend(g->ctx->tp_out, op == CSPV_P_INC ? "++" : "--");
			} else {
				sappend(g->ctx->tp_out, op == CSPV_P_INC ? "++" : "--");
				cspv_tp_expr(g, e->u.un.e, 14);
			}
			if (paren) spush(g->ctx->tp_out, ')');
			break;
		}
		bool paren = 14 < prec;
		if (paren) spush(g->ctx->tp_out, '(');
		spush(g->ctx->tp_out, (char)op);
		// '-'/'+' force parens on a nested prefix expression so "-(-x)" never
		// prints as "--x".
		cspv_tp_expr(g, e->u.un.e, (op == '-' || op == '+') ? 15 : 14);
		if (paren) spush(g->ctx->tp_out, ')');
		break;
	}

	case CSPV_E_BINARY: {
		int op = e->u.bin.op;
		cspv_expr* l = e->u.bin.l;
		cspv_expr* r = e->u.bin.r;
		int myprec = cspv_tp_prec(op);
		bool paren = myprec < prec;
		if (paren) spush(g->ctx->tp_out, '(');

		if (cspv_tp_is_assign_op(op)) {
			// HLSL: matrix multiplication is mul(), so `v *= M` rewrites to
			// `v = mul(v, M)` (the lvalue prints twice; CF-GLSL lvalues are
			// side-effect free).
			if (g->hlsl && op == CSPV_P_MUL_ASSIGN) {
				cspv_type* rt = cspv_tp_rtype(g, r);
				if (rt && rt->kind == CSPV_T_MAT) {
					cspv_tp_expr(g, l, 3);
					sappend(g->ctx->tp_out, " = mul(");
					cspv_tp_expr(g, l, 2);
					sappend(g->ctx->tp_out, ", ");
					cspv_tp_expr(g, r, 2);
					spush(g->ctx->tp_out, ')');
					if (paren) spush(g->ctx->tp_out, ')');
					break;
				}
			}
			cspv_tp_expr(g, l, 3);
			sfmt_append(g->ctx->tp_out, " %s ", cspv_tp_op_str(op));
			if (op == '=') {
				cspv_tp_expr(g, r, 2); // rhs carries a `want` stamp.
			} else {
				// Compound assign: balance the rhs element kind to the lhs.
				cspv_type* lt = cspv_tp_rtype(g, l);
				cspv_type* rt = cspv_tp_rtype(g, r);
				cspv_type* target = NULL;
				if (cspv_tp_numeric(lt) && cspv_tp_numeric(rt) &&
				    cspv_elem_type(lt)->kind != cspv_elem_type(rt)->kind &&
				    op != CSPV_P_SHL_ASSIGN && op != CSPV_P_SHR_ASSIGN) {
					target = cspv_vec_type(g->ctx, cspv_elem_type(lt), cspv_num_components(rt));
				}
				if (target) cspv_tp_expr_to(g, r, target, 2);
				else cspv_tp_expr(g, r, 2);
			}
		} else if (op == CSPV_P_AND || op == CSPV_P_OR || op == ',') {
			cspv_tp_expr(g, l, myprec);
			if (op == ',') sappend(g->ctx->tp_out, ", ");
			else sfmt_append(g->ctx->tp_out, " %s ", cspv_tp_op_str(op));
			cspv_tp_expr(g, r, myprec + 1);
		} else {
			// Arithmetic/relational/bitwise: re-balance mixed element kinds the
			// way codegen did (promote int -> uint -> float). Shifts allow mixed
			// signedness in ES; matrix operands never re-balance.
			cspv_type* lt = cspv_tp_rtype(g, l);
			cspv_type* rt = cspv_tp_rtype(g, r);
			// HLSL: matrix-matrix and matrix-vector products are mul(), not `*`
			// (`*` is component-wise). Scalar-matrix products keep `*`.
			if (g->hlsl && op == '*') {
				bool lm = lt && lt->kind == CSPV_T_MAT;
				bool rm = rt && rt->kind == CSPV_T_MAT;
				bool lv = lt && lt->kind == CSPV_T_VEC;
				bool rv = rt && rt->kind == CSPV_T_VEC;
				if ((lm && (rm || rv)) || (rm && lv)) {
					sappend(g->ctx->tp_out, "mul(");
					cspv_tp_expr(g, l, 2);
					sappend(g->ctx->tp_out, ", ");
					cspv_tp_expr(g, r, 2);
					spush(g->ctx->tp_out, ')');
					if (paren) spush(g->ctx->tp_out, ')');
					break;
				}
			}
			cspv_type* ltarget = NULL;
			cspv_type* rtarget = NULL;
			if (cspv_tp_numeric(lt) && cspv_tp_numeric(rt) &&
			    op != CSPV_P_SHL && op != CSPV_P_SHR) {
				cspv_type_kind lk = cspv_elem_type(lt)->kind;
				cspv_type_kind rk = cspv_elem_type(rt)->kind;
				if (lk != rk) {
					cspv_type* elem = cspv_promo_rank(lk) >= cspv_promo_rank(rk) ? cspv_elem_type(lt) : cspv_elem_type(rt);
					ltarget = cspv_vec_type(g->ctx, elem, cspv_num_components(lt));
					rtarget = cspv_vec_type(g->ctx, elem, cspv_num_components(rt));
				}
			}
			if (ltarget) cspv_tp_expr_to(g, l, ltarget, myprec);
			else cspv_tp_expr(g, l, myprec);
			sfmt_append(g->ctx->tp_out, " %s ", cspv_tp_op_str(op));
			if (rtarget) cspv_tp_expr_to(g, r, rtarget, myprec + 1);
			else cspv_tp_expr(g, r, myprec + 1);
		}

		if (paren) spush(g->ctx->tp_out, ')');
		break;
	}

	case CSPV_E_COND: {
		if (g->hlsl) {
			// FXC's ?: only accepts numeric operands; struct selects go
			// through the cf_select_<name> helper emitted with each struct.
			cspv_type* t = cspv_tp_rtype(g, e->u.cond.a);
			if (!t) t = cspv_tp_rtype(g, e->u.cond.b);
			if (t && t->kind == CSPV_T_STRUCT) {
				sfmt_append(g->ctx->tp_out, "cf_select_%s(", t->name);
				cspv_tp_expr(g, e->u.cond.c, 2);
				sappend(g->ctx->tp_out, ", ");
				cspv_tp_expr(g, e->u.cond.a, 2);
				sappend(g->ctx->tp_out, ", ");
				cspv_tp_expr(g, e->u.cond.b, 2);
				spush(g->ctx->tp_out, ')');
				break;
			}
		}
		bool paren = 3 < prec;
		if (paren) spush(g->ctx->tp_out, '(');
		cspv_tp_expr(g, e->u.cond.c, 4);
		sappend(g->ctx->tp_out, " ? ");
		cspv_tp_expr(g, e->u.cond.a, 0); // Arms carry `want` stamps (unified type).
		sappend(g->ctx->tp_out, " : ");
		cspv_tp_expr(g, e->u.cond.b, 3);
		if (paren) spush(g->ctx->tp_out, ')');
		break;
	}
	}
}

//--------------------------------------------------------------------------------------------------
// HLSL and MSL: atomics whose results are used. HLSL's Interlocked* functions hand back the
// original value through an out parameter, so such an atomic runs as a statement of its own
// ahead of the statement that uses it, into a temporary cf_at<n>. MSL output does the same,
// which also fixes the order of several atomics where C++ leaves it unspecified. An atomic
// moves ahead only past what it cannot affect or observe: nothing of its statement evaluated
// before it may have a side effect or read its destination variable, and it must be evaluated
// unconditionally (not in an operand of &&, || or ?:).

// A call of an atomic* intrinsic (no user function of the name hides it).
static bool cspv_tp_is_atomic(cspv_ctx* ctx, cspv_expr* e)
{
	if (e->kind != CSPV_E_CALL || e->u.call.array_size != -1) return false;
	if (map_get(ctx->functions, (uint64_t)(uintptr_t)e->u.call.name)) return false;
	cspv_intrin* in = map_get_ptr(g_cspv_intrins, (uint64_t)(uintptr_t)e->u.call.name);
	return in && in->kind == CSPV_INTRIN_ATOMIC;
}

// The variable an lvalue path starts from, or NULL.
static const char* cspv_tp_root(cspv_expr* e)
{
	for (;;) {
		if (e->kind == CSPV_E_INDEX) e = e->u.index.base;
		else if (e->kind == CSPV_E_MEMBER || e->kind == CSPV_E_LENGTH) e = e->u.member.base;
		else break;
	}
	return e->kind == CSPV_E_REF ? e->u.name : NULL;
}

// A walk over one statement-level expression in evaluation order (the SPIR-V codegen's: left
// operand first, an assignment's destination before its value). ctx->tp_reads holds the names
// read so far and ctx->tp_atomics the atomics to compute ahead, in order.
typedef struct cspv_tp_awalk
{
	cspv_ctx* ctx;
	bool check;      // Validation: reject an atomic that cannot move ahead.
	bool effects;    // A side effect so far, other than an atomic moved ahead.
	int conditional; // Depth inside operands that may not be evaluated.
} cspv_tp_awalk;

static void cspv_tp_awalk_expr(cspv_tp_awalk* w, cspv_expr* e);

// An assignment's destination: its subscripts are evaluated, the variable itself not read.
static void cspv_tp_awalk_lvalue(cspv_tp_awalk* w, cspv_expr* e)
{
	if (e->kind == CSPV_E_INDEX) {
		cspv_tp_awalk_lvalue(w, e->u.index.base);
		cspv_tp_awalk_expr(w, e->u.index.index);
	} else if (e->kind == CSPV_E_MEMBER) {
		cspv_tp_awalk_lvalue(w, e->u.member.base);
	} else if (e->kind != CSPV_E_REF) {
		cspv_tp_awalk_expr(w, e);
	}
}

static void cspv_tp_awalk_atomic(cspv_tp_awalk* w, cspv_expr* e)
{
	cspv_ctx* ctx = w->ctx;
	const char* name = e->u.call.name;
	CK_DYNA cspv_expr** args = e->u.call.args;
	if (w->check) {
		const char* root = cspv_tp_root(args[0]);
		if (w->conditional) {
			cspv_errorf(ctx, e->line, "the result of '%s' in an operand of &&, || or ?: is not supported in HLSL/MSL output, which compute it ahead of the statement; use an if", name);
		}
		if (w->effects) {
			cspv_errorf(ctx, e->line, "the result of '%s' after an assignment, increment or function call in the same statement is not supported in HLSL/MSL output, which compute it ahead of the statement; split the statement", name);
		}
		for (int i = 0; root && i < (int)asize(ctx->tp_reads); i++) {
			if (ctx->tp_reads[i] == root) {
				cspv_errorf(ctx, e->line, "the result of '%s' after a read of '%s' in the same statement is not supported in HLSL/MSL output, which compute it ahead of the statement; split the statement", name, root);
			}
		}
	}
	// The arguments are evaluated ahead with the atomic: their reads leave the statement.
	int reads = (int)asize(ctx->tp_reads);
	bool effects = w->effects;
	cspv_tp_awalk_lvalue(w, args[0]);
	for (int i = 1; i < (int)asize(args); i++) cspv_tp_awalk_expr(w, args[i]);
	if (w->check && w->effects != effects) {
		cspv_errorf(ctx, e->line, "side effects in the arguments of '%s' are not supported in HLSL/MSL output when its result is used", name);
	}
	while ((int)asize(ctx->tp_reads) > reads) (void)apop(ctx->tp_reads);
	apush(ctx->tp_atomics, e);
}

static void cspv_tp_awalk_expr(cspv_tp_awalk* w, cspv_expr* e)
{
	cspv_ctx* ctx = w->ctx;
	switch (e->kind) {
	case CSPV_E_REF:
		apush(ctx->tp_reads, e->u.name);
		break;
	case CSPV_E_MEMBER: case CSPV_E_LENGTH:
		cspv_tp_awalk_expr(w, e->u.member.base);
		break;
	case CSPV_E_INDEX:
		cspv_tp_awalk_expr(w, e->u.index.base);
		cspv_tp_awalk_expr(w, e->u.index.index);
		break;
	case CSPV_E_UNARY:
		cspv_tp_awalk_expr(w, e->u.un.e);
		if (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC) w->effects = true;
		break;
	case CSPV_E_BINARY: {
		int op = e->u.bin.op;
		if (op == '=') {
			cspv_tp_awalk_lvalue(w, e->u.bin.l);
			cspv_tp_awalk_expr(w, e->u.bin.r);
			w->effects = true;
		} else if (cspv_tp_is_assign_op(op)) {
			cspv_tp_awalk_expr(w, e->u.bin.l);
			cspv_tp_awalk_expr(w, e->u.bin.r);
			w->effects = true;
		} else if (op == CSPV_P_AND || op == CSPV_P_OR) {
			cspv_tp_awalk_expr(w, e->u.bin.l);
			w->conditional++;
			cspv_tp_awalk_expr(w, e->u.bin.r);
			w->conditional--;
		} else {
			cspv_tp_awalk_expr(w, e->u.bin.l);
			cspv_tp_awalk_expr(w, e->u.bin.r);
		}
		break;
	}
	case CSPV_E_COND:
		cspv_tp_awalk_expr(w, e->u.cond.c);
		w->conditional++;
		cspv_tp_awalk_expr(w, e->u.cond.a);
		cspv_tp_awalk_expr(w, e->u.cond.b);
		w->conditional--;
		break;
	case CSPV_E_CALL:
		if (cspv_tp_is_atomic(ctx, e)) {
			cspv_tp_awalk_atomic(w, e);
			break;
		}
		for (int i = 0; i < (int)asize(e->u.call.args); i++) cspv_tp_awalk_expr(w, e->u.call.args[i]);
		// A user function may write anything (out parameters included).
		if (e->u.call.array_size == -1 && !cspv_lookup_type(ctx, e->u.call.name) &&
		    map_get(ctx->functions, (uint64_t)(uintptr_t)e->u.call.name)) {
			w->effects = true;
		}
		break;
	default:
		break;
	}
}

// Collects into ctx->tp_atomics the atomics of statement-level expression `e` whose results are
// used, in the order they run ahead; returns their count. `stmt`: e is an expression statement,
// which may itself be an atomic call whose result goes unused. With `check`, rejects an atomic
// that cannot move ahead of its statement.
static int cspv_tp_hoists(cspv_ctx* ctx, cspv_expr* e, bool stmt, bool check)
{
	cspv_tp_awalk w;
	memset(&w, 0, sizeof(w));
	w.ctx = ctx;
	w.check = check;
	aclear(ctx->tp_reads);
	aclear(ctx->tp_atomics);
	if (stmt && cspv_tp_is_atomic(ctx, e)) {
		cspv_tp_awalk_lvalue(&w, e->u.call.args[0]);
		for (int i = 1; i < (int)asize(e->u.call.args); i++) cspv_tp_awalk_expr(&w, e->u.call.args[i]);
	} else {
		cspv_tp_awalk_expr(&w, e);
	}
	return (int)asize(ctx->tp_atomics);
}

// The atomics of a declaration (each declarator's initializer) or expression statement.
static int cspv_tp_stmt_hoists(cspv_ctx* ctx, cspv_stmt* s)
{
	if (s->kind == CSPV_S_EXPR) return cspv_tp_hoists(ctx, s->u.expr, true, false);
	int n = 0;
	for (cspv_stmt* d = s; s->kind == CSPV_S_DECL && d; d = d->u.decl.next_decl) {
		if (d->u.decl.init) n += cspv_tp_hoists(ctx, d->u.decl.init, false, false);
	}
	return n;
}

// Prints the atomics cspv_tp_hoists just collected, each computed into its temporary.
static void cspv_tp_print_hoists(cspv_tp* g)
{
	cspv_ctx* ctx = g->ctx;
	for (int i = 0; i < (int)asize(ctx->tp_atomics); i++) {
		cspv_expr* a = ctx->tp_atomics[i];
		int t = g->hoist_count++;
		cspv_tp_indent(g);
		if (g->hlsl) {
			cspv_hlsl_atomic_hoist(g, a, t);
		} else {
			// Declared without an initializer: C++ refuses a case label that jumps past one.
			sfmt_append(ctx->tp_out, "%s cf_at%d; cf_at%d = ", cspv_hlsl_type_name(a->rtype), t, t);
			cspv_msl_call(g, a);
			sappend(ctx->tp_out, ";\n");
		}
		apush(g->hoisted, a);
		apush(g->hoisted_ids, t);
	}
}

// A loop body led by its condition, for a condition with atomics: they run, and the condition
// is tested, at the top of every iteration, which is also where `continue` comes back to.
static void cspv_tp_cond_body(cspv_tp* g, cspv_expr* cond, cspv_stmt* body)
{
	cspv_tp_indent(g);
	sappend(g->ctx->tp_out, "{\n");
	g->indent++;
	cspv_tp_push_shadows(g);
	cspv_tp_hoists(g->ctx, cond, false, false);
	cspv_tp_print_hoists(g);
	cspv_tp_indent(g);
	sappend(g->ctx->tp_out, "if (!(");
	cspv_tp_expr(g, cond, 0);
	sappend(g->ctx->tp_out, "))\n");
	cspv_tp_indent(g);
	sappend(g->ctx->tp_out, "\tbreak;\n");
	if (body->kind == CSPV_S_BLOCK) {
		for (int i = 0; i < (int)asize(body->u.block); i++) cspv_tp_stmt(g, body->u.block[i]);
	} else {
		cspv_tp_stmt(g, body);
	}
	cspv_tp_pop_shadows(g);
	g->indent--;
	cspv_tp_indent(g);
	sappend(g->ctx->tp_out, "}\n");
}

// A declaration initializer. HLSL only allows array "constructors" as brace
// initializers in declaration position, so print them that way there.
static void cspv_tp_init(cspv_tp* g, cspv_expr* init)
{
	if ((g->hlsl || g->msl) && init->kind == CSPV_E_CALL && init->u.call.array_size != -1) {
		cspv_type* elem = cspv_lookup_type(g->ctx, init->u.call.name);
		sappend(g->ctx->tp_out, "{ ");
		for (int i = 0; i < (int)asize(init->u.call.args); i++) {
			if (i) sappend(g->ctx->tp_out, ", ");
			cspv_tp_expr_to(g, init->u.call.args[i], elem, 2);
		}
		sappend(g->ctx->tp_out, " }");
		return;
	}
	cspv_tp_expr(g, init, 2);
}

// A declaration (with any `int i, j;` chain), no indent or trailing semicolon;
// shared between statement position and for-loop headers.
static void cspv_tp_decl_inline(cspv_tp* g, cspv_stmt* s)
{
	cspv_tp_var(g, s->u.decl.type, s->u.decl.name);
	apush(g->shadows, s->u.decl.name);
	if (s->u.decl.init) {
		sappend(g->ctx->tp_out, " = ");
		cspv_tp_init(g, s->u.decl.init);
	}
	for (cspv_stmt* n = s->u.decl.next_decl; n; n = n->u.decl.next_decl) {
		sappend(g->ctx->tp_out, ", ");
		sappend(g->ctx->tp_out, n->u.decl.name);
		if (n->u.decl.type->kind == CSPV_T_ARRAY) sfmt_append(g->ctx->tp_out, "[%d]", n->u.decl.type->cols);
		apush(g->shadows, n->u.decl.name);
		if (n->u.decl.init) {
			sappend(g->ctx->tp_out, " = ");
			cspv_tp_init(g, n->u.decl.init);
		}
	}
}

// Print any statement as a braced block (normalizes single-statement bodies).
static void cspv_tp_block(cspv_tp* g, cspv_stmt* s)
{
	cspv_tp_indent(g);
	sappend(g->ctx->tp_out, "{\n");
	g->indent++;
	cspv_tp_push_shadows(g);
	if (s->kind == CSPV_S_BLOCK) {
		for (int i = 0; i < (int)asize(s->u.block); i++) cspv_tp_stmt(g, s->u.block[i]);
	} else {
		cspv_tp_stmt(g, s);
	}
	cspv_tp_pop_shadows(g);
	g->indent--;
	cspv_tp_indent(g);
	sappend(g->ctx->tp_out, "}\n");
}

// `if` printer; caller has printed the indent. Recurses for `else if` chains.
static void cspv_tp_if(cspv_tp* g, cspv_stmt* s)
{
	sappend(g->ctx->tp_out, "if (");
	cspv_tp_expr(g, s->u.if_s.cond, 0);
	sappend(g->ctx->tp_out, ")\n");
	cspv_tp_block(g, s->u.if_s.then_s);
	if (s->u.if_s.else_s) {
		cspv_tp_indent(g);
		// An else-if whose condition computes atomics first nests in a block.
		cspv_stmt* el = s->u.if_s.else_s;
		bool nest = el->kind == CSPV_S_IF && (g->hlsl || g->msl) && cspv_tp_hoists(g->ctx, el->u.if_s.cond, false, false);
		if (el->kind == CSPV_S_IF && !nest) {
			sappend(g->ctx->tp_out, "else ");
			cspv_tp_if(g, s->u.if_s.else_s);
		} else {
			sappend(g->ctx->tp_out, "else\n");
			cspv_tp_block(g, s->u.if_s.else_s);
		}
	}
}

static void cspv_tp_stmt(cspv_tp* g, cspv_stmt* s)
{
	switch (s->kind) {
	case CSPV_S_BLOCK:
		cspv_tp_block(g, s);
		break;

	case CSPV_S_DECL:
		if ((g->hlsl || g->msl) && cspv_tp_stmt_hoists(g->ctx, s)) {
			// Each declarator on its own, after the atomics of its initializer, which may
			// use the ones before it.
			for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) {
				if (n->u.decl.init && cspv_tp_hoists(g->ctx, n->u.decl.init, false, false)) cspv_tp_print_hoists(g);
				cspv_tp_indent(g);
				cspv_tp_var(g, n->u.decl.type, n->u.decl.name);
				apush(g->shadows, n->u.decl.name);
				if (n->u.decl.init) {
					sappend(g->ctx->tp_out, " = ");
					cspv_tp_init(g, n->u.decl.init);
				}
				sappend(g->ctx->tp_out, ";\n");
			}
			break;
		}
		cspv_tp_indent(g);
		cspv_tp_decl_inline(g, s);
		sappend(g->ctx->tp_out, ";\n");
		break;

	case CSPV_S_EXPR:
		for (int k = 0; k < (int)asize(g->cs_sites); k++) {
			if (g->cs_sites[k] == s) {
				cspv_es_cs_emit_site(g, s, k);
				return;
			}
		}
		if ((g->hlsl || g->msl) && cspv_tp_hoists(g->ctx, s->u.expr, true, false)) cspv_tp_print_hoists(g);
		cspv_tp_indent(g);
		cspv_tp_expr(g, s->u.expr, 0);
		sappend(g->ctx->tp_out, ";\n");
		break;

	case CSPV_S_IF:
		if ((g->hlsl || g->msl) && cspv_tp_hoists(g->ctx, s->u.if_s.cond, false, false)) cspv_tp_print_hoists(g);
		cspv_tp_indent(g);
		cspv_tp_if(g, s);
		break;

	case CSPV_S_FOR: {
		// An initializer with atomics runs as a statement ahead of the loop, in a block that
		// keeps its declarations the loop's own; a condition with atomics moves into the body.
		bool hoist_init = (g->hlsl || g->msl) && s->u.for_s.init && cspv_tp_stmt_hoists(g->ctx, s->u.for_s.init);
		bool hoist_cond = (g->hlsl || g->msl) && s->u.for_s.cond && cspv_tp_hoists(g->ctx, s->u.for_s.cond, false, false);
		if (hoist_init) {
			cspv_tp_indent(g);
			sappend(g->ctx->tp_out, "{\n");
			g->indent++;
		}
		cspv_tp_push_shadows(g); // Header declarations scope over the body.
		if (hoist_init) cspv_tp_stmt(g, s->u.for_s.init);
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "for (");
		if (s->u.for_s.init && !hoist_init) {
			if (s->u.for_s.init->kind == CSPV_S_DECL) cspv_tp_decl_inline(g, s->u.for_s.init);
			else cspv_tp_expr(g, s->u.for_s.init->u.expr, 0);
		}
		sappend(g->ctx->tp_out, "; ");
		if (s->u.for_s.cond && !hoist_cond) cspv_tp_expr(g, s->u.for_s.cond, 0);
		sappend(g->ctx->tp_out, "; ");
		if (s->u.for_s.iter) cspv_tp_expr(g, s->u.for_s.iter, 0);
		sappend(g->ctx->tp_out, ")\n");
		if (hoist_cond) cspv_tp_cond_body(g, s->u.for_s.cond, s->u.for_s.body);
		else cspv_tp_block(g, s->u.for_s.body);
		cspv_tp_pop_shadows(g);
		if (hoist_init) {
			g->indent--;
			cspv_tp_indent(g);
			sappend(g->ctx->tp_out, "}\n");
		}
		break;
	}

	case CSPV_S_WHILE:
		if ((g->hlsl || g->msl) && cspv_tp_hoists(g->ctx, s->u.while_s.cond, false, false)) {
			cspv_tp_indent(g);
			sappend(g->ctx->tp_out, "while (true)\n");
			cspv_tp_cond_body(g, s->u.while_s.cond, s->u.while_s.body);
			break;
		}
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "while (");
		cspv_tp_expr(g, s->u.while_s.cond, 0);
		sappend(g->ctx->tp_out, ")\n");
		cspv_tp_block(g, s->u.while_s.body);
		break;

	case CSPV_S_DO:
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "do\n");
		cspv_tp_block(g, s->u.while_s.body);
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "while (");
		cspv_tp_expr(g, s->u.while_s.cond, 0);
		sappend(g->ctx->tp_out, ");\n");
		break;

	case CSPV_S_SWITCH: {
		// ES requires case labels to match the selector's signedness. (HLSL and
		// MSL have implicit conversions, so plain int labels are always fine.)
		cspv_type* st = cspv_tp_rtype(g, s->u.switch_s.sel);
		bool sel_uint = !g->hlsl && !g->msl && st && cspv_elem_type(st)->kind == CSPV_T_UINT;
		if ((g->hlsl || g->msl) && cspv_tp_hoists(g->ctx, s->u.switch_s.sel, false, false)) cspv_tp_print_hoists(g);
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "switch (");
		cspv_tp_expr(g, s->u.switch_s.sel, 0);
		sappend(g->ctx->tp_out, ")\n");
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "{\n");
		cspv_tp_push_shadows(g);
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			cspv_switch_group* grp = groups + i;
			for (int j = 0; j < (int)asize(grp->labels); j++) {
				cspv_tp_indent(g);
				if (sel_uint) sfmt_append(g->ctx->tp_out, "case %uu:\n", (uint32_t)grp->labels[j]);
				else sfmt_append(g->ctx->tp_out, "case %d:\n", (int32_t)grp->labels[j]);
			}
			if (grp->is_default) {
				cspv_tp_indent(g);
				sappend(g->ctx->tp_out, "default:\n");
			}
			g->indent++;
			for (int j = 0; j < (int)asize(grp->stmts); j++) cspv_tp_stmt(g, grp->stmts[j]);
			g->indent--;
		}
		cspv_tp_pop_shadows(g);
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "}\n");
		break;
	}

	case CSPV_S_RETURN:
		if ((g->hlsl || g->msl) && s->u.ret && cspv_tp_hoists(g->ctx, s->u.ret, false, false)) cspv_tp_print_hoists(g);
		cspv_tp_indent(g);
		if (s->u.ret) {
			sappend(g->ctx->tp_out, "return ");
			cspv_tp_expr(g, s->u.ret, 0); // Carries a `want` stamp (return type).
			sappend(g->ctx->tp_out, ";\n");
		} else {
			sappend(g->ctx->tp_out, "return;\n");
		}
		break;

	case CSPV_S_DISCARD:
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, g->msl ? "discard_fragment();\n" : "discard;\n");
		break;

	case CSPV_S_BREAK:
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "break;\n");
		break;

	case CSPV_S_CONTINUE:
		cspv_tp_indent(g);
		sappend(g->ctx->tp_out, "continue;\n");
		break;
	}
}

static void cspv_tp_func(cspv_tp* g, cspv_decl* d)
{
	// The vertex entry point is renamed; a synthesized main() wrapper applies
	// CF's clip-space fixups after it runs (see cspv_emit_glsl300).
	// Compute main is wrapped the same way, by the capture pass's prologue.
	bool is_vertex_main = g->ctx->stage == CSPV_STAGE_VERTEX && d->name == g_cspv_kw.kw_main;
	bool is_compute_main = g->es_cs && d->name == g_cspv_kw.kw_main;
	sfmt_append(g->ctx->tp_out, "%s %s(", cspv_type_name(d->type), is_vertex_main ? "cf_main_" : is_compute_main ? "cspv_main_" : d->name);
	cspv_tp_push_shadows(g);
	for (int i = 0; i < d->num_params; i++) {
		if (i) sappend(g->ctx->tp_out, ", ");
		if (d->params[i].qual == 1) sappend(g->ctx->tp_out, "out ");
		else if (d->params[i].qual == 2) sappend(g->ctx->tp_out, "inout ");
		cspv_tp_var(g, d->params[i].type, d->params[i].name);
		apush(g->shadows, d->params[i].name);
	}
	sappend(g->ctx->tp_out, d->body ? ")\n" : ");\n");
	if (d->body) cspv_tp_block(g, d->body);
	cspv_tp_pop_shadows(g);
}

// A prototype's definition (cspv_check_functions saw to it that there is one), without its
// body: what a forward declaration prints, parameter names included.
static cspv_decl cspv_tp_forward(cspv_ctx* ctx, cspv_decl* proto)
{
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC || d->name != proto->name || d->num_params != proto->num_params) continue;
		bool same = true;
		for (int p = 0; p < d->num_params; p++) {
			if (d->params[p].type != proto->params[p].type) same = false;
		}
		if (!same) continue;
		cspv_decl fwd = *d;
		fwd.body = NULL;
		return fwd;
	}
	return *proto;
}

// The slot a buffer block's emulation texture binds to: its rank by binding number
// among the stage's buffer blocks, matching the order the CF GLES backend binds
// u_{vs,fs}_storage_<slot> uniforms (cf_apply_vs_storage_buffers' "binding order").
static int cspv_es_ssbo_slot(cspv_ctx* ctx, cspv_decl* d)
{
	int slot = 0;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* o = ctx->decls + i;
		if (o->kind == CSPV_D_BLOCK && o->is_buffer && o->binding < d->binding) slot++;
	}
	return slot;
}

// The buffer-block decl behind an emulated storage member name, or NULL.
static cspv_decl* cspv_es_ssbo_member_decl(cspv_ctx* ctx, const char* name)
{
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK && d->is_buffer && d->num_members == 1 && d->member_names[0] == name) return d;
	}
	return NULL;
}

// Names that hide an emulated storage member within the current function: parameters and
// locals collected as the walk descends. Append-only per function -- over-shadowing can
// only SUPPRESS a validation error (the GL compile then reports it), never invent one.
static bool cspv_es_shadowed(cspv_ctx* ctx, const char* name)
{
	for (int i = 0; i < (int)asize(ctx->es_shadows); i++) {
		if (ctx->es_shadows[i] == name) return true;
	}
	return false;
}

// True when `e` is an index into an emulated storage member (and not shadowed).
static bool cspv_es_is_ssbo_index(cspv_ctx* ctx, cspv_expr* e)
{
	return e->kind == CSPV_E_INDEX && e->u.index.base->kind == CSPV_E_REF
		&& !cspv_es_shadowed(ctx, e->u.index.base->u.name)
		&& cspv_es_ssbo_member_decl(ctx, e->u.index.base->u.name) != 0;
}

// Rejects a call of an intrinsic GLSL ES 3.00 lacks: the integer bit ops, which came with
// ES 3.10. A user function of the same name is fine.
static void cspv_es_check_intrinsic(cspv_ctx* ctx, cspv_expr* e)
{
	const char* n = e->u.call.name;
	if (e->u.call.array_size != -1 || map_get(ctx->functions, (uint64_t)(uintptr_t)n)) return;
	cspv_intrin* in = map_get_ptr(g_cspv_intrins, (uint64_t)(uintptr_t)n);
	if (in && in->kind == CSPV_INTRIN_BITS) {
		cspv_errorf(ctx, e->line, "'%s' is not available in GLSL ES 3.00 output", n);
	}
}

// Emulated fetches only exist under an index: a bare reference (function argument,
// .length()) has no texture-side spelling, so reject it with a real message instead
// of letting the GL driver report an undeclared identifier. Writes get their own
// message too -- a texelFetch is not an lvalue, and the driver's complaint about the
// rewritten expression would be baffling.
static void cspv_es_validate_expr(cspv_ctx* ctx, cspv_expr* e, bool index_base)
{
	if (e->kind == CSPV_E_REF && !index_base && !cspv_es_shadowed(ctx, e->u.name) && cspv_es_ssbo_member_decl(ctx, e->u.name)) {
		cspv_errorf(ctx, e->line, "storage buffer array '%s' must be indexed directly in GLSL ES 3.00 output (it is emulated as a texture fetch)", e->u.name);
	}
	switch (e->kind) {
	case CSPV_E_BINARY:
		if ((e->u.bin.op == '=' || cspv_is_assign_op(e->u.bin.op)) && cspv_es_is_ssbo_index(ctx, e->u.bin.l)) {
			cspv_errorf(ctx, e->line, "storage buffers are readonly in GLSL ES 3.00 output (emulated as texture fetches)");
		}
		cspv_es_validate_expr(ctx, e->u.bin.l, false);
		cspv_es_validate_expr(ctx, e->u.bin.r, false);
		break;
	case CSPV_E_UNARY:
		if ((e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC) && cspv_es_is_ssbo_index(ctx, e->u.un.e)) {
			cspv_errorf(ctx, e->line, "storage buffers are readonly in GLSL ES 3.00 output (emulated as texture fetches)");
		}
		cspv_es_validate_expr(ctx, e->u.un.e, false);
		break;
	case CSPV_E_COND:
		cspv_es_validate_expr(ctx, e->u.cond.c, false);
		cspv_es_validate_expr(ctx, e->u.cond.a, false);
		cspv_es_validate_expr(ctx, e->u.cond.b, false);
		break;
	case CSPV_E_CALL:
		cspv_es_check_intrinsic(ctx, e);
		for (int i = 0; i < (int)asize(e->u.call.args); i++) cspv_es_validate_expr(ctx, e->u.call.args[i], false);
		break;
	case CSPV_E_LENGTH:
		if (e->u.member.base->kind == CSPV_E_REF && !cspv_es_shadowed(ctx, e->u.member.base->u.name) && cspv_es_ssbo_member_decl(ctx, e->u.member.base->u.name)) {
			cspv_errorf(ctx, e->line, "'.length()' is not supported on storage buffers in GLSL ES 3.00 output");
		}
		cspv_es_validate_expr(ctx, e->u.member.base, false);
		break;
	case CSPV_E_MEMBER: cspv_es_validate_expr(ctx, e->u.member.base, false); break;
	case CSPV_E_INDEX:
		cspv_es_validate_expr(ctx, e->u.index.base, e->u.index.base->kind == CSPV_E_REF);
		cspv_es_validate_expr(ctx, e->u.index.index, false);
		break;
	default: break;
	}
}

static void cspv_es_validate_stmt(cspv_ctx* ctx, cspv_stmt* s)
{
	switch (s->kind) {
	case CSPV_S_BLOCK: for (int i = 0; i < (int)asize(s->u.block); i++) cspv_es_validate_stmt(ctx, s->u.block[i]); break;
	case CSPV_S_DECL:
		for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) {
			if (n->u.decl.init) cspv_es_validate_expr(ctx, n->u.decl.init, false);
			apush(ctx->es_shadows, n->u.decl.name);
		}
		break;
	case CSPV_S_EXPR: cspv_es_validate_expr(ctx, s->u.expr, false); break;
	case CSPV_S_IF:
		cspv_es_validate_expr(ctx, s->u.if_s.cond, false);
		cspv_es_validate_stmt(ctx, s->u.if_s.then_s);
		if (s->u.if_s.else_s) cspv_es_validate_stmt(ctx, s->u.if_s.else_s);
		break;
	case CSPV_S_FOR:
		if (s->u.for_s.init) cspv_es_validate_stmt(ctx, s->u.for_s.init);
		if (s->u.for_s.cond) cspv_es_validate_expr(ctx, s->u.for_s.cond, false);
		if (s->u.for_s.iter) cspv_es_validate_expr(ctx, s->u.for_s.iter, false);
		cspv_es_validate_stmt(ctx, s->u.for_s.body);
		break;
	case CSPV_S_WHILE: case CSPV_S_DO:
		cspv_es_validate_expr(ctx, s->u.while_s.cond, false);
		cspv_es_validate_stmt(ctx, s->u.while_s.body);
		break;
	case CSPV_S_SWITCH: {
		cspv_es_validate_expr(ctx, s->u.switch_s.sel, false);
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			for (int j = 0; j < (int)asize(groups[i].stmts); j++) cspv_es_validate_stmt(ctx, groups[i].stmts[j]);
		}
		break;
	}
	case CSPV_S_RETURN: if (s->u.ret) cspv_es_validate_expr(ctx, s->u.ret, false); break;
	default: break;
	}
}

// GLSL ES 3.00 compute: one walk serves two passes. With `g` NULL it validates (every error
// fires here, before anything is allocated); with `g` it collects the write sites -- the
// statement into g->cs_sites, the description into reflection.write_sites -- and the images
// read as textures. Shadows accumulate per function in ctx->es_shadows, as for vs/fs.
typedef struct cspv_es_cs_walk
{
	cspv_ctx* ctx;
	cspv_tp* g;
	bool in_main;
	int loops;
} cspv_es_cs_walk;

static void cspv_es_cs_expr(cspv_es_cs_walk* w, cspv_expr* e);

static void cspv_es_cs_expr_list(cspv_es_cs_walk* w, cspv_expr** list)
{
	for (int i = 0; i < (int)asize(list); i++) cspv_es_cs_expr(w, list[i]);
}

// The non-destination parts of a buffer write's lvalue: the index expressions along its path.
static void cspv_es_cs_lvalue(cspv_es_cs_walk* w, cspv_expr* e)
{
	if (e->kind == CSPV_E_INDEX) {
		if (!cspv_es_buffer_array(w->ctx, e->u.index.base, w->ctx->es_shadows)) cspv_es_cs_lvalue(w, e->u.index.base);
		cspv_es_cs_expr(w, e->u.index.index);
	} else if (e->kind == CSPV_E_MEMBER) {
		cspv_es_cs_lvalue(w, e->u.member.base);
	}
}

static void cspv_es_cs_expr(cspv_es_cs_walk* w, cspv_expr* e)
{
	cspv_ctx* ctx = w->ctx;
	switch (e->kind) {
	case CSPV_E_REF:
		if (cspv_es_buffer_array(ctx, e, ctx->es_shadows)) {
			cspv_errorf(ctx, e->line, "storage buffer array '%s' must be indexed directly in a compute shader on GLES3 (line %d)", e->u.name, e->line);
		}
		break;
	case CSPV_E_MEMBER:
		if (cspv_es_buffer_array(ctx, e, ctx->es_shadows)) {
			cspv_errorf(ctx, e->line, "storage buffer array '%s' must be indexed directly in a compute shader on GLES3 (line %d)", e->u.member.member, e->line);
		}
		cspv_es_cs_expr(w, e->u.member.base);
		break;
	case CSPV_E_LENGTH:
		if (cspv_es_buffer_array(ctx, e->u.member.base, ctx->es_shadows)) {
			cspv_errorf(ctx, e->line, "compute shaders using '.length()' on a storage buffer cannot run on GLES3 (line %d): pass the count in a uniform", e->line);
		}
		cspv_es_cs_expr(w, e->u.member.base);
		break;
	case CSPV_E_INDEX:
		if (!cspv_es_buffer_array(ctx, e->u.index.base, ctx->es_shadows)) cspv_es_cs_expr(w, e->u.index.base);
		cspv_es_cs_expr(w, e->u.index.index);
		break;
	case CSPV_E_BINARY: {
		cspv_expr* lval = NULL;
		cspv_decl* d = NULL;
		if (cspv_es_cs_write(ctx, e, ctx->es_shadows, &lval, &d)) {
			cspv_errorf(ctx, e->line, "a storage-buffer write inside an expression cannot run on GLES3 (line %d): make the assignment its own statement", e->line);
		}
		cspv_es_cs_expr(w, e->u.bin.l);
		cspv_es_cs_expr(w, e->u.bin.r);
		break;
	}
	case CSPV_E_UNARY: {
		cspv_expr* lval = NULL;
		cspv_decl* d = NULL;
		if (cspv_es_cs_write(ctx, e, ctx->es_shadows, &lval, &d)) {
			cspv_errorf(ctx, e->line, "a storage-buffer write inside an expression cannot run on GLES3 (line %d): make the assignment its own statement", e->line);
		}
		cspv_es_cs_expr(w, e->u.un.e);
		break;
	}
	case CSPV_E_COND:
		cspv_es_cs_expr(w, e->u.cond.c);
		cspv_es_cs_expr(w, e->u.cond.a);
		cspv_es_cs_expr(w, e->u.cond.b);
		break;
	case CSPV_E_CALL: {
		const char* n = e->u.call.name;
		cspv_es_check_intrinsic(ctx, e);
		if (e->u.call.array_size == -1) {
			if (!strcmp(n, "barrier") || !strncmp(n, "memoryBarrier", 13) || !strcmp(n, "groupMemoryBarrier")) {
				cspv_errorf(ctx, e->line, "compute shaders using '%s' cannot run on GLES3 (line %d)", n, e->line);
			}
			if (!strncmp(n, "atomic", 6) || !strncmp(n, "imageAtomic", 11) || !strncmp(n, "subgroup", 8)) {
				cspv_errorf(ctx, e->line, "compute shaders using '%s' cannot run on GLES3 (line %d)", n, e->line);
			}
			if (!strcmp(n, "imageStore")) {
				cspv_errorf(ctx, e->line, "imageStore inside an expression cannot run on GLES3 (line %d): make it its own statement", e->line);
			}
			if (!strcmp(n, "imageLoad") || !strcmp(n, "imageSize")) {
				cspv_decl* img = cspv_es_image_decl(ctx, e->u.call.args[0]);
				if (!img) cspv_errorf(ctx, e->line, "'%s' must name a storage image directly in a compute shader on GLES3 (line %d)", n, e->line);
				if (w->g) {
					bool seen = false;
					for (int i = 0; i < (int)asize(ctx->reflection.loaded_images); i++) {
						if (ctx->reflection.loaded_images[i] == img->name) seen = true;
					}
					if (!seen) apush(ctx->reflection.loaded_images, img->name);
				}
				for (int i = 1; i < (int)asize(e->u.call.args); i++) cspv_es_cs_expr(w, e->u.call.args[i]);
				break;
			}
		}
		cspv_es_cs_expr_list(w, e->u.call.args);
		break;
	}
	default: break;
	}
}

static void cspv_es_cs_site(cspv_es_cs_walk* w, cspv_stmt* s)
{
	cspv_ctx* ctx = w->ctx;
	cspv_expr* e = s->u.expr;
	cspv_expr* lval = NULL;
	cspv_decl* d = NULL;
	int kind = cspv_es_cs_write(ctx, e, ctx->es_shadows, &lval, &d);
	if (!w->in_main) {
		cspv_errorf(ctx, e->line, "a storage write outside main() cannot run on GLES3 (line %d): move the write into main", e->line);
	}
	if (w->loops) {
		cspv_errorf(ctx, e->line, "a storage write inside a loop cannot run on GLES3 (line %d): each write site can capture one write per invocation", e->line);
	}
	CSPV_WriteSite site;
	memset(&site, 0, sizeof(site));
	if (kind == 1) {
		cspv_decl* img = cspv_es_image_decl(ctx, e->u.call.args[0]);
		if (!img) cspv_errorf(ctx, e->line, "imageStore must name a storage image directly in a compute shader on GLES3 (line %d)", e->line);
		cspv_es_cs_expr(w, e->u.call.args[1]);
		cspv_es_cs_expr(w, e->u.call.args[2]);
		site.kind = CSPV_WRITE_IMAGE;
		site.name = img->name;
		site.set = img->set;
		site.binding = img->binding;
		site.rank = cspv_es_image_rank(ctx, img);
		site.words = 4;
		site.image_format = img->type->cols;
		site.type = (img->type->cols == 32 || img->type->cols == 33) ? CSPV_WRITE_UINT : CSPV_WRITE_FLOAT;
	} else {
		site.words = cspv_es_cs_check_buffer_write(ctx, lval, ctx->es_shadows);
		cspv_es_cs_lvalue(w, lval);
		if (e->kind == CSPV_E_BINARY) cspv_es_cs_expr(w, e->u.bin.r);
		site.kind = CSPV_WRITE_BUFFER;
		site.name = d->instance_name ? d->instance_name : d->member_names[0];
		site.set = d->set;
		site.binding = d->binding;
		site.rank = cspv_es_buffer_rank(ctx, d);
		site.type = CSPV_WRITE_UINT;
	}
	if (w->g) {
		apush(w->g->cs_sites, s);
		apush(ctx->reflection.write_sites, site);
	}
}

static void cspv_es_cs_stmt(cspv_es_cs_walk* w, cspv_stmt* s)
{
	cspv_ctx* ctx = w->ctx;
	switch (s->kind) {
	case CSPV_S_BLOCK: for (int i = 0; i < (int)asize(s->u.block); i++) cspv_es_cs_stmt(w, s->u.block[i]); break;
	case CSPV_S_DECL:
		for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) {
			if (n->u.decl.init) cspv_es_cs_expr(w, n->u.decl.init);
			apush(ctx->es_shadows, n->u.decl.name);
		}
		break;
	case CSPV_S_EXPR: {
		cspv_expr* lval = NULL;
		cspv_decl* d = NULL;
		if (cspv_es_cs_write(ctx, s->u.expr, ctx->es_shadows, &lval, &d)) cspv_es_cs_site(w, s);
		else cspv_es_cs_expr(w, s->u.expr);
		break;
	}
	case CSPV_S_IF:
		cspv_es_cs_expr(w, s->u.if_s.cond);
		cspv_es_cs_stmt(w, s->u.if_s.then_s);
		if (s->u.if_s.else_s) cspv_es_cs_stmt(w, s->u.if_s.else_s);
		break;
	case CSPV_S_FOR:
		if (s->u.for_s.init) cspv_es_cs_stmt(w, s->u.for_s.init);
		w->loops++;
		if (s->u.for_s.cond) cspv_es_cs_expr(w, s->u.for_s.cond);
		if (s->u.for_s.iter) cspv_es_cs_expr(w, s->u.for_s.iter);
		cspv_es_cs_stmt(w, s->u.for_s.body);
		w->loops--;
		break;
	case CSPV_S_WHILE: case CSPV_S_DO:
		w->loops++;
		cspv_es_cs_expr(w, s->u.while_s.cond);
		cspv_es_cs_stmt(w, s->u.while_s.body);
		w->loops--;
		break;
	case CSPV_S_SWITCH: {
		cspv_es_cs_expr(w, s->u.switch_s.sel);
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			for (int j = 0; j < (int)asize(groups[i].stmts); j++) cspv_es_cs_stmt(w, groups[i].stmts[j]);
		}
		break;
	}
	case CSPV_S_RETURN: if (s->u.ret) cspv_es_cs_expr(w, s->u.ret); break;
	default: break;
	}
}

static void cspv_es_cs_walk_all(cspv_ctx* ctx, cspv_tp* g)
{
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC || !d->body) continue;
		aclear(ctx->es_shadows);
		for (int p = 0; p < d->num_params; p++) apush(ctx->es_shadows, d->params[p].name);
		cspv_es_cs_walk w;
		w.ctx = ctx;
		w.g = g;
		w.in_main = d->name == g_cspv_kw.kw_main;
		w.loops = 0;
		cspv_es_cs_stmt(&w, d->body);
	}
}

static void cspv_es_cs_validate(cspv_ctx* ctx)
{
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_SHARED) {
			cspv_errorf(ctx, d->line, "compute shaders using 'shared' cannot run on GLES3 (line %d)", d->line);
		}
		// The capture pass records 2D texel targets only.
		if (d->kind == CSPV_D_OPAQUE && d->type->kind == CSPV_T_IMAGE2D && d->type->rows == CSPV_IDIM_3D) {
			cspv_errorf(ctx, d->line, "compute shaders using image3D '%s' cannot run on GLES3 (line %d)", d->name, d->line);
		}
		if (d->kind == CSPV_D_BLOCK && d->is_buffer) {
			cspv_type* mt = d->num_members == 1 ? d->member_types[0] : NULL;
			if (!mt || mt->kind != CSPV_T_ARRAY || mt->cols != -1) {
				cspv_errorf(ctx, d->line, "compute shaders on GLES3 need buffer block '%s' to hold a single runtime array (line %d)", d->name, d->line);
			}
			if (cspv_es_has_bool(mt->elem)) {
				cspv_errorf(ctx, d->line, "bool values in storage buffers cannot run on GLES3 (line %d)", d->line);
			}
			int a = 0, s = 0;
			cspv_std430_layout(ctx, mt->elem, d->line, &a, &s);
		}
	}
	cspv_es_cs_walk_all(ctx, NULL);
}

// The capture pass's fixed prelude: outputs, dispatch uniforms, the renamed builtins, and the
// storage-word fetch helpers (1024-wide RGBA32UI textures, matching the GLES backend).
static void cspv_es_cs_prelude(cspv_tp* g)
{
	cspv_ctx* ctx = g->ctx;
	sappend(ctx->tp_out,
		"precision highp usampler2D;\n"
		"precision highp isampler2D;\n"
		"precision highp sampler2D;\n"
		"\n"
		"uniform int u_cspv_site;\n"
		"uniform ivec3 u_cspv_groups;\n"
		"uniform int u_cspv_grid_w;\n"
		"layout(location = 0) out highp uvec4 cspv_value;\n"
		"layout(location = 1) out highp ivec4 cspv_target;\n"
		"\n"
		"uvec3 cspv_gid;\n"
		"uvec3 cspv_lid;\n"
		"uvec3 cspv_wgid;\n"
		"uint cspv_lidx;\n"
		"uvec3 cspv_nwg;\n");
	bool any_buffer = false;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK && d->is_buffer) any_buffer = true;
	}
	if (any_buffer) {
		sappend(ctx->tp_out,
			"\n"
			"uvec4 cspv_texel(highp usampler2D s, int t) { return texelFetch(s, ivec2(t & 1023, t >> 10), 0); }\n"
			"uint cspv_word(highp usampler2D s, int w) { uvec4 t = cspv_texel(s, w >> 2); int c = w & 3; return c == 0 ? t.x : (c == 1 ? t.y : (c == 2 ? t.z : t.w)); }\n"
			"uvec2 cspv_pick2(uvec4 t, int w) { return (w & 2) == 0 ? t.xy : t.zw; }\n");
	}
}

// One buffer block's texture and element loader (after the struct declarations it may name).
static void cspv_es_cs_buffer(cspv_tp* g, cspv_decl* d)
{
	cspv_ctx* ctx = g->ctx;
	int rank = cspv_es_buffer_rank(ctx, d);
	cspv_type* et = d->member_types[0]->elem;
	int stride = cspv_es_words(ctx, et, d->line, NULL);
	sfmt_append(ctx->tp_out, "\nuniform highp usampler2D u_cs_storage_%d;\n", rank);
	if (et->kind == CSPV_T_ARRAY) sfmt_append(ctx->tp_out, "%s[%d]", cspv_tp_type_name(g, et->elem), et->cols);
	else sappend(ctx->tp_out, cspv_tp_type_name(g, et));
	sfmt_append(ctx->tp_out, " cspv_ld_%d(int i) { int w = i * %d; return ", rank, stride);
	cspv_es_load_expr(g, et, 0, rank);
	sappend(ctx->tp_out, "; }\n");
}

// The synthesized entry point: zero the outputs, find this fragment's invocation, rebuild the
// compute builtins from it, and run the shader's main.
static void cspv_es_cs_main(cspv_tp* g)
{
	cspv_ctx* ctx = g->ctx;
	int* ls = ctx->local_size;
	int lx = ls[0] > 0 ? ls[0] : 1, ly = ls[1] > 0 ? ls[1] : 1, lz = ls[2] > 0 ? ls[2] : 1;
	sfmt_append(ctx->tp_out,
		"\nvoid main()\n"
		"{\n"
		"\tcspv_value = uvec4(0u);\n"
		"\tcspv_target = ivec4(0);\n"
		"\tivec3 cspv_ls = ivec3(%d, %d, %d);\n"
		"\tivec3 cspv_ext = u_cspv_groups * cspv_ls;\n"
		"\tint cspv_l = int(gl_FragCoord.y) * u_cspv_grid_w + int(gl_FragCoord.x);\n"
		"\tif (cspv_l >= cspv_ext.x * cspv_ext.y * cspv_ext.z) return;\n"
		"\tivec3 cspv_g = ivec3(cspv_l %% cspv_ext.x, (cspv_l / cspv_ext.x) %% cspv_ext.y, cspv_l / (cspv_ext.x * cspv_ext.y));\n"
		"\tcspv_gid = uvec3(cspv_g);\n"
		"\tcspv_wgid = uvec3(cspv_g / cspv_ls);\n"
		"\tcspv_lid = uvec3(cspv_g - (cspv_g / cspv_ls) * cspv_ls);\n"
		"\tcspv_lidx = cspv_lid.z * uint(cspv_ls.x * cspv_ls.y) + cspv_lid.y * uint(cspv_ls.x) + cspv_lid.x;\n"
		"\tcspv_nwg = uvec3(u_cspv_groups);\n"
		"\tcspv_main_();\n"
		"}\n", lx, ly, lz);
}

static void cspv_emit_glsl300(cspv_ctx* ctx)
{
	// Validate up front (before the emitter allocates anything, so an errorf
	// longjmp cannot leak): GLES 3.0 has no compute or storage images, and
	// storage buffers emulate as texture fetches within CF's documented shape.
	//
	// Compute runs as a CAPTURE pass: a fragment shader, one fragment per invocation
	// (laid out on a u_cspv_grid_w-wide grid), whose textual storage writes are the
	// numbered write sites of reflection.write_sites. The draw for site k records that
	// site's destination and raw value bits into cspv_target/cspv_value instead of
	// writing; the runtime then scatters them with point draws. Every read therefore
	// sees pre-dispatch contents. Storage buffers read through u_cs_storage_<rank>
	// (std430 words in a 1024-wide RGBA32UI texture), images through same-named samplers.
	bool cs = ctx->stage == CSPV_STAGE_COMPUTE;
	if (cs) cspv_es_cs_validate(ctx);
	for (int i = 0; i < (int)asize(ctx->decls) && !cs; i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK && d->is_buffer) {
			// The GLES backend mirrors each buffer into an RGBA32UI texture; the
			// emulation covers exactly CF's documented storage pattern -- an
			// anonymous readonly block holding one runtime array of 4-component
			// vectors (the same shape the vec4-column mat4 idiom produces).
			cspv_type* mt = d->num_members == 1 ? d->member_types[0] : NULL;
			bool tail_ok = mt && mt->kind == CSPV_T_ARRAY && mt->cols == -1
				&& mt->elem->kind == CSPV_T_VEC && mt->elem->cols == 4
				&& (mt->elem->elem->kind == CSPV_T_FLOAT || mt->elem->elem->kind == CSPV_T_UINT);
			if (!d->readonly || d->instance_name || !tail_ok) {
				cspv_errorf(ctx, d->line, "GLSL ES 3.00 output emulates storage buffers as texture fetches: buffer block '%s' must be anonymous, readonly, and hold a single runtime array of vec4 or uvec4 (pack scalars and matrices into vec4 columns)", d->name);
			}
			if (cspv_es_ssbo_slot(ctx, d) >= 4) {
				cspv_errorf(ctx, d->line, "GLSL ES 3.00 output supports at most 4 storage buffers per stage");
			}
		}
		if (d->kind == CSPV_D_OPAQUE && d->type->kind == CSPV_T_IMAGE2D) {
			cspv_errorf(ctx, d->line, "storage image '%s' is not supported in GLSL ES 3.00 output", d->name);
		}
	}
	for (int i = 0; i < (int)asize(ctx->decls) && !cs; i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC || !d->body) continue;
		aclear(ctx->es_shadows);
		for (int p = 0; p < d->num_params; p++) apush(ctx->es_shadows, d->params[p].name);
		cspv_es_validate_stmt(ctx, d->body);
	}

	cspv_tp gg;
	memset(&gg, 0, sizeof(gg));
	gg.ctx = ctx;
	cspv_tp* g = &gg;
	if (cs) {
		gg.es_cs = true;
		cspv_tp_rename(g, sintern("gl_GlobalInvocationID"), "cspv_gid");
		cspv_tp_rename(g, sintern("gl_LocalInvocationID"), "cspv_lid");
		cspv_tp_rename(g, sintern("gl_WorkGroupID"), "cspv_wgid");
		cspv_tp_rename(g, sintern("gl_LocalInvocationIndex"), "cspv_lidx");
		cspv_tp_rename(g, sintern("gl_NumWorkGroups"), "cspv_nwg");
		cspv_es_cs_walk_all(ctx, g);
	}

	// Builtin renames, plus canonical location-keyed varying names so the
	// separately-compiled vertex and fragment stages link by name.
	cspv_tp_rename(g, sintern("gl_VertexIndex"), "gl_VertexID");
	cspv_tp_rename(g, sintern("gl_InstanceIndex"), "gl_InstanceID");
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_INOUT) continue;
		bool varying = (ctx->stage == CSPV_STAGE_VERTEX && !d->is_input) ||
		               (ctx->stage == CSPV_STAGE_FRAGMENT && d->is_input);
		if (!varying) continue;
		char* nm = (char*)cspv_arena_alloc(&ctx->arena, 32);
		snprintf(nm, 32, "cf_v%d", d->location);
		cspv_tp_rename(g, d->name, nm);
	}

	// GL links both stages into one program whose unnamed-block members share a
	// single global namespace, so a vertex block and a fragment block that both
	// declare a member (e.g. u_shape_eye in CF's 3d shape shaders) fail to link.
	// An instance name scopes members to their block, restoring SPIR-V's
	// per-stage semantics; references pick up the qualifier via the rename
	// table. The GL-side block name (what glGetUniformBlockIndex sees) is
	// unaffected -- only member spellings change, and CF uploads by std140
	// offset, never by member name.
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || d->instance_name) continue;
		for (int j = 0; j < d->num_members; j++) {
			char* nm = (char*)cspv_arena_alloc(&ctx->arena, 192);
			snprintf(nm, 192, "cf_ubi_%s.%s", d->name, d->member_names[j]);
			cspv_tp_rename(g, d->member_names[j], nm);
		}
	}

	// Register emulated storage members for index-site rewriting, and emit the
	// shared coordinate helper (element i sits at texel i of a 1024-wide texture;
	// the width must match the GLES backend's CF_GLES_STORAGE_WIDTH).
	bool any_ssbo = false;
	for (int i = 0; i < (int)asize(ctx->decls) && !cs; i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || !d->is_buffer) continue;
		apush(g->es_ssbo_names, d->member_names[0]);
		apush(g->es_ssbo_slots, cspv_es_ssbo_slot(ctx, d));
		apush(g->es_ssbo_elems, d->member_types[0]->elem);
		any_ssbo = true;
	}

	// (sappend rather than sfmake: variadic macros reject empty argument lists
	// on gcc/clang, and these headers take no format arguments.)
	ctx->tp_out = NULL;
	sappend(ctx->tp_out, "#version 300 es\n\nprecision highp float;\nprecision highp int;\n");
	if (cs) cspv_es_cs_prelude(g);
	if (any_ssbo) sappend(ctx->tp_out, "\nivec2 cf_storage_coord(int i) { return ivec2(i & 1023, i >> 10); }\n");

	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		switch (d->kind) {
		case CSPV_D_STRUCT:
			sfmt_append(ctx->tp_out, "\nstruct %s\n{\n", d->name);
			for (int j = 0; j < (int)asize(d->type->field_types); j++) {
				spush(ctx->tp_out, '\t');
				cspv_tp_var(g, d->type->field_types[j], d->type->field_names[j]);
				sappend(ctx->tp_out, ";\n");
			}
			sappend(ctx->tp_out, "};\n");
			break;

		case CSPV_D_GLOBAL:
			if (d->is_const) sappend(ctx->tp_out, "const ");
			cspv_tp_var(g, d->type, d->name);
			if (d->init) {
				sappend(ctx->tp_out, " = ");
				cspv_tp_expr_to(g, d->init, d->type->kind == CSPV_T_ARRAY ? NULL : d->type, 2);
			}
			sappend(ctx->tp_out, ";\n");
			break;

		case CSPV_D_INOUT: {
			bool varying = (ctx->stage == CSPV_STAGE_VERTEX && !d->is_input) ||
			               (ctx->stage == CSPV_STAGE_FRAGMENT && d->is_input);
			if (varying) {
				// layout(location) on varyings is illegal in ES 3.00; stages link
				// by the canonical cf_v<location> names instead.
				if (d->flat) sappend(ctx->tp_out, "flat ");
				sappend(ctx->tp_out, d->is_input ? "in " : "out ");
				cspv_tp_var(g, d->type, cspv_tp_name(g, d->name));
			} else {
				sfmt_append(ctx->tp_out, "layout(location = %d) %s ", d->location, d->is_input ? "in" : "out");
				cspv_tp_var(g, d->type, d->name);
			}
			sappend(ctx->tp_out, ";\n");
			break;
		}

		case CSPV_D_BLOCK:
			if (d->is_buffer && cs) {
				cspv_es_cs_buffer(g, d);
				break;
			}
			if (d->is_buffer) {
				// Emulated SSBO: the GLES backend mirrors the buffer into an RGBA32UI
				// texture and binds it to this sampler by name at draw time (see
				// s_apply_storage_textures in the CF GLES backend).
				sfmt_append(ctx->tp_out, "uniform highp usampler2D u_%s_storage_%d;\n",
					ctx->stage == CSPV_STAGE_VERTEX ? "vs" : "fs", cspv_es_ssbo_slot(ctx, d));
				break;
			}
			// Stage-prefixed: GLES links vertex and fragment into one program with a
			// single block namespace, and CF names both stages' blocks uniform_block.
			// Reflection keeps the canonical name; the GL-side name carries the stage.
			sfmt_append(ctx->tp_out, "\nlayout(std140) uniform %s%s\n{\n",
				ctx->stage == CSPV_STAGE_VERTEX ? "cf_vs_" : "cf_fs_", d->name);
			for (int j = 0; j < d->num_members; j++) {
				spush(ctx->tp_out, '\t');
				cspv_tp_var(g, d->member_types[j], d->member_names[j]);
				sappend(ctx->tp_out, ";\n");
			}
			if (d->instance_name) sfmt_append(ctx->tp_out, "} %s;\n", d->instance_name);
			else sfmt_append(ctx->tp_out, "} cf_ubi_%s;\n", d->name); // See member rename above.
			break;

		case CSPV_D_OPAQUE:
			if (d->type->kind == CSPV_T_IMAGE2D) {
				// Compute only (validation rejects images elsewhere): a loaded image reads
				// as a texture of its own name; a write-only one has no ES declaration.
				if (cspv_es_name_in(ctx->reflection.loaded_images, d->name)) {
					bool u = d->type->cols == 32 || d->type->cols == 33;
					sfmt_append(ctx->tp_out, "uniform highp %s %s;\n", u ? "usampler2D" : "sampler2D", d->name);
				}
				break;
			}
			// Samplers get explicit highp: usampler2D has no default precision in
			// ES, and the lowp sampler2D default would degrade lookup precision.
			sfmt_append(ctx->tp_out, "uniform highp %s %s;\n", cspv_type_name(d->type), d->name);
			break;

		case CSPV_D_FUNC:
			spush(ctx->tp_out, '\n');
			cspv_tp_func(g, d);
			break;

		case CSPV_D_PROTO: {
			cspv_decl fwd = cspv_tp_forward(ctx, d);
			spush(ctx->tp_out, '\n');
			cspv_tp_func(g, &fwd);
			break;
		}

		case CSPV_D_SHARED:
			break; // Unreachable: compute was rejected above.
		}
	}

	if (ctx->stage == CSPV_STAGE_VERTEX) {
		// CF shaders target Vulkan clip-space conventions; convert depth
		// [0,w] -> [-w,w] and flip y for GL, exactly as SPIRV-Cross's
		// FIXUP_DEPTH_CONVENTION + FLIP_VERTEX_Y options did.
		sappend(ctx->tp_out,
			"\nvoid main()\n"
			"{\n"
			"\tcf_main_();\n"
			"\tgl_Position.z = 2.0 * gl_Position.z - gl_Position.w;\n"
			"\tgl_Position.y = -gl_Position.y;\n"
			"}\n");
	}

	if (cs) cspv_es_cs_main(g);

	afree(gg.rename_from);
	afree(gg.rename_to);
	afree(gg.shadows);
	afree(gg.shadow_marks);
	afree(gg.hoisted);
	afree(gg.hoisted_ids);
	afree(gg.es_ssbo_names);
	afree(gg.es_ssbo_slots);
	afree(gg.es_ssbo_elems);
	afree(gg.cs_sites);
}

//--------------------------------------------------------------------------------------------------
// HLSL SM 5.1 transpiler. Shares the statement/expression printer with the
// GLSL backend (cspv_tp with g->hlsl set); this section adds the call-site
// dialect (intrinsic renames, texture/buffer method syntax, constructor
// forms), resource declarations following SDL_GPU's D3D12 register contract
// (register index = SPIR-V binding, space = SPIR-V set, t/s/u/b by resource
// class), and stage IO wrappers (statics bridged by a synthesized main).
//
// Layout discipline: cbuffer members carry explicit packoffsets computed from
// the same std140 walk the SPIR-V path uses, and structs referenced by
// storage buffers gain explicit padding fields so HLSL's tightly-packed
// structured-buffer rules land every member on its std430 offset.

// HLSL element type behind an image's SPIR-V format enum (cspv_type.cols).
static const char* cspv_hlsl_image_elem(int format)
{
	switch (format) {
	case 1: return "float4";        // rgba32f
	case 2: return "float4";        // rgba16f
	case 3: return "float";         // r32f
	case 4: return "unorm float4";  // rgba8
	case 6: return "float2";        // rg32f
	case 7: return "float2";        // rg16f
	case 9: return "float";         // r16f
	case 13: return "unorm float2"; // rg8
	case 15: return "unorm float";  // r8
	case 32: return "uint4";        // rgba8ui
	case 33: return "uint";         // r32ui
	default: return "float4";
	}
}

// Components an image of a SPIR-V format holds. HLSL images of fewer than four read and write
// that many, where GLSL's imageLoad/imageStore always take a 4-component texel.
static int cspv_image_components(int format)
{
	switch (format) {
	case 3: case 9: case 15: case 33: return 1; // r32f, r16f, r8, r32ui
	case 6: case 7: case 13: return 2;          // rg32f, rg16f, rg8
	default: return 4;
	}
}

// Intrinsics that carry over with only a rename. Returns NULL when the name
// is identical or needs structural treatment in cspv_hlsl_call.
static const char* cspv_hlsl_intrin_rename(const char* name)
{
	if (!strcmp(name, "mix")) return "lerp";
	if (!strcmp(name, "fract")) return "frac";
	if (!strcmp(name, "inversesqrt")) return "rsqrt";
	if (!strcmp(name, "dFdx")) return "ddx";
	if (!strcmp(name, "dFdy")) return "ddy";
	if (!strcmp(name, "mod")) return "cf_mod";
	if (!strcmp(name, "floatBitsToInt")) return "asint";
	if (!strcmp(name, "floatBitsToUint")) return "asuint";
	if (!strcmp(name, "intBitsToFloat")) return "asfloat";
	if (!strcmp(name, "uintBitsToFloat")) return "asfloat";
	if (!strcmp(name, "packUnorm4x8")) return "cf_packUnorm4x8";
	if (!strcmp(name, "packSnorm4x8")) return "cf_packSnorm4x8";
	if (!strcmp(name, "packUnorm2x16")) return "cf_packUnorm2x16";
	if (!strcmp(name, "packSnorm2x16")) return "cf_packSnorm2x16";
	if (!strcmp(name, "packHalf2x16")) return "cf_packHalf2x16";
	if (!strcmp(name, "unpackUnorm4x8")) return "cf_unpackUnorm4x8";
	if (!strcmp(name, "unpackSnorm4x8")) return "cf_unpackSnorm4x8";
	if (!strcmp(name, "unpackUnorm2x16")) return "cf_unpackUnorm2x16";
	if (!strcmp(name, "unpackSnorm2x16")) return "cf_unpackSnorm2x16";
	if (!strcmp(name, "unpackHalf2x16")) return "cf_unpackHalf2x16";
	return NULL;
}

// GLSL relational intrinsic -> HLSL component-wise operator, or NULL.
static const char* cspv_hlsl_relational_op(const char* name)
{
	if (!strcmp(name, "lessThan")) return "<";
	if (!strcmp(name, "lessThanEqual")) return "<=";
	if (!strcmp(name, "greaterThan")) return ">";
	if (!strcmp(name, "greaterThanEqual")) return ">=";
	if (!strcmp(name, "equal")) return "==";
	if (!strcmp(name, "notEqual")) return "!=";
	return NULL;
}

// GLSL atomic -> HLSL Interlocked (result-discarding forms; expression-position
// atomics are rejected by validation).
static const char* cspv_hlsl_atomic(const char* name)
{
	if (!strcmp(name, "atomicAdd")) return "InterlockedAdd";
	if (!strcmp(name, "atomicMin")) return "InterlockedMin";
	if (!strcmp(name, "atomicMax")) return "InterlockedMax";
	if (!strcmp(name, "atomicAnd")) return "InterlockedAnd";
	if (!strcmp(name, "atomicOr")) return "InterlockedOr";
	if (!strcmp(name, "atomicXor")) return "InterlockedXor";
	return NULL;
}

// HLSL/MSL texture object types per sampler dim. Shadow samplers pair a plain 2D texture
// with a comparison sampler state; the dim only changes the texture object for the rest.
static const char* cspv_hlsl_sampler_tex(const cspv_type* t)
{
	switch (t->cols) {
	case CSPV_SDIM_CUBE: return "TextureCube<float4>";
	case CSPV_SDIM_3D: return "Texture3D<float4>";
	case CSPV_SDIM_2D_ARRAY: return "Texture2DArray<float4>";
	case CSPV_SDIM_2D_SHADOW: return "Texture2D<float4>";
	case CSPV_SDIM_CUBE_SHADOW: return "TextureCube<float4>";
	case CSPV_SDIM_2D_ARRAY_SHADOW: return "Texture2DArray<float4>";
	default: return t->elem && t->elem->kind == CSPV_T_UINT ? "Texture2D<uint4>" : "Texture2D<float4>";
	}
}

static const char* cspv_hlsl_sampler_smp(const cspv_type* t)
{
	return t->cols == CSPV_SDIM_2D_SHADOW || t->cols == CSPV_SDIM_CUBE_SHADOW || t->cols == CSPV_SDIM_2D_ARRAY_SHADOW
		? "SamplerComparisonState" : "SamplerState";
}

static const char* cspv_msl_sampler_tex(const cspv_type* t)
{
	switch (t->cols) {
	case CSPV_SDIM_CUBE: return "texturecube<float>";
	case CSPV_SDIM_3D: return "texture3d<float>";
	case CSPV_SDIM_2D_ARRAY: return "texture2d_array<float>";
	case CSPV_SDIM_2D_SHADOW: return "depth2d<float>";
	case CSPV_SDIM_CUBE_SHADOW: return "depthcube<float>";
	case CSPV_SDIM_2D_ARRAY_SHADOW: return "depth2d_array<float>";
	default: return t->elem && t->elem->kind == CSPV_T_UINT ? "texture2d<uint>" : "texture2d<float>";
	}
}

// An atomic whose result is used, as the statement computing it into cf_at<t>: Interlocked*
// return the original value through their last parameter.
static void cspv_hlsl_atomic_hoist(cspv_tp* g, cspv_expr* e, int t)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	const char* name = e->u.call.name;
	CK_DYNA cspv_expr** args = e->u.call.args;
	const char* fn = cspv_hlsl_atomic(name);
	if (!fn) fn = !strcmp(name, "atomicExchange") ? "InterlockedExchange" : "InterlockedCompareExchange";
	sfmt_append(*out, "%s cf_at%d; %s(", cspv_hlsl_type_name(e->rtype), t, fn);
	for (int i = 0; i < (int)asize(args); i++) {
		if (i) sappend(*out, ", ");
		cspv_tp_expr(g, args[i], 2);
	}
	sfmt_append(*out, ", cf_at%d);\n", t);
}

static void cspv_hlsl_call(cspv_tp* g, cspv_expr* e)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	const char* name = e->u.call.name;
	CK_DYNA cspv_expr** args = e->u.call.args;
	int argc = (int)asize(args);

	// Array constructors only appear as declaration initializers (validated);
	// cspv_tp_init handles them before reaching here.

	// Type constructors.
	cspv_type* ctor = cspv_lookup_type(g->ctx, name);
	if (ctor && e->u.call.array_size == -1) {
		if (ctor->kind == CSPV_T_STRUCT) {
			sfmt_append(*out, "cf_make_%s(", ctor->name);
			for (int i = 0; i < argc; i++) {
				if (i) sappend(*out, ", ");
				cspv_tp_expr(g, args[i], 2);
			}
			spush(*out, ')');
			return;
		}
		if (ctor->kind == CSPV_T_MAT) {
			cspv_type* a0 = argc ? cspv_tp_rtype(g, args[0]) : NULL;
			if (argc == 1 && a0 && a0->kind == CSPV_T_MAT) {
				// matN(matM): a cast shrinks; FXC has no widening cast, so cf_mat<N>_from<M>
				// fills in the identity.
				if (a0->cols < ctor->cols) sfmt_append(*out, "cf_mat%d_from%d(", ctor->cols, a0->cols);
				else sfmt_append(*out, "(%s)(", cspv_hlsl_type_name(ctor));
				cspv_tp_expr(g, args[0], 0);
				spush(*out, ')');
				return;
			}
			if (argc == 1 && !(a0 && a0->kind == CSPV_T_VEC)) {
				// matN(scalar): diagonal matrix.
				sfmt_append(*out, "cf_diag%d(", ctor->cols);
				cspv_tp_expr(g, args[0], 0);
				spush(*out, ')');
				return;
			}
			// GLSL matrix constructors fill columns; HLSL's fill rows. Row-fill
			// then transpose (FXC folds this for constant arguments).
			sfmt_append(*out, "transpose(%s(", cspv_hlsl_type_name(ctor));
			for (int i = 0; i < argc; i++) {
				if (i) sappend(*out, ", ");
				cspv_tp_expr(g, args[i], 2);
			}
			sappend(*out, "))");
			return;
		}
		if (argc == 1) {
			// Conversion, splat, or truncation: C-style cast covers all three
			// (HLSL constructor syntax rejects float3(1.0) and float3(v4)).
			sfmt_append(*out, "(%s)(", cspv_hlsl_type_name(ctor));
			cspv_tp_expr(g, args[0], 0);
			spush(*out, ')');
			return;
		}
		sfmt_append(*out, "%s(", cspv_hlsl_type_name(ctor));
		for (int i = 0; i < argc; i++) {
			if (i) sappend(*out, ", ");
			cspv_tp_expr(g, args[i], 2);
		}
		spush(*out, ')');
		return;
	}

	// Texture builtins: the sampler argument is always a plain reference
	// (global uniform or function parameter), split into _tex/_smp pairs.
	// Compute has no derivatives, so implicit-lod sampling lowers to lod 0
	// there (FXC hard-errors on Sample in cs profiles; DXC/Vulkan tolerated it).
	if (argc >= 1 && args[0]->kind == CSPV_E_REF && args[0]->rtype && args[0]->rtype->kind == CSPV_T_SAMPLER2D) {
		const char* s = args[0]->u.name;
		bool no_gradients = g->ctx->stage != CSPV_STAGE_FRAGMENT; // Vertex and compute have no derivatives.
		int hdim = args[0]->rtype->cols;
		bool shadow = hdim == CSPV_SDIM_2D_SHADOW || hdim == CSPV_SDIM_CUBE_SHADOW ||
		              hdim == CSPV_SDIM_2D_ARRAY_SHADOW;
		if (shadow && (!strcmp(name, "texture") || !strcmp(name, "textureLod") || !strcmp(name, "textureGrad"))) {
			// Comparison sampling: split the coords + reference (vec3 -> xy/z for 2D,
			// vec4 -> xyz/w for cube and 2D array -- for Texture2DArray the location's z
			// is the array layer, exactly GLSL's P.z). The coordinate expression is
			// emitted twice, so it must be side-effect free -- true of every shader in
			// practice, and of everything the checker accepts today. Level-zero on
			// purpose: shadow maps are single-mip, and SampleCmp needs gradients that
			// vertex/compute stages lack (textureLod's lod and textureGrad's gradients are
			// ignored, as level zero is the only mip a comparison fetch supports across
			// our targets).
			bool hwide = hdim == CSPV_SDIM_CUBE_SHADOW || hdim == CSPV_SDIM_2D_ARRAY_SHADOW;
			sfmt_append(*out, "%s_tex.SampleCmpLevelZero(%s_smp, (", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, hwide ? ").xyz, (" : ").xy, (");
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, hwide ? ").w)" : ").z)");
			return;
		}
		if (!strcmp(name, "texture")) {
			if (no_gradients) sfmt_append(*out, "%s_tex.SampleLevel(%s_smp, ", s, s);
			else sfmt_append(*out, "%s_tex.Sample(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			if (no_gradients) sappend(*out, ", 0");
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "textureLod")) {
			sfmt_append(*out, "%s_tex.SampleLevel(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ", ");
			cspv_tp_expr(g, args[2], 2);
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "textureGrad")) {
			// SampleGrad takes the gradients explicitly, so it needs no derivatives from
			// the stage and works in vertex and compute profiles as-is. Argument shapes
			// match GLSL's: float3 location + float2 gradients for Texture2DArray,
			// float3 gradients for TextureCube/Texture3D.
			sfmt_append(*out, "%s_tex.SampleGrad(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ", ");
			cspv_tp_expr(g, args[2], 2);
			sappend(*out, ", ");
			cspv_tp_expr(g, args[3], 2);
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "textureOffset")) {
			if (no_gradients) sfmt_append(*out, "%s_tex.SampleLevel(%s_smp, ", s, s);
			else sfmt_append(*out, "%s_tex.Sample(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			if (no_gradients) sappend(*out, ", 0");
			sappend(*out, ", ");
			cspv_tp_expr(g, args[2], 2);
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "texelFetch")) {
			// Load's coordinate carries the mip as its last component: int3(xy, mip)
			// for Texture2D, int4(xy + layer or xyz, mip) for Texture2DArray/Texture3D.
			bool hload4 = hdim == CSPV_SDIM_2D_ARRAY || hdim == CSPV_SDIM_3D;
			sfmt_append(*out, "%s_tex.Load(%s(", s, hload4 ? "int4" : "int3");
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ", ");
			cspv_tp_expr(g, args[2], 2);
			sappend(*out, "))");
			return;
		}
		if (!strcmp(name, "textureSize")) {
			sfmt_append(*out, "cf_texsize(%s_tex, ", s);
			cspv_tp_expr(g, args[1], 2);
			spush(*out, ')');
			return;
		}
	}

	// Image builtins. An image of fewer than four components loads as GLSL's 4-component texel,
	// with 0 for the missing color components and 1 for alpha, and stores only its own.
	if (!strcmp(name, "imageLoad") || !strcmp(name, "imageStore")) {
		cspv_type* it = args[0]->rtype;
		int n = it && it->kind == CSPV_T_IMAGE2D ? cspv_image_components(it->cols) : 4;
		bool u = it && (it->cols == 32 || it->cols == 33);
		bool load = !strcmp(name, "imageLoad");
		if (load && n < 4) sappend(*out, u ? "uint4(" : "float4(");
		cspv_tp_expr(g, args[0], 15);
		spush(*out, '[');
		cspv_tp_expr(g, args[1], 0);
		spush(*out, ']');
		if (load) {
			if (n == 1) sappend(*out, u ? ", 0u, 0u, 1u)" : ", 0.0, 0.0, 1.0)");
			else if (n == 2) sappend(*out, u ? ", 0u, 1u)" : ", 0.0, 1.0)");
			return;
		}
		sappend(*out, " = ");
		if (n < 4) {
			spush(*out, '(');
			cspv_tp_expr(g, args[2], 0);
			sappend(*out, n == 1 ? ").x" : ").xy");
		} else {
			cspv_tp_expr(g, args[2], 2);
		}
		return;
	}
	if (!strcmp(name, "imageSize")) {
		sappend(*out, "cf_imgsize(");
		cspv_tp_expr(g, args[0], 2);
		spush(*out, ')');
		return;
	}

	// Relational vector intrinsics -> component-wise operators.
	const char* rel = cspv_hlsl_relational_op(name);
	if (rel) {
		spush(*out, '(');
		cspv_tp_expr(g, args[0], 10);
		sfmt_append(*out, " %s ", rel);
		cspv_tp_expr(g, args[1], 11);
		spush(*out, ')');
		return;
	}
	if (!strcmp(name, "not")) {
		sappend(*out, "(!(");
		cspv_tp_expr(g, args[0], 0);
		sappend(*out, "))");
		return;
	}

	// Barriers.
	if (!strcmp(name, "barrier")) { sappend(*out, "GroupMemoryBarrierWithGroupSync()"); return; }
	if (!strcmp(name, "groupMemoryBarrier") || !strcmp(name, "memoryBarrierShared")) { sappend(*out, "GroupMemoryBarrier()"); return; }
	if (!strcmp(name, "memoryBarrier") || !strcmp(name, "memoryBarrierBuffer") || !strcmp(name, "memoryBarrierImage")) { sappend(*out, "DeviceMemoryBarrier()"); return; }

	// Atomics whose results go unused. (Those whose results are used are computed ahead of
	// their statements by cspv_hlsl_atomic_hoist.)
	const char* atomic = cspv_hlsl_atomic(name);
	if (atomic) {
		sfmt_append(*out, "%s(", atomic);
		cspv_tp_expr(g, args[0], 2);
		sappend(*out, ", ");
		cspv_tp_expr(g, args[1], 2);
		spush(*out, ')');
		return;
	}
	if (!strcmp(name, "atomicExchange")) {
		cspv_type* t = cspv_tp_rtype(g, args[1]);
		bool is_int = t && cspv_elem_type(t)->kind == CSPV_T_INT;
		sappend(*out, "InterlockedExchange(");
		cspv_tp_expr(g, args[0], 2);
		sappend(*out, ", ");
		cspv_tp_expr(g, args[1], 2);
		sfmt_append(*out, ", %s)", is_int ? "cf_atomic_scratch_i" : "cf_atomic_scratch_u");
		return;
	}
	if (!strcmp(name, "atomicCompSwap")) {
		sappend(*out, "InterlockedCompareStore(");
		cspv_tp_expr(g, args[0], 2);
		sappend(*out, ", ");
		cspv_tp_expr(g, args[1], 2);
		sappend(*out, ", ");
		cspv_tp_expr(g, args[2], 2);
		spush(*out, ')');
		return;
	}

	// Integer bit ops. countbits/firstbitlow/firstbithigh/reversebits return uint where
	// GLSL's counts and bit positions are int (no bit found is all ones, -1) and
	// bitfieldReverse keeps its operand's type. firstbithigh on an int finds the highest bit
	// that differs from the sign bit, as findMSB does. The bitfield ops call helpers.
	{
		const char* bit = NULL;
		if (!strcmp(name, "bitCount")) bit = "countbits";
		else if (!strcmp(name, "findLSB")) bit = "firstbitlow";
		else if (!strcmp(name, "findMSB")) bit = "firstbithigh";
		else if (!strcmp(name, "bitfieldReverse")) bit = "reversebits";
		if (bit && argc == 1) {
			cspv_type* at = cspv_tp_rtype(g, args[0]);
			int n = at ? cspv_num_components(at) : 1;
			bool to_int = strcmp(name, "bitfieldReverse") || (at && cspv_elem_type(at)->kind == CSPV_T_INT);
			if (to_int) sfmt_append(*out, "((%s)", cspv_hlsl_type_name(cspv_vec_type(g->ctx, g->ctx->t_int, n)));
			sfmt_append(*out, "%s(", bit);
			cspv_tp_expr(g, args[0], 0);
			sappend(*out, to_int ? "))" : ")");
			return;
		}
		if (!strcmp(name, "bitfieldExtract") || !strcmp(name, "bitfieldInsert")) {
			// The value operands are cast to the result's type: an integer literal would
			// otherwise match the int and uint overloads alike.
			cspv_type* vt = cspv_tp_rtype(g, args[0]);
			sappend(*out, !strcmp(name, "bitfieldExtract") ? "cf_bfe(" : "cf_bfi(");
			for (int i = 0; i < argc; i++) {
				bool value = vt && i < argc - 2;
				if (i) sappend(*out, ", ");
				if (value) sfmt_append(*out, "(%s)(", cspv_hlsl_type_name(vt));
				cspv_tp_expr(g, args[i], value ? 0 : 2);
				if (value) spush(*out, ')');
			}
			spush(*out, ')');
			return;
		}
	}

	// atan with two arguments is atan2.
	const char* rn = cspv_hlsl_intrin_rename(name);
	if (!rn && !strcmp(name, "atan") && argc == 2) rn = "atan2";

	// User function or remaining intrinsic: sampler-typed arguments expand into
	// their _tex/_smp pair (matching the expanded parameter lists).
	sfmt_append(*out, "%s(", rn ? rn : name);
	for (int i = 0; i < argc; i++) {
		if (i) sappend(*out, ", ");
		cspv_expr* a = args[i];
		if (a->kind == CSPV_E_REF && a->rtype && a->rtype->kind == CSPV_T_SAMPLER2D) {
			sfmt_append(*out, "%s_tex, %s_smp", a->u.name, a->u.name);
		} else {
			cspv_tp_expr(g, a, 2);
		}
	}
	spush(*out, ')');
}

// Validation walk: constructs the HLSL backend does not (yet) support. Runs
// before any printing so an errorf cannot leak printer state.
static void cspv_hlsl_validate_expr(cspv_ctx* ctx, cspv_expr* e, bool stmt_root);

static void cspv_hlsl_validate_expr_children(cspv_ctx* ctx, cspv_expr* e)
{
	switch (e->kind) {
	case CSPV_E_BINARY: cspv_hlsl_validate_expr(ctx, e->u.bin.l, false); cspv_hlsl_validate_expr(ctx, e->u.bin.r, false); break;
	case CSPV_E_UNARY: cspv_hlsl_validate_expr(ctx, e->u.un.e, false); break;
	case CSPV_E_COND:
		cspv_hlsl_validate_expr(ctx, e->u.cond.c, false);
		cspv_hlsl_validate_expr(ctx, e->u.cond.a, false);
		cspv_hlsl_validate_expr(ctx, e->u.cond.b, false);
		break;
	case CSPV_E_CALL:
		for (int i = 0; i < (int)asize(e->u.call.args); i++) cspv_hlsl_validate_expr(ctx, e->u.call.args[i], false);
		break;
	case CSPV_E_MEMBER: case CSPV_E_LENGTH: cspv_hlsl_validate_expr(ctx, e->u.member.base, false); break;
	case CSPV_E_INDEX: cspv_hlsl_validate_expr(ctx, e->u.index.base, false); cspv_hlsl_validate_expr(ctx, e->u.index.index, false); break;
	default: break;
	}
}

static void cspv_hlsl_validate_expr(cspv_ctx* ctx, cspv_expr* e, bool stmt_root)
{
	if (e->kind == CSPV_E_REF && !strcmp(e->u.name, "gl_NumWorkGroups")) {
		cspv_errorf(ctx, e->line, "gl_NumWorkGroups is not supported in HLSL output");
	}
	if (e->kind == CSPV_E_CALL) {
		const char* name = e->u.call.name;
		cspv_type* t = cspv_lookup_type(ctx, name);
		if (t && t->kind == CSPV_T_STRUCT) {
			// Struct constructors print as cf_make_<name> factory calls; the
			// factories only cover non-array fields.
			for (int i = 0; i < (int)asize(t->field_types); i++) {
				if (t->field_types[i]->kind == CSPV_T_ARRAY) {
					cspv_errorf(ctx, e->line, "constructors for structs with array fields are not supported in HLSL/MSL output ('%s')", name);
				}
			}
		}
		if (e->u.call.array_size != -1 && !stmt_root) {
			// stmt_root here means "declaration initializer position".
			cspv_errorf(ctx, e->line, "array constructors outside declaration initializers are not supported in HLSL output");
		}
	}
	cspv_hlsl_validate_expr_children(ctx, e);
}

static void cspv_hlsl_validate_stmt(cspv_ctx* ctx, cspv_stmt* s)
{
	switch (s->kind) {
	case CSPV_S_BLOCK: for (int i = 0; i < (int)asize(s->u.block); i++) cspv_hlsl_validate_stmt(ctx, s->u.block[i]); break;
	case CSPV_S_DECL:
		for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) {
			if (!n->u.decl.init) continue;
			cspv_hlsl_validate_expr(ctx, n->u.decl.init, true);
			cspv_tp_hoists(ctx, n->u.decl.init, false, true);
		}
		break;
	case CSPV_S_EXPR:
		cspv_hlsl_validate_expr(ctx, s->u.expr, true);
		cspv_tp_hoists(ctx, s->u.expr, true, true);
		break;
	case CSPV_S_IF:
		cspv_hlsl_validate_expr(ctx, s->u.if_s.cond, false);
		cspv_tp_hoists(ctx, s->u.if_s.cond, false, true);
		cspv_hlsl_validate_stmt(ctx, s->u.if_s.then_s);
		if (s->u.if_s.else_s) cspv_hlsl_validate_stmt(ctx, s->u.if_s.else_s);
		break;
	case CSPV_S_FOR:
		if (s->u.for_s.init) cspv_hlsl_validate_stmt(ctx, s->u.for_s.init);
		if (s->u.for_s.cond) {
			cspv_hlsl_validate_expr(ctx, s->u.for_s.cond, false);
			cspv_tp_hoists(ctx, s->u.for_s.cond, false, true);
		}
		if (s->u.for_s.iter) {
			cspv_hlsl_validate_expr(ctx, s->u.for_s.iter, true);
			if (cspv_tp_hoists(ctx, s->u.for_s.iter, true, false)) {
				cspv_errorf(ctx, s->u.for_s.iter->line, "the result of '%s' in a for loop's increment is not supported in HLSL/MSL output; use it in the loop body", ctx->tp_atomics[0]->u.call.name);
			}
		}
		cspv_hlsl_validate_stmt(ctx, s->u.for_s.body);
		break;
	case CSPV_S_WHILE: case CSPV_S_DO:
		cspv_hlsl_validate_expr(ctx, s->u.while_s.cond, false);
		if (s->kind == CSPV_S_WHILE) {
			cspv_tp_hoists(ctx, s->u.while_s.cond, false, true);
		} else if (cspv_tp_hoists(ctx, s->u.while_s.cond, false, false)) {
			// `continue` would skip atomics run at the end of the body.
			cspv_errorf(ctx, s->u.while_s.cond->line, "the result of '%s' in a do-while condition is not supported in HLSL/MSL output; use a while loop", ctx->tp_atomics[0]->u.call.name);
		}
		cspv_hlsl_validate_stmt(ctx, s->u.while_s.body);
		break;
	case CSPV_S_SWITCH: {
		cspv_hlsl_validate_expr(ctx, s->u.switch_s.sel, false);
		cspv_tp_hoists(ctx, s->u.switch_s.sel, false, true);
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			for (int j = 0; j < (int)asize(groups[i].stmts); j++) cspv_hlsl_validate_stmt(ctx, groups[i].stmts[j]);
		}
		break;
	}
	case CSPV_S_RETURN:
		if (s->u.ret) {
			cspv_hlsl_validate_expr(ctx, s->u.ret, false);
			cspv_tp_hoists(ctx, s->u.ret, false, true);
		}
		break;
	default: break;
	}
}

// Natural (tightly packed) HLSL size of a structured-buffer member type.
static int cspv_hlsl_natural_size(cspv_type* t)
{
	if (t->kind == CSPV_T_VEC) return t->cols * 4;
	return 4; // Scalars (buffer-block struct fields are scalars or vectors only).
}

// GLSL struct constructors have no HLSL/MSL equivalent: emit a factory per
// struct (skipped when a field is an array; validation rejects those ctors).
static void cspv_tp_struct_factory(cspv_tp* g, cspv_type* t)
{
	cspv_ctx* ctx = g->ctx;
	if (g->hlsl) {
		// FXC's ?: operator only accepts numeric operands; struct-typed
		// ternaries print as calls to this select helper instead.
		sfmt_append(ctx->tp_out, "%s cf_select_%s(bool c_, %s a_, %s b_) { if (c_) return a_; return b_; }\n",
			t->name, t->name, t->name, t->name);
	}
	for (int i = 0; i < (int)asize(t->field_types); i++) {
		if (t->field_types[i]->kind == CSPV_T_ARRAY) return;
	}
	sfmt_append(ctx->tp_out, "%s cf_make_%s(", t->name, t->name);
	for (int i = 0; i < (int)asize(t->field_types); i++) {
		if (i) sappend(ctx->tp_out, ", ");
		sfmt_append(ctx->tp_out, "%s %s", cspv_tp_type_name(g, t->field_types[i]), t->field_names[i]);
	}
	sfmt_append(ctx->tp_out, ") { %s s_; ", t->name);
	for (int i = 0; i < (int)asize(t->field_types); i++) {
		sfmt_append(ctx->tp_out, "s_.%s = %s; ", t->field_names[i], t->field_names[i]);
	}
	sappend(ctx->tp_out, "return s_; }\n");
}

// Emit a struct definition. Buffer structs gain explicit padding so HLSL's
// tight structured-buffer packing lands each member on its std430 offset.
static void cspv_hlsl_struct(cspv_tp* g, cspv_type* t, bool buffer_layout)
{
	cspv_ctx* ctx = g->ctx;
	sfmt_append(ctx->tp_out, "struct %s\n{\n", t->name);
	int natural = 0;
	int pad_index = 0;
	for (int i = 0; i < (int)asize(t->field_types); i++) {
		cspv_type* ft = t->field_types[i];
		if (buffer_layout) {
			int align = 0, size = 0;
			cspv_std430_layout(ctx, ft, 0, &align, &size);
			int target = (natural + align - 1) / align * align;
			while (natural < target) {
				int gap = (target - natural) / 4;
				int n = gap > 4 ? 4 : gap;
				if (n == 1) sfmt_append(ctx->tp_out, "\tfloat cf_pad%d;\n", pad_index++);
				else sfmt_append(ctx->tp_out, "\tfloat%d cf_pad%d;\n", n, pad_index++);
				natural += n * 4;
			}
			natural += cspv_hlsl_natural_size(ft);
		}
		spush(ctx->tp_out, '\t');
		cspv_tp_var(g, ft, t->field_names[i]);
		sappend(ctx->tp_out, ";\n");
	}
	if (buffer_layout) {
		int align = 0, size = 0;
		cspv_std430_layout(ctx, t, 0, &align, &size);
		while (natural < size) {
			int gap = (size - natural) / 4;
			int n = gap > 4 ? 4 : gap;
			if (n == 1) sfmt_append(ctx->tp_out, "\tfloat cf_pad%d;\n", pad_index++);
			else sfmt_append(ctx->tp_out, "\tfloat%d cf_pad%d;\n", n, pad_index++);
			natural += n * 4;
		}
	}
	sappend(ctx->tp_out, "};\n");
}

static void cspv_hlsl_func(cspv_tp* g, cspv_decl* d)
{
	cspv_ctx* ctx = g->ctx;
	bool is_main = d->name == g_cspv_kw.kw_main;
	sfmt_append(ctx->tp_out, "%s %s(", cspv_tp_type_name(g, d->type), is_main ? "cf_main_" : d->name);
	cspv_tp_push_shadows(g);
	bool first = true;
	for (int i = 0; i < d->num_params; i++) {
		if (!first) sappend(ctx->tp_out, ", ");
		first = false;
		if (d->params[i].type->kind == CSPV_T_SAMPLER2D) {
			// Samplers expand into a texture + sampler-state pair.
			sfmt_append(ctx->tp_out, "%s %s_tex, %s %s_smp",
				cspv_hlsl_sampler_tex(d->params[i].type), d->params[i].name,
				cspv_hlsl_sampler_smp(d->params[i].type), d->params[i].name);
			apush(g->shadows, d->params[i].name);
			continue;
		}
		if (d->params[i].qual == 1) sappend(ctx->tp_out, "out ");
		else if (d->params[i].qual == 2) sappend(ctx->tp_out, "inout ");
		cspv_tp_var(g, d->params[i].type, d->params[i].name);
		apush(g->shadows, d->params[i].name);
	}
	sappend(ctx->tp_out, d->body ? ")\n" : ");\n");
	if (d->body) cspv_tp_block(g, d->body);
	cspv_tp_pop_shadows(g);
}

static void cspv_emit_hlsl(cspv_ctx* ctx)
{
	// ---- Validate before printing (errorf longjmps must not leak state). ----
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK) {
			if (!d->is_buffer && d->instance_name) {
				cspv_errorf(ctx, d->line, "uniform block instance names are not supported in HLSL output ('%s')", d->name);
			}
			if (d->is_buffer && (d->num_members != 1 || d->member_types[0]->kind != CSPV_T_ARRAY || d->member_types[0]->cols != -1)) {
				cspv_errorf(ctx, d->line, "buffer block '%s' must hold a single runtime array for HLSL output", d->name);
			}
		}
		if (d->kind == CSPV_D_FUNC) {
			for (int p = 0; p < d->num_params; p++) {
				if (d->params[p].type->kind == CSPV_T_IMAGE2D) {
					cspv_errorf(ctx, d->line, "%s function parameters are not supported in HLSL output", cspv_type_name(d->params[p].type));
				}
			}
			cspv_hlsl_validate_stmt(ctx, d->body);
		}
		if (d->kind == CSPV_D_GLOBAL && d->init) {
			cspv_hlsl_validate_expr(ctx, d->init, true);
		}
	}

	// Struct types referenced by storage buffers use std430-padded layouts.
	CK_DYNA cspv_type** buffer_structs = NULL;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || !d->is_buffer) continue;
		cspv_type* elem = d->member_types[0]->elem;
		if (elem->kind != CSPV_T_STRUCT) continue;
		bool seen = false;
		for (int j = 0; j < (int)asize(buffer_structs); j++) {
			if (buffer_structs[j] == elem) { seen = true; break; }
		}
		if (!seen) apush(buffer_structs, elem);
	}

	cspv_tp gg;
	memset(&gg, 0, sizeof(gg));
	gg.ctx = ctx;
	gg.hlsl = true;
	cspv_tp* g = &gg;

	// ---- Prologue: helpers shared by every shader (FXC strips the unused). ----
	ctx->tp_out = NULL;
	sappend(ctx->tp_out,
		"// Generated by cute_spirv.h (HLSL SM 5.1 transpiler backend).\n"
		"float cf_mod(float x, float y) { return x - y * floor(x / y); }\n"
		"float2 cf_mod(float2 x, float2 y) { return x - y * floor(x / y); }\n"
		"float3 cf_mod(float3 x, float3 y) { return x - y * floor(x / y); }\n"
		"float4 cf_mod(float4 x, float4 y) { return x - y * floor(x / y); }\n"
		"float2 cf_mod(float2 x, float y) { return x - y * floor(x / y); }\n"
		"float3 cf_mod(float3 x, float y) { return x - y * floor(x / y); }\n"
		"float4 cf_mod(float4 x, float y) { return x - y * floor(x / y); }\n"
		"int2 cf_texsize(Texture2D<float4> t, int lod) { uint w, h, l; t.GetDimensions((uint)lod, w, h, l); return int2(w, h); }\n"
		"int2 cf_texsize(Texture2D<uint4> t, int lod) { uint w, h, l; t.GetDimensions((uint)lod, w, h, l); return int2(w, h); }\n"
		"int2 cf_texsize(TextureCube<float4> t, int lod) { uint w, h, l; t.GetDimensions((uint)lod, w, h, l); return int2(w, h); }\n"
		"int3 cf_texsize(Texture2DArray<float4> t, int lod) { uint w, h, e, l; t.GetDimensions((uint)lod, w, h, e, l); return int3(w, h, e); }\n"
		"int3 cf_texsize(Texture3D<float4> t, int lod) { uint w, h, d, l; t.GetDimensions((uint)lod, w, h, d, l); return int3(w, h, d); }\n"
		"float2x2 cf_diag2(float s) { return float2x2(s, 0, 0, s); }\n"
		"float3x3 cf_diag3(float s) { return float3x3(s, 0, 0, 0, s, 0, 0, 0, s); }\n"
		"float4x4 cf_diag4(float s) { return float4x4(s, 0, 0, 0, 0, s, 0, 0, 0, 0, s, 0, 0, 0, 0, s); }\n"
		"float3x3 cf_mat3_from2(float2x2 m) { return float3x3(m[0], 0, m[1], 0, 0, 0, 1); }\n"
		"float4x4 cf_mat4_from2(float2x2 m) { return float4x4(m[0], 0, 0, m[1], 0, 0, 0, 0, 1, 0, 0, 0, 0, 1); }\n"
		"float4x4 cf_mat4_from3(float3x3 m) { return float4x4(m[0], 0, m[1], 0, m[2], 0, 0, 0, 0, 1); }\n"
		"uint cf_packHalf2x16(float2 v) { return f32tof16(v.x) | (f32tof16(v.y) << 16); }\n"
		"float2 cf_unpackHalf2x16(uint u) { return float2(f16tof32(u & 0xFFFFu), f16tof32(u >> 16)); }\n"
		"uint cf_packUnorm4x8(float4 v) { uint4 p = (uint4)round(saturate(v) * 255.0); return p.x | (p.y << 8) | (p.z << 16) | (p.w << 24); }\n"
		"float4 cf_unpackUnorm4x8(uint u) { return float4(u & 0xFFu, (u >> 8) & 0xFFu, (u >> 16) & 0xFFu, u >> 24) / 255.0; }\n"
		"uint cf_packSnorm4x8(float4 v) { int4 p = (int4)round(clamp(v, -1.0, 1.0) * 127.0); return (uint)(p.x & 0xFF) | ((uint)(p.y & 0xFF) << 8) | ((uint)(p.z & 0xFF) << 16) | ((uint)(p.w & 0xFF) << 24); }\n"
		"float4 cf_unpackSnorm4x8(uint u) { int4 p = int4(u << 24, u << 16, u << 8, u) >> 24; return clamp((float4)p / 127.0, -1.0, 1.0); }\n"
		"uint cf_packUnorm2x16(float2 v) { uint2 p = (uint2)round(saturate(v) * 65535.0); return p.x | (p.y << 16); }\n"
		"float2 cf_unpackUnorm2x16(uint u) { return float2(u & 0xFFFFu, u >> 16) / 65535.0; }\n"
		"uint cf_packSnorm2x16(float2 v) { int2 p = (int2)round(clamp(v, -1.0, 1.0) * 32767.0); return (uint)(p.x & 0xFFFF) | ((uint)(p.y & 0xFFFF) << 16); }\n"
		"float2 cf_unpackSnorm2x16(uint u) { int2 p = int2(u << 16, u) >> 16; return clamp((float2)p / 32767.0, -1.0, 1.0); }\n"
		"static uint cf_atomic_scratch_u; static int cf_atomic_scratch_i;\n");

	// bitfieldExtract/bitfieldInsert for every int and uint width. A field of 0 bits is 0,
	// and the masks shift right by 32 - bits so that a full 32-bit field needs no shift by 32.
	if (ctx->uses_bitfield_ops) {
		static const char* ut[4] = { "uint", "uint2", "uint3", "uint4" };
		static const char* st[4] = { "int", "int2", "int3", "int4" };
		for (int i = 0; i < 4; i++) {
			sfmt_append(ctx->tp_out, "%s cf_bfe(%s v, int o, int b) { return b == 0 ? (%s)0 : (v >> o) & (0xFFFFFFFFu >> (32 - b)); }\n",
				ut[i], ut[i], ut[i]);
			sfmt_append(ctx->tp_out, "%s cf_bfe(%s v, int o, int b) { return b == 0 ? (%s)0 : (v << (32 - o - b)) >> (32 - b); }\n",
				st[i], st[i], st[i]);
			sfmt_append(ctx->tp_out, "%s cf_bfi(%s v, %s n, int o, int b) { uint m = b == 0 ? 0u : (0xFFFFFFFFu >> (32 - b)) << o; return (v & ~m) | ((n << o) & m); }\n",
				ut[i], ut[i], ut[i]);
			sfmt_append(ctx->tp_out, "%s cf_bfi(%s v, %s n, int o, int b) { int m = b == 0 ? 0 : (int)((0xFFFFFFFFu >> (32 - b)) << o); return (v & ~m) | ((n << o) & m); }\n",
				st[i], st[i], st[i]);
		}
	}

	// Image-size helpers for the image element types present.
	{
		CK_DYNA const char** seen = NULL;
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_OPAQUE || d->type->kind != CSPV_T_IMAGE2D) continue;
			const char* elem = cspv_hlsl_image_elem(d->type->cols);
			bool dim3 = d->type->rows == CSPV_IDIM_3D;
			char key[64];
			snprintf(key, sizeof(key), "%s|%d|%d", elem, d->readonly ? 1 : 0, dim3 ? 1 : 0);
			const char* ikey = sintern(key);
			bool dup = false;
			for (int j = 0; j < (int)asize(seen); j++) {
				if (seen[j] == ikey) { dup = true; break; }
			}
			if (dup) continue;
			apush(seen, ikey);
			if (dim3) {
				sfmt_append(ctx->tp_out, "int3 cf_imgsize(%sTexture3D<%s> t) { uint w, h, d; t.GetDimensions(w, h, d); return int3(w, h, d); }\n",
					d->readonly ? "" : "RW", elem);
			} else {
				sfmt_append(ctx->tp_out, "int2 cf_imgsize(%sTexture2D<%s> t) { uint w, h; t.GetDimensions(w, h); return int2(w, h); }\n",
					d->readonly ? "" : "RW", elem);
			}
		}
		afree(seen);
	}

	// Stage builtins as statics, bridged by the entry wrapper.
	if (ctx->stage == CSPV_STAGE_VERTEX) {
		sappend(ctx->tp_out, "static float4 gl_Position;\nstatic int gl_VertexIndex;\nstatic int gl_InstanceIndex;\n");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "static float4 gl_FragCoord;\n");
		if (ctx->frag_depth_var) sappend(ctx->tp_out, "static float gl_FragDepth;\n");
	} else {
		sappend(ctx->tp_out,
			"static uint3 gl_GlobalInvocationID;\nstatic uint3 gl_LocalInvocationID;\n"
			"static uint3 gl_WorkGroupID;\nstatic uint gl_LocalInvocationIndex;\n");
	}

	// ---- Declarations in source order. ----
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		switch (d->kind) {
		case CSPV_D_STRUCT: {
			bool buffer_layout = false;
			for (int j = 0; j < (int)asize(buffer_structs); j++) {
				if (buffer_structs[j] == d->type) { buffer_layout = true; break; }
			}
			spush(ctx->tp_out, '\n');
			cspv_hlsl_struct(g, d->type, buffer_layout);
			cspv_tp_struct_factory(g, d->type);
			break;
		}

		case CSPV_D_GLOBAL:
			sappend(ctx->tp_out, d->is_const ? "static const " : "static ");
			cspv_tp_var(g, d->type, d->name);
			if (d->init) {
				sappend(ctx->tp_out, " = ");
				cspv_tp_init(g, d->init);
			}
			sappend(ctx->tp_out, ";\n");
			break;

		case CSPV_D_INOUT:
			// Stage IO bridges through statics; the entry wrapper copies them.
			sappend(ctx->tp_out, "static ");
			cspv_tp_var(g, d->type, d->name);
			sappend(ctx->tp_out, ";\n");
			break;

		case CSPV_D_BLOCK:
			if (d->is_buffer) {
				cspv_type* elem = d->member_types[0]->elem;
				const char* elem_name = cspv_hlsl_type_name(elem);
				// Named instances collapse to one `inst_member` resource (the
				// member printer rewrites `inst.member` accesses to match).
				char resname[128];
				if (d->instance_name) snprintf(resname, sizeof(resname), "%s_%s", d->instance_name, d->member_names[0]);
				else snprintf(resname, sizeof(resname), "%s", d->member_names[0]);
				sfmt_append(ctx->tp_out, "%sStructuredBuffer<%s> %s : register(%c%d, space%d);\n",
					d->readonly ? "" : "RW", elem_name, resname,
					d->readonly ? 't' : 'u', d->binding, d->set);
				sfmt_append(ctx->tp_out, "uint %s_len() { uint cf_n, cf_s; %s.GetDimensions(cf_n, cf_s); return cf_n; }\n", resname, resname);
			} else {
				// std140 offsets -> explicit packoffsets (HLSL cbuffer packing
				// diverges from std140 for vec3-after-scalar and similar cases).
				sfmt_append(ctx->tp_out, "\ncbuffer %s : register(b%d, space%d)\n{\n", d->name, d->binding, d->set);
				int offset = 0;
				for (int j = 0; j < d->num_members; j++) {
					int align = 0, size = 0;
					cspv_std140_layout(ctx, d->member_types[j], d->line, &align, &size);
					offset = (offset + align - 1) / align * align;
					spush(ctx->tp_out, '\t');
					cspv_type* cm_mt = d->member_types[j]->kind == CSPV_T_ARRAY ? d->member_types[j]->elem : d->member_types[j];
					if (cm_mt->kind == CSPV_T_MAT) sappend(ctx->tp_out, "column_major ");
					cspv_tp_var(g, d->member_types[j], d->member_names[j]);
					static const char* swz[4] = { "", ".y", ".z", ".w" };
					int comp = (offset % 16) / 4;
					if (comp) sfmt_append(ctx->tp_out, " : packoffset(c%d%s)", offset / 16, swz[comp]);
					else sfmt_append(ctx->tp_out, " : packoffset(c%d)", offset / 16);
					sappend(ctx->tp_out, ";\n");
					offset += size;
				}
				sappend(ctx->tp_out, "};\n");
			}
			break;

		case CSPV_D_OPAQUE:
			if (d->type->kind == CSPV_T_SAMPLER2D) {
				sfmt_append(ctx->tp_out, "%s %s_tex : register(t%d, space%d);\n",
					cspv_hlsl_sampler_tex(d->type), d->name, d->binding, d->set);
				sfmt_append(ctx->tp_out, "%s %s_smp : register(s%d, space%d);\n",
					cspv_hlsl_sampler_smp(d->type), d->name, d->binding, d->set);
			} else {
				const char* elem = cspv_hlsl_image_elem(d->type->cols);
				sfmt_append(ctx->tp_out, "%sTexture%s<%s> %s : register(%c%d, space%d);\n",
					d->readonly ? "" : "RW", d->type->rows == CSPV_IDIM_3D ? "3D" : "2D", elem, d->name,
					d->readonly ? 't' : 'u', d->binding, d->set);
			}
			break;

		case CSPV_D_SHARED:
			sappend(ctx->tp_out, "groupshared ");
			cspv_tp_var(g, d->type, d->name);
			sappend(ctx->tp_out, ";\n");
			break;

		case CSPV_D_FUNC:
			spush(ctx->tp_out, '\n');
			cspv_hlsl_func(g, d);
			break;

		case CSPV_D_PROTO: {
			cspv_decl fwd = cspv_tp_forward(ctx, d);
			spush(ctx->tp_out, '\n');
			cspv_hlsl_func(g, &fwd);
			break;
		}
		}
	}

	// ---- Entry wrapper: stage IO structs + a main() bridging the statics. ----
	if (ctx->stage == CSPV_STAGE_VERTEX) {
		sappend(ctx->tp_out, "\nstruct cf_vs_in\n{\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || !d->is_input) continue;
			spush(ctx->tp_out, '\t');
			cspv_tp_var(g, d->type, d->name);
			sfmt_append(ctx->tp_out, "_in : TEXCOORD%d;\n", d->location);
		}
		sappend(ctx->tp_out, "};\nstruct cf_vs_out\n{\n\tfloat4 cf_position : SV_Position;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || d->is_input) continue;
			spush(ctx->tp_out, '\t');
			if (d->flat) sappend(ctx->tp_out, "nointerpolation ");
			cspv_tp_var(g, d->type, d->name);
			sfmt_append(ctx->tp_out, "_out : TEXCOORD%d;\n", d->location);
		}
		sappend(ctx->tp_out, "};\ncf_vs_out main(cf_vs_in cf_in, uint cf_vid : SV_VertexID, uint cf_iid : SV_InstanceID)\n{\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || !d->is_input) continue;
			sfmt_append(ctx->tp_out, "\t%s = cf_in.%s_in;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\tgl_VertexIndex = (int)cf_vid;\n\tgl_InstanceIndex = (int)cf_iid;\n\tcf_main_();\n\tcf_vs_out cf_out;\n\tcf_out.cf_position = gl_Position;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || d->is_input) continue;
			sfmt_append(ctx->tp_out, "\tcf_out.%s_out = %s;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\treturn cf_out;\n}\n");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "\nstruct cf_ps_in\n{\n\tfloat4 cf_position : SV_Position;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || !d->is_input) continue;
			spush(ctx->tp_out, '\t');
			if (d->flat) sappend(ctx->tp_out, "nointerpolation ");
			cspv_tp_var(g, d->type, d->name);
			sfmt_append(ctx->tp_out, "_in : TEXCOORD%d;\n", d->location);
		}
		sappend(ctx->tp_out, "};\nstruct cf_ps_out\n{\n");
		if (ctx->frag_depth_var) sappend(ctx->tp_out, "\tfloat cf_depth : SV_Depth;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || d->is_input) continue;
			spush(ctx->tp_out, '\t');
			cspv_tp_var(g, d->type, d->name);
			sfmt_append(ctx->tp_out, "_out : SV_Target%d;\n", d->location);
		}
		sappend(ctx->tp_out, "};\ncf_ps_out main(cf_ps_in cf_in)\n{\n\tgl_FragCoord = cf_in.cf_position;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || !d->is_input) continue;
			sfmt_append(ctx->tp_out, "\t%s = cf_in.%s_in;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\tcf_main_();\n\tcf_ps_out cf_out;\n");
		if (ctx->frag_depth_var) sappend(ctx->tp_out, "\tcf_out.cf_depth = gl_FragDepth;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || d->is_input) continue;
			sfmt_append(ctx->tp_out, "\tcf_out.%s_out = %s;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\treturn cf_out;\n}\n");
	} else {
		sfmt_append(ctx->tp_out, "\n[numthreads(%d, %d, %d)]\n", ctx->local_size[0], ctx->local_size[1], ctx->local_size[2]);
		sappend(ctx->tp_out,
			"void main(uint3 cf_gtid : SV_GroupThreadID, uint3 cf_dtid : SV_DispatchThreadID, uint3 cf_gid : SV_GroupID, uint cf_gidx : SV_GroupIndex)\n"
			"{\n"
			"\tgl_GlobalInvocationID = cf_dtid;\n"
			"\tgl_LocalInvocationID = cf_gtid;\n"
			"\tgl_WorkGroupID = cf_gid;\n"
			"\tgl_LocalInvocationIndex = cf_gidx;\n"
			"\tcf_main_();\n"
			"}\n");
	}

	afree(buffer_structs);
	afree(gg.rename_from);
	afree(gg.rename_to);
	afree(gg.shadows);
	afree(gg.shadow_marks);
	afree(gg.hoisted);
	afree(gg.hoisted_ids);
}

//--------------------------------------------------------------------------------------------------
// MSL transpiler. Shares the statement/expression printer with the GLSL/HLSL
// backends (cspv_tp with g->msl set). MSL is C++-based, which dissolves the
// two problems the other dialects fought: matrices are column-major with
// native operator* (no mul()/transpose games), and the mutable-global problem
// is solved structurally -- all of the shader's globals become members of one
// `struct cf_shader` and every user function becomes a method on it, so
// member access needs no threading of state through call graphs. The entry
// point (named main0; MSL reserves `main`) aggregate-initializes the struct
// with the stage's resources and bridges stage IO.
//
// Resource indices follow SDL_GPU's MSL contract (matching what
// SDL_shadercross computed via spirv-cross remapping):
//   graphics:  [[texture/sampler(n)]] n = binding; uniform [[buffer(binding)]];
//              storage [[buffer(uniform_count + binding - texture_count)]]
//   compute:   RO textures n = binding; RW textures n = ro_texture_count + binding;
//              uniforms [[buffer(binding)]];
//              RO buffers [[buffer(uniform_count + binding - ro_texture_count)]];
//              RW buffers [[buffer(uniform_count + ro_buffer_count + binding - rw_texture_count)]]

// MSL texture type behind an image declaration (dim and SPIR-V format enum).
// An image never loaded from is access::write, writeonly or not: Metal's
// validation requires a texture bound to an access::read_write argument to
// have been made for shader reads, which one only ever written is not.
static const char* cspv_msl_image_type(const cspv_decl* d)
{
	const cspv_type* t = d->type;
	bool is_uint = t->cols == 32 || t->cols == 33; // rgba8ui, r32ui
	bool write = d->writeonly || !d->loaded;
	if (t->rows == CSPV_IDIM_3D) {
		if (d->readonly) return is_uint ? "texture3d<uint, access::read>" : "texture3d<float, access::read>";
		if (write) return is_uint ? "texture3d<uint, access::write>" : "texture3d<float, access::write>";
		return is_uint ? "texture3d<uint, access::read_write>" : "texture3d<float, access::read_write>";
	}
	if (d->readonly) return is_uint ? "texture2d<uint, access::read>" : "texture2d<float, access::read>";
	if (write) return is_uint ? "texture2d<uint, access::write>" : "texture2d<float, access::write>";
	return is_uint ? "texture2d<uint, access::read_write>" : "texture2d<float, access::read_write>";
}

// Buffer-struct member spelling: MSL float3 is 16 bytes, so vec3 members use
// the packed_ forms to land on std430 offsets (pads handle alignment).
static const char* cspv_msl_member_type_name(cspv_type* t)
{
	if (t->kind == CSPV_T_VEC && t->cols == 3) {
		switch (t->elem->kind) {
		case CSPV_T_FLOAT: return "packed_float3";
		case CSPV_T_INT: return "packed_int3";
		case CSPV_T_UINT: return "packed_uint3";
		default: break;
		}
	}
	return cspv_hlsl_type_name(t);
}

// Natural MSL size of a member as declared by cspv_msl_member_type_name.
static void cspv_msl_natural_layout(cspv_type* t, int* align, int* size)
{
	if (t->kind == CSPV_T_VEC) {
		if (t->cols == 2) { *align = 8; *size = 8; return; }
		if (t->cols == 3) { *align = 4; *size = 12; return; } // packed_ form.
		*align = 16; *size = 16; return;
	}
	if (t->kind == CSPV_T_MAT) { *align = 16; *size = t->cols * 16; return; } // float4x4 only (validated).
	if (t->kind == CSPV_T_ARRAY) {
		// Sized block arrays have vec4/mat4 elements, whose natural MSL stride equals
		// their std140 stride -- arrays never introduce padding.
		cspv_msl_natural_layout(t->elem, align, size);
		*size = *size * t->cols;
		return;
	}
	*align = 4; *size = 4;
}

// Emit a struct whose members land on explicit target offsets (std140 for
// uniform blocks, std430 for buffer structs), padding with floats as needed.
static void cspv_msl_offset_struct(cspv_tp* g, const char* name, int num_members,
	cspv_type** member_types, const char** member_names, bool std140_offsets)
{
	cspv_ctx* ctx = g->ctx;
	sfmt_append(ctx->tp_out, "struct %s\n{\n", name);
	int natural = 0;
	int offset = 0;
	int pad_index = 0;
	for (int i = 0; i < num_members; i++) {
		cspv_type* mt = member_types[i];
		if (mt->kind == CSPV_T_ARRAY && mt->cols == -1) continue; // Runtime tails are the pointer's element type.
		int align = 0, size = 0;
		if (std140_offsets) cspv_std140_layout(ctx, mt, 0, &align, &size);
		else cspv_std430_layout(ctx, mt, 0, &align, &size);
		offset = (offset + align - 1) / align * align;
		int nat_align = 0, nat_size = 0;
		cspv_msl_natural_layout(mt, &nat_align, &nat_size);
		while (natural < offset) {
			sfmt_append(ctx->tp_out, "\tfloat cf_pad%d;\n", pad_index++);
			natural += 4;
		}
		if (mt->kind == CSPV_T_ARRAY) {
			sfmt_append(ctx->tp_out, "\t%s %s[%d];\n", cspv_msl_member_type_name(mt->elem), member_names[i], mt->cols);
		} else {
			sfmt_append(ctx->tp_out, "\t%s %s;\n", cspv_msl_member_type_name(mt), member_names[i]);
		}
		natural += nat_size;
		offset += size;
	}
	sappend(ctx->tp_out, "};\n");
}

static void cspv_msl_call(cspv_tp* g, cspv_expr* e)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	const char* name = e->u.call.name;
	CK_DYNA cspv_expr** args = e->u.call.args;
	int argc = (int)asize(args);

	// Type constructors: MSL is GLSL-shaped here (column-major matrix fill,
	// scalar splats, diagonal from a single scalar) with one exception --
	// no truncating constructor from a wider vector; swizzle instead.
	cspv_type* ctor = cspv_lookup_type(g->ctx, name);
	if (ctor && e->u.call.array_size == -1) {
		if (ctor->kind == CSPV_T_STRUCT) {
			sfmt_append(*out, "cf_make_%s(", ctor->name);
			for (int i = 0; i < argc; i++) {
				if (i) sappend(*out, ", ");
				cspv_tp_expr(g, args[i], 2);
			}
			spush(*out, ')');
			return;
		}
		if (argc == 1 && ctor->kind == CSPV_T_MAT) {
			// MSL constructs a matrix from a scalar, its columns or its components, and
			// nothing else: another size of matrix, or mat2(vec4), goes through a helper.
			cspv_type* a0 = cspv_tp_rtype(g, args[0]);
			bool resize = a0 && a0->kind == CSPV_T_MAT && a0->cols != ctor->cols;
			if (resize || (a0 && a0->kind == CSPV_T_VEC)) {
				if (resize) sfmt_append(*out, "cf_mat%d_from%d(", ctor->cols, a0->cols);
				else sappend(*out, "cf_mat2_from_vec4(");
				cspv_tp_expr(g, args[0], 0);
				spush(*out, ')');
				return;
			}
		}
		if (argc == 1 && ctor->kind == CSPV_T_VEC) {
			cspv_type* a0 = cspv_tp_rtype(g, args[0]);
			if (a0 && a0->kind == CSPV_T_VEC && a0->cols > ctor->cols) {
				static const char* swz[3] = { "xy", "xyz", "xyzw" };
				spush(*out, '(');
				cspv_tp_expr(g, args[0], 15);
				sfmt_append(*out, ").%.*s", ctor->cols, swz[ctor->cols - 2]);
				return;
			}
		}
		sfmt_append(*out, "%s(", cspv_hlsl_type_name(ctor));
		for (int i = 0; i < argc; i++) {
			if (i) sappend(*out, ", ");
			cspv_tp_expr(g, args[i], 2);
		}
		spush(*out, ')');
		return;
	}

	// Texture builtins: the sampler argument is always a plain reference,
	// split into _tex/_smp members (globals and parameters alike). Kernels
	// have no derivatives, so implicit-lod sampling lowers to level(0) there.
	if (argc >= 1 && args[0]->kind == CSPV_E_REF && args[0]->rtype && args[0]->rtype->kind == CSPV_T_SAMPLER2D) {
		const char* s = args[0]->u.name;
		bool no_gradients = g->ctx->stage != CSPV_STAGE_FRAGMENT; // Vertex and compute have no derivatives.
		int sdim = args[0]->rtype->cols;
		bool shadow = sdim == CSPV_SDIM_2D_SHADOW || sdim == CSPV_SDIM_CUBE_SHADOW ||
		              sdim == CSPV_SDIM_2D_ARRAY_SHADOW;
		bool arrayed = sdim == CSPV_SDIM_2D_ARRAY;
		if (sdim == CSPV_SDIM_2D_ARRAY_SHADOW && !strcmp(name, "texture")) {
			// depth2d_array comparison fetch: sample_compare(sampler, float2 uv,
			// uint layer, float ref). The layer splits out of P.z like the plain
			// array-texture path; the reference is P.w. Level zero for the same
			// reasons as the other shadow dims. (textureLod has no GLSL overload
			// for sampler2DArrayShadow -- the checker already rejected it.)
			sfmt_append(*out, "%s_tex.sample_compare(%s_smp, (", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ").xy, uint(rint((");
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ").z)), (");
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ").w");
			if (no_gradients) sappend(*out, ", level(0)");
			spush(*out, ')');
			return;
		}
		if (shadow && (!strcmp(name, "texture") || !strcmp(name, "textureLod") || !strcmp(name, "textureGrad"))) {
			// depth2d/depthcube comparison fetch; coords + reference split from the
			// coordinate vector (vec3 -> xy/z for 2D, vec4 -> xyz/w for cube). The
			// coordinate is emitted twice, so it must be side-effect free. Level zero for
			// the same reasons as the HLSL emitter (single-mip shadow maps, no gradients
			// outside fragment stages); textureLod's lod and textureGrad's gradients are
			// dropped accordingly.
			bool mcube = sdim == CSPV_SDIM_CUBE_SHADOW;
			sfmt_append(*out, "%s_tex.sample_compare(%s_smp, (", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, mcube ? ").xyz, (" : ").xy, (");
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, mcube ? ").w" : ").z");
			if (no_gradients) sappend(*out, ", level(0)");
			spush(*out, ')');
			return;
		}
		if (arrayed && (!strcmp(name, "texture") || !strcmp(name, "textureLod") || !strcmp(name, "textureGrad"))) {
			// MSL array textures take the layer as a separate integer argument.
			sfmt_append(*out, "%s_tex.sample(%s_smp, (", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ").xy, uint(rint((");
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ").z))");
			if (!strcmp(name, "textureLod")) {
				sappend(*out, ", level(");
				cspv_tp_expr(g, args[2], 2);
				spush(*out, ')');
			} else if (!strcmp(name, "textureGrad")) {
				sappend(*out, ", gradient2d(");
				cspv_tp_expr(g, args[2], 2);
				sappend(*out, ", ");
				cspv_tp_expr(g, args[3], 2);
				spush(*out, ')');
			} else if (no_gradients) {
				sappend(*out, ", level(0)");
			}
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "texture")) {
			sfmt_append(*out, "%s_tex.sample(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			if (no_gradients) sappend(*out, ", level(0)");
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "textureLod")) {
			sfmt_append(*out, "%s_tex.sample(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ", level(");
			cspv_tp_expr(g, args[2], 2);
			sappend(*out, "))");
			return;
		}
		if (!strcmp(name, "textureGrad")) {
			// MSL spells the gradient option per texture shape: gradient2d for
			// texture2d, gradientcube for texturecube, gradient3d for texture3d.
			const char* grad = sdim == CSPV_SDIM_CUBE ? "gradientcube" : sdim == CSPV_SDIM_3D ? "gradient3d" : "gradient2d";
			sfmt_append(*out, "%s_tex.sample(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			sfmt_append(*out, ", %s(", grad);
			cspv_tp_expr(g, args[2], 2);
			sappend(*out, ", ");
			cspv_tp_expr(g, args[3], 2);
			sappend(*out, "))");
			return;
		}
		if (!strcmp(name, "textureOffset")) {
			if (arrayed) {
				// Layer splits out; the int2 offset stays the trailing argument.
				sfmt_append(*out, "%s_tex.sample(%s_smp, (", s, s);
				cspv_tp_expr(g, args[1], 2);
				sappend(*out, ").xy, uint(rint((");
				cspv_tp_expr(g, args[1], 2);
				sappend(*out, ").z))");
				if (no_gradients) sappend(*out, ", level(0)");
				sappend(*out, ", ");
				cspv_tp_expr(g, args[2], 2);
				spush(*out, ')');
				return;
			}
			sfmt_append(*out, "%s_tex.sample(%s_smp, ", s, s);
			cspv_tp_expr(g, args[1], 2);
			if (no_gradients) sappend(*out, ", level(0)");
			sappend(*out, ", ");
			cspv_tp_expr(g, args[2], 2);
			spush(*out, ')');
			return;
		}
		if (!strcmp(name, "texelFetch")) {
			if (arrayed) {
				// texture2d_array::read(uint2 coord, uint array, uint lod).
				sfmt_append(*out, "%s_tex.read(uint2((", s);
				cspv_tp_expr(g, args[1], 2);
				sappend(*out, ").xy), uint((");
				cspv_tp_expr(g, args[1], 2);
				sappend(*out, ").z), uint(");
				cspv_tp_expr(g, args[2], 2);
				sappend(*out, "))");
				return;
			}
			if (sdim == CSPV_SDIM_3D) {
				sfmt_append(*out, "%s_tex.read(uint3(", s);
				cspv_tp_expr(g, args[1], 2);
				sappend(*out, "), uint(");
				cspv_tp_expr(g, args[2], 2);
				sappend(*out, "))");
				return;
			}
			sfmt_append(*out, "%s_tex.read(uint2(", s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, "), uint(");
			cspv_tp_expr(g, args[2], 2);
			sappend(*out, "))");
			return;
		}
		if (!strcmp(name, "textureSize")) {
			if (arrayed || sdim == CSPV_SDIM_2D_ARRAY_SHADOW) {
				// ivec3(width, height, layers); get_array_size takes no lod.
				sfmt_append(*out, "int3(%s_tex.get_width(uint(", s);
				cspv_tp_expr(g, args[1], 2);
				sfmt_append(*out, ")), %s_tex.get_height(uint(", s);
				cspv_tp_expr(g, args[1], 2);
				sfmt_append(*out, ")), %s_tex.get_array_size())", s);
				return;
			}
			if (sdim == CSPV_SDIM_3D) {
				sfmt_append(*out, "int3(%s_tex.get_width(uint(", s);
				cspv_tp_expr(g, args[1], 2);
				sfmt_append(*out, ")), %s_tex.get_height(uint(", s);
				cspv_tp_expr(g, args[1], 2);
				sfmt_append(*out, ")), %s_tex.get_depth(uint(", s);
				cspv_tp_expr(g, args[1], 2);
				sappend(*out, ")))");
				return;
			}
			sfmt_append(*out, "int2(%s_tex.get_width(uint(", s);
			cspv_tp_expr(g, args[1], 2);
			sfmt_append(*out, ")), %s_tex.get_height(uint(", s);
			cspv_tp_expr(g, args[1], 2);
			sappend(*out, ")))");
			return;
		}
	}

	// Image builtins.
	bool image3d = argc >= 1 && args[0]->rtype && args[0]->rtype->kind == CSPV_T_IMAGE2D && args[0]->rtype->rows == CSPV_IDIM_3D;
	if (!strcmp(name, "imageLoad")) {
		cspv_tp_expr(g, args[0], 15);
		sappend(*out, image3d ? ".read(uint3(" : ".read(uint2(");
		cspv_tp_expr(g, args[1], 2);
		sappend(*out, "))");
		return;
	}
	if (!strcmp(name, "imageStore")) {
		cspv_tp_expr(g, args[0], 15);
		sappend(*out, ".write(");
		cspv_tp_expr(g, args[2], 2);
		sappend(*out, image3d ? ", uint3(" : ", uint2(");
		cspv_tp_expr(g, args[1], 2);
		sappend(*out, "))");
		return;
	}
	if (!strcmp(name, "imageSize")) {
		spush(*out, '(');
		sappend(*out, image3d ? "int3(" : "int2(");
		cspv_tp_expr(g, args[0], 15);
		sappend(*out, ".get_width(), ");
		cspv_tp_expr(g, args[0], 15);
		sappend(*out, ".get_height()");
		if (image3d) {
			sappend(*out, ", ");
			cspv_tp_expr(g, args[0], 15);
			sappend(*out, ".get_depth()");
		}
		sappend(*out, "))");
		return;
	}

	// Relational vector intrinsics -> component-wise operators.
	const char* rel = cspv_hlsl_relational_op(name);
	if (rel) {
		spush(*out, '(');
		cspv_tp_expr(g, args[0], 10);
		sfmt_append(*out, " %s ", rel);
		cspv_tp_expr(g, args[1], 11);
		spush(*out, ')');
		return;
	}
	if (!strcmp(name, "not")) {
		sappend(*out, "(!(");
		cspv_tp_expr(g, args[0], 0);
		sappend(*out, "))");
		return;
	}

	// Barriers.
	if (!strcmp(name, "barrier") || !strcmp(name, "groupMemoryBarrier") || !strcmp(name, "memoryBarrierShared")) {
		sappend(*out, "threadgroup_barrier(mem_flags::mem_threadgroup)");
		return;
	}
	if (!strcmp(name, "memoryBarrier") || !strcmp(name, "memoryBarrierBuffer") || !strcmp(name, "memoryBarrierImage")) {
		sappend(*out, "threadgroup_barrier(mem_flags::mem_device)");
		return;
	}

	// Atomics: GLSL atomics operate on plain fields; MSL wants atomic types, so
	// cast the destination pointer (the spirv-cross approach). The address space
	// comes from the destination's root: threadgroup for shared variables,
	// device otherwise. MSL cannot take the address of a vector component, so a
	// single-component swizzle destination reinterprets the vector's address and
	// offsets to the component instead. Statement position only (validated).
	{
		const char* aop = NULL;
		if (!strcmp(name, "atomicAdd")) aop = "atomic_fetch_add_explicit";
		else if (!strcmp(name, "atomicMin")) aop = "atomic_fetch_min_explicit";
		else if (!strcmp(name, "atomicMax")) aop = "atomic_fetch_max_explicit";
		else if (!strcmp(name, "atomicAnd")) aop = "atomic_fetch_and_explicit";
		else if (!strcmp(name, "atomicOr")) aop = "atomic_fetch_or_explicit";
		else if (!strcmp(name, "atomicXor")) aop = "atomic_fetch_xor_explicit";
		else if (!strcmp(name, "atomicExchange")) aop = "atomic_exchange_explicit";
		else if (!strcmp(name, "atomicCompSwap")) aop = "cf_cas";
		if (aop) {
			cspv_expr* dest = args[0];
			cspv_expr* root = dest;
			while (root->kind == CSPV_E_MEMBER || root->kind == CSPV_E_LENGTH) root = root->u.member.base;
			while (root->kind == CSPV_E_INDEX) {
				root = root->u.index.base;
				while (root->kind == CSPV_E_MEMBER) root = root->u.member.base;
			}
			bool threadgroup_space = false;
			if (root->kind == CSPV_E_REF) {
				for (int i = 0; i < (int)asize(g->ctx->decls); i++) {
					cspv_decl* d = g->ctx->decls + i;
					if (d->kind == CSPV_D_SHARED && d->name == root->u.name) { threadgroup_space = true; break; }
				}
			}
			int comp = -1;
			if (dest->kind == CSPV_E_MEMBER && dest->u.member.member[0] && dest->u.member.member[1] == 0) {
				cspv_type* bt = cspv_tp_rtype(g, dest->u.member.base);
				if (bt && bt->kind == CSPV_T_VEC) {
					switch (dest->u.member.member[0]) {
					case 'x': case 'r': case 's': comp = 0; break;
					case 'y': case 'g': case 't': comp = 1; break;
					case 'z': case 'b': case 'p': comp = 2; break;
					case 'w': case 'a': case 'q': comp = 3; break;
					}
					if (comp >= 0) dest = dest->u.member.base;
				}
			}
			bool is_int = e->rtype && e->rtype->kind == CSPV_T_INT;
			sfmt_append(*out, "%s((%s atomic_%s*)&(", aop,
				threadgroup_space ? "threadgroup" : "device", is_int ? "int" : "uint");
			cspv_tp_expr(g, dest, 0);
			if (comp >= 0) sfmt_append(*out, ") + %d", comp);
			else spush(*out, ')');
			for (int i = 1; i < argc; i++) {
				sappend(*out, ", ");
				cspv_tp_expr(g, args[i], 2);
			}
			sappend(*out, strcmp(aop, "cf_cas") ? ", memory_order_relaxed)" : ")");
			return;
		}
	}

	// Bit casts: as_type sized by the argument's component count.
	{
		const char* target = NULL;
		if (!strcmp(name, "floatBitsToInt")) target = "int";
		else if (!strcmp(name, "floatBitsToUint")) target = "uint";
		else if (!strcmp(name, "intBitsToFloat") || !strcmp(name, "uintBitsToFloat")) target = "float";
		if (target) {
			cspv_type* at = cspv_tp_rtype(g, args[0]);
			int n = at ? cspv_num_components(at) : 1;
			if (n > 1) sfmt_append(*out, "as_type<%s%d>(", target, n);
			else sfmt_append(*out, "as_type<%s>(", target);
			cspv_tp_expr(g, args[0], 0);
			spush(*out, ')');
			return;
		}
	}

	// Pack/unpack: metal_pack functions plus as_type for the half pair.
	if (!strcmp(name, "packHalf2x16")) { sappend(*out, "as_type<uint>(half2("); cspv_tp_expr(g, args[0], 0); sappend(*out, "))"); return; }
	if (!strcmp(name, "unpackHalf2x16")) { sappend(*out, "float2(as_type<half2>("); cspv_tp_expr(g, args[0], 0); sappend(*out, "))"); return; }
	{
		const char* pk = NULL;
		if (!strcmp(name, "packUnorm4x8")) pk = "pack_float_to_unorm4x8";
		else if (!strcmp(name, "packSnorm4x8")) pk = "pack_float_to_snorm4x8";
		else if (!strcmp(name, "packUnorm2x16")) pk = "pack_float_to_unorm2x16";
		else if (!strcmp(name, "packSnorm2x16")) pk = "pack_float_to_snorm2x16";
		else if (!strcmp(name, "unpackUnorm4x8")) pk = "unpack_unorm4x8_to_float";
		else if (!strcmp(name, "unpackSnorm4x8")) pk = "unpack_snorm4x8_to_float";
		else if (!strcmp(name, "unpackUnorm2x16")) pk = "unpack_unorm2x16_to_float";
		else if (!strcmp(name, "unpackSnorm2x16")) pk = "unpack_snorm2x16_to_float";
		if (pk) {
			sfmt_append(*out, "%s(", pk);
			cspv_tp_expr(g, args[0], 0);
			spush(*out, ')');
			return;
		}
	}

	// Integer bit ops. GLSL's counts and bit positions are int; cf_lsb and cf_msb (see the
	// prologue) return all ones, -1, where there is no such bit.
	{
		const char* bit = NULL;
		if (!strcmp(name, "bitCount")) bit = "popcount";
		else if (!strcmp(name, "findLSB")) bit = "cf_lsb";
		else if (!strcmp(name, "findMSB")) bit = "cf_msb";
		if (bit && argc == 1) {
			cspv_type* at = cspv_tp_rtype(g, args[0]);
			int n = at ? cspv_num_components(at) : 1;
			sfmt_append(*out, "%s(%s(", cspv_hlsl_type_name(cspv_vec_type(g->ctx, g->ctx->t_int, n)), bit);
			cspv_tp_expr(g, args[0], 0);
			sappend(*out, "))");
			return;
		}
		if (!strcmp(name, "bitfieldReverse") && argc == 1) {
			sappend(*out, "reverse_bits(");
			cspv_tp_expr(g, args[0], 0);
			spush(*out, ')');
			return;
		}
		bool extract = !strcmp(name, "bitfieldExtract");
		if ((extract && argc == 3) || (!strcmp(name, "bitfieldInsert") && argc == 4)) {
			// The offset and the field width are uint in MSL; the value operands are cast to
			// the result's type so the templates deduce one T from an int literal too.
			cspv_type* vt = cspv_tp_rtype(g, args[0]);
			sappend(*out, extract ? "cf_bfe(" : "cf_bfi(");
			for (int i = 0; i < argc; i++) {
				bool count = i >= argc - 2;
				if (i) sappend(*out, ", ");
				if (count) sappend(*out, "uint(");
				else if (vt) sfmt_append(*out, "%s(", cspv_hlsl_type_name(vt));
				cspv_tp_expr(g, args[i], count || vt ? 0 : 2);
				if (count || vt) spush(*out, ')');
			}
			spush(*out, ')');
			return;
		}
	}

	// Renames and the rest. Sampler-typed arguments expand into _tex/_smp pairs.
	const char* rn = NULL;
	if (!strcmp(name, "inversesqrt")) rn = "rsqrt";
	else if (!strcmp(name, "dFdx")) rn = "dfdx";
	else if (!strcmp(name, "dFdy")) rn = "dfdy";
	else if (!strcmp(name, "mod")) rn = "cf_mod";
	else if (!strcmp(name, "radians")) rn = "cf_radians";
	else if (!strcmp(name, "degrees")) rn = "cf_degrees";
	else if (!strcmp(name, "atan") && argc == 2) rn = "atan2";

	sfmt_append(*out, "%s(", rn ? rn : name);
	for (int i = 0; i < argc; i++) {
		if (i) sappend(*out, ", ");
		cspv_expr* a = args[i];
		if (a->kind == CSPV_E_REF && a->rtype && a->rtype->kind == CSPV_T_SAMPLER2D) {
			sfmt_append(*out, "%s_tex, %s_smp", a->u.name, a->u.name);
		} else {
			cspv_tp_expr(g, a, 2);
		}
	}
	spush(*out, ')');
}

// A user function as a cf_shader method. `in` array parameters pass as thread
// pointers (a documented aliasing divergence from GLSL's copy-in semantics;
// CF's shaders never mutate in-params they also read through the caller).
static void cspv_msl_func(cspv_tp* g, cspv_decl* d)
{
	cspv_ctx* ctx = g->ctx;
	bool is_main = d->name == g_cspv_kw.kw_main;
	sfmt_append(ctx->tp_out, "\t%s %s(", cspv_hlsl_type_name(d->type), is_main ? "cf_main_" : d->name);
	cspv_tp_push_shadows(g);
	bool first = true;
	for (int i = 0; i < d->num_params; i++) {
		if (!first) sappend(ctx->tp_out, ", ");
		first = false;
		cspv_type* pt = d->params[i].type;
		const char* pn = d->params[i].name;
		if (pt->kind == CSPV_T_SAMPLER2D) {
			sfmt_append(ctx->tp_out, "%s %s_tex, sampler %s_smp", cspv_msl_sampler_tex(pt), pn, pn);
		} else if (pt->kind == CSPV_T_ARRAY) {
			sfmt_append(ctx->tp_out, "thread %s* %s", cspv_hlsl_type_name(pt->elem), pn);
		} else if (d->params[i].qual) {
			sfmt_append(ctx->tp_out, "thread %s& %s", cspv_hlsl_type_name(pt), pn); // out/inout.
		} else {
			sfmt_append(ctx->tp_out, "%s %s", cspv_hlsl_type_name(pt), pn);
		}
		apush(g->shadows, pn);
	}
	// Member functions default to address-space-generic in MSL, which breaks
	// binding member arrays/variables (GLSL globals) to `thread` pointer and
	// reference parameters. The cf_shader instance always lives in a main0
	// local, so `thread` is the right space for every function.
	sappend(ctx->tp_out, ") thread\n");
	g->indent = 1;
	cspv_tp_block(g, d->body);
	g->indent = 0;
	cspv_tp_pop_shadows(g);
}

static void cspv_emit_msl(cspv_ctx* ctx)
{
	// ---- Validate before printing (shares the HLSL restrictions). ----
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK) {
			if (!d->is_buffer && d->instance_name) {
				cspv_errorf(ctx, d->line, "uniform block instance names are not supported in MSL output ('%s')", d->name);
			}
			if (d->is_buffer && (d->num_members != 1 || d->member_types[0]->kind != CSPV_T_ARRAY || d->member_types[0]->cols != -1)) {
				cspv_errorf(ctx, d->line, "buffer block '%s' must hold a single runtime array for MSL output", d->name);
			}
			if (!d->is_buffer) {
				for (int j = 0; j < d->num_members; j++) {
					if (d->member_types[j]->kind == CSPV_T_MAT && d->member_types[j]->cols != 4) {
						cspv_errorf(ctx, d->line, "only mat4 is supported in uniform blocks for MSL output");
					}
				}
			}
		}
		if (d->kind == CSPV_D_FUNC) {
			for (int p = 0; p < d->num_params; p++) {
				if (d->params[p].type->kind == CSPV_T_IMAGE2D) {
					cspv_errorf(ctx, d->line, "%s function parameters are not supported in MSL output", cspv_type_name(d->params[p].type));
				}
			}
			cspv_hlsl_validate_stmt(ctx, d->body);
		}
		if (d->kind == CSPV_D_GLOBAL && d->init) {
			cspv_hlsl_validate_expr(ctx, d->init, true);
		}
	}

	// ---- Resource index assignment (SDL_GPU's MSL contract; see header). ----
	// Counts per class first.
	int texture_count = 0;      // Graphics: sampled + storage textures. Compute: RO only.
	int rw_texture_count = 0;   // Compute set 1.
	int uniform_count = 0;
	int ro_buffer_count = 0;
	bool compute = ctx->stage == CSPV_STAGE_COMPUTE;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_OPAQUE) {
			bool rw_image = d->type->kind == CSPV_T_IMAGE2D && !d->readonly;
			if (compute && rw_image) rw_texture_count++;
			else texture_count++;
		} else if (d->kind == CSPV_D_BLOCK) {
			if (!d->is_buffer) uniform_count++;
			else if (d->readonly) ro_buffer_count++;
		}
	}

	cspv_tp gg;
	memset(&gg, 0, sizeof(gg));
	gg.ctx = ctx;
	gg.msl = true;
	cspv_tp* g = &gg;

	// Uniform-block members resolve through the block's pointer member.
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK && !d->is_buffer) {
			for (int j = 0; j < d->num_members; j++) {
				char* nm = (char*)cspv_arena_alloc(&ctx->arena, 128);
				snprintf(nm, 128, "%s->%s", d->name, d->member_names[j]);
				cspv_tp_rename(g, d->member_names[j], nm);
			}
		}
		// Scalar shared variables live behind a threadgroup pointer member.
		if (d->kind == CSPV_D_SHARED && d->type->kind != CSPV_T_ARRAY) {
			char* nm = (char*)cspv_arena_alloc(&ctx->arena, 96);
			snprintf(nm, 96, "(*%s)", d->name);
			cspv_tp_rename(g, d->name, nm);
		}
	}

	ctx->tp_out = NULL;
	sappend(ctx->tp_out,
		"// Generated by cute_spirv.h (MSL transpiler backend).\n"
		"#include <metal_stdlib>\n"
		"using namespace metal;\n"
		"float cf_mod(float x, float y) { return x - y * floor(x / y); }\n"
		"float2 cf_mod(float2 x, float2 y) { return x - y * floor(x / y); }\n"
		"float3 cf_mod(float3 x, float3 y) { return x - y * floor(x / y); }\n"
		"float4 cf_mod(float4 x, float4 y) { return x - y * floor(x / y); }\n"
		"float2 cf_mod(float2 x, float y) { return x - y * floor(x / y); }\n"
		"float3 cf_mod(float3 x, float y) { return x - y * floor(x / y); }\n"
		"float4 cf_mod(float4 x, float y) { return x - y * floor(x / y); }\n"
		"template <typename T> T cf_radians(T d) { return d * T(0.017453292519943295); }\n"
		"template <typename T> T cf_degrees(T r) { return r * T(57.29577951308232); }\n"
		// findLSB/findMSB: ctz and clz count 32 for no bit; a negative findMSB operand
		// looks for its highest 0 bit, the highest 1 of its complement.
		"float2x2 cf_mat2_from_vec4(float4 v) { return float2x2(v.xy, v.zw); }\n"
		"float2x2 cf_mat2_from3(float3x3 m) { return float2x2(m[0].xy, m[1].xy); }\n"
		"float2x2 cf_mat2_from4(float4x4 m) { return float2x2(m[0].xy, m[1].xy); }\n"
		"float3x3 cf_mat3_from2(float2x2 m) { return float3x3(float3(m[0], 0), float3(m[1], 0), float3(0, 0, 1)); }\n"
		"float3x3 cf_mat3_from4(float4x4 m) { return float3x3(m[0].xyz, m[1].xyz, m[2].xyz); }\n"
		"float4x4 cf_mat4_from2(float2x2 m) { return float4x4(float4(m[0], 0, 0), float4(m[1], 0, 0), float4(0, 0, 1, 0), float4(0, 0, 0, 1)); }\n"
		"float4x4 cf_mat4_from3(float3x3 m) { return float4x4(float4(m[0], 0), float4(m[1], 0), float4(m[2], 0), float4(0, 0, 0, 1)); }\n"
		"template <typename T> T cf_lsb(T x) { return select(T(ctz(x)), ~T(0), x == T(0)); }\n"
		"template <typename T> T cf_msb(T x) { return T(31) - T(clz(select(x, ~x, x < T(0)))); }\n"
		// bitfieldExtract of a field of 0 bits is 0, and bitfieldInsert of one leaves the
		// base as it was; Apple GPUs' extract_bits returns other bits for a width of 0.
		"template <typename T> T cf_bfe(T v, uint o, uint b) { return b == 0u ? T(0) : extract_bits(v, o, b); }\n"
		"template <typename T> T cf_bfi(T v, T n, uint o, uint b) { return b == 0u ? v : insert_bits(v, n, o, b); }\n"
		// atomicCompSwap returns the original value: a weak compare-exchange retries while it
		// fails spuriously, that is while the value it saw is still the compared one.
		"uint cf_cas(device atomic_uint* p, uint c, uint v) { uint e = c; while (!atomic_compare_exchange_weak_explicit(p, &e, v, memory_order_relaxed, memory_order_relaxed) && e == c) {} return e; }\n"
		"int cf_cas(device atomic_int* p, int c, int v) { int e = c; while (!atomic_compare_exchange_weak_explicit(p, &e, v, memory_order_relaxed, memory_order_relaxed) && e == c) {} return e; }\n"
		"uint cf_cas(threadgroup atomic_uint* p, uint c, uint v) { uint e = c; while (!atomic_compare_exchange_weak_explicit(p, &e, v, memory_order_relaxed, memory_order_relaxed) && e == c) {} return e; }\n"
		"int cf_cas(threadgroup atomic_int* p, int c, int v) { int e = c; while (!atomic_compare_exchange_weak_explicit(p, &e, v, memory_order_relaxed, memory_order_relaxed) && e == c) {} return e; }\n");

	// ---- Program-scope declarations: user structs, uniform-block structs,
	// const globals. Everything mutable lives inside cf_shader below. ----
	CK_DYNA cspv_type** buffer_structs = NULL;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || !d->is_buffer) continue;
		cspv_type* elem = d->member_types[0]->elem;
		if (elem->kind != CSPV_T_STRUCT) continue;
		bool seen = false;
		for (int j = 0; j < (int)asize(buffer_structs); j++) {
			if (buffer_structs[j] == elem) { seen = true; break; }
		}
		if (!seen) apush(buffer_structs, elem);
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_STRUCT) {
			bool buffer_layout = false;
			for (int j = 0; j < (int)asize(buffer_structs); j++) {
				if (buffer_structs[j] == d->type) { buffer_layout = true; break; }
			}
			spush(ctx->tp_out, '\n');
			if (buffer_layout) {
				cspv_msl_offset_struct(g, d->name, (int)asize(d->type->field_types),
					d->type->field_types, d->type->field_names, false);
			} else {
				sfmt_append(ctx->tp_out, "struct %s\n{\n", d->name);
				for (int j = 0; j < (int)asize(d->type->field_types); j++) {
					spush(ctx->tp_out, '\t');
					cspv_tp_var(g, d->type->field_types[j], d->type->field_names[j]);
					sappend(ctx->tp_out, ";\n");
				}
				sappend(ctx->tp_out, "};\n");
			}
			cspv_tp_struct_factory(g, d->type);
		} else if (d->kind == CSPV_D_BLOCK && !d->is_buffer) {
			char sn[96];
			snprintf(sn, sizeof(sn), "cf_ub_%s", d->name);
			spush(ctx->tp_out, '\n');
			cspv_msl_offset_struct(g, sn, d->num_members, d->member_types, d->member_names, true);
		} else if (d->kind == CSPV_D_GLOBAL && d->is_const) {
			sappend(ctx->tp_out, "constant ");
			cspv_tp_var(g, d->type, d->name);
			if (d->init) {
				sappend(ctx->tp_out, " = ");
				cspv_tp_init(g, d->init);
			}
			sappend(ctx->tp_out, ";\n");
		}
	}

	// ---- The shader struct: resources first (aggregate-init order), then
	// mutable state, then every user function as a method. ----
	sappend(ctx->tp_out, "\nstruct cf_shader\n{\n");
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK) {
			if (d->is_buffer) {
				if (d->instance_name) {
					sfmt_append(ctx->tp_out, "\tdevice %s%s* %s_%s;\n",
						d->readonly ? "const " : "", cspv_hlsl_type_name(d->member_types[0]->elem), d->instance_name, d->member_names[0]);
				} else {
					sfmt_append(ctx->tp_out, "\tdevice %s%s* %s;\n",
						d->readonly ? "const " : "", cspv_hlsl_type_name(d->member_types[0]->elem), d->member_names[0]);
				}
			} else {
				sfmt_append(ctx->tp_out, "\tconstant cf_ub_%s* %s;\n", d->name, d->name);
			}
		} else if (d->kind == CSPV_D_OPAQUE) {
			if (d->type->kind == CSPV_T_SAMPLER2D) {
				sfmt_append(ctx->tp_out, "\t%s %s_tex;\n\tsampler %s_smp;\n",
					cspv_msl_sampler_tex(d->type), d->name, d->name);
			} else {
				sfmt_append(ctx->tp_out, "\t%s %s;\n", cspv_msl_image_type(d), d->name);
			}
		} else if (d->kind == CSPV_D_SHARED) {
			cspv_type* st = d->type->kind == CSPV_T_ARRAY ? d->type->elem : d->type;
			sfmt_append(ctx->tp_out, "\tthreadgroup %s* %s;\n", cspv_hlsl_type_name(st), d->name);
		}
	}
	// Stage builtins and IO as members.
	if (ctx->stage == CSPV_STAGE_VERTEX) {
		sappend(ctx->tp_out, "\tfloat4 gl_Position;\n\tint gl_VertexIndex;\n\tint gl_InstanceIndex;\n");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "\tfloat4 gl_FragCoord;\n");
		if (ctx->frag_depth_var) sappend(ctx->tp_out, "\tfloat gl_FragDepth;\n");
	} else {
		sappend(ctx->tp_out, "\tuint3 gl_GlobalInvocationID;\n\tuint3 gl_LocalInvocationID;\n\tuint3 gl_WorkGroupID;\n\tuint gl_LocalInvocationIndex;\n");
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_INOUT) {
			spush(ctx->tp_out, '\t');
			cspv_tp_var(g, d->type, d->name);
			sappend(ctx->tp_out, ";\n");
		} else if (d->kind == CSPV_D_GLOBAL && !d->is_const) {
			spush(ctx->tp_out, '\t');
			cspv_tp_var(g, d->type, d->name);
			sappend(ctx->tp_out, ";\n");
		}
	}
	// Methods (complete-class context: definition order never matters).
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC) continue;
		spush(ctx->tp_out, '\n');
		cspv_msl_func(g, d);
	}
	sappend(ctx->tp_out, "};\n");

	// ---- Stage IO structs and the main0 entry point. ----
	if (ctx->stage == CSPV_STAGE_VERTEX) {
		sappend(ctx->tp_out, "\nstruct cf_vs_in\n{\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || !d->is_input) continue;
			sfmt_append(ctx->tp_out, "\t%s %s [[attribute(%d)]];\n", cspv_hlsl_type_name(d->type), d->name, d->location);
		}
		sappend(ctx->tp_out, "};\nstruct cf_vs_out\n{\n\tfloat4 cf_position [[position]];\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || d->is_input) continue;
			sfmt_append(ctx->tp_out, "\t%s %s [[user(locn%d)]];\n", cspv_hlsl_type_name(d->type), d->name, d->location);
		}
		sappend(ctx->tp_out, "};\n");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "\nstruct cf_ps_in\n{\n\tfloat4 cf_position [[position]];\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || !d->is_input) continue;
			sfmt_append(ctx->tp_out, "\t%s %s [[user(locn%d)%s]];\n", cspv_hlsl_type_name(d->type), d->name, d->location, d->flat ? ", flat" : "");
		}
		sappend(ctx->tp_out, "};\nstruct cf_ps_out\n{\n");
		if (ctx->frag_depth_var) sappend(ctx->tp_out, "\tfloat cf_depth [[depth(any)]];\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind != CSPV_D_INOUT || d->is_input) continue;
			sfmt_append(ctx->tp_out, "\t%s %s [[color(%d)]];\n", cspv_hlsl_type_name(d->type), d->name, d->location);
		}
		sappend(ctx->tp_out, "};\n");
	}

	// Entry signature: stage IO plus every resource with its MSL index.
	if (ctx->stage == CSPV_STAGE_VERTEX) {
		sappend(ctx->tp_out, "\nvertex cf_vs_out main0(cf_vs_in cf_in [[stage_in]], uint cf_vid [[vertex_id]], uint cf_iid [[instance_id]]");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "\nfragment cf_ps_out main0(cf_ps_in cf_in [[stage_in]]");
	} else {
		sappend(ctx->tp_out,
			"\nkernel void main0(uint3 cf_gtid [[thread_position_in_threadgroup]], uint3 cf_dtid [[thread_position_in_grid]], "
			"uint3 cf_gid [[threadgroup_position_in_grid]], uint cf_gidx [[thread_index_in_threadgroup]]");
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_BLOCK) {
			if (d->is_buffer) {
				int idx;
				if (!compute) idx = uniform_count + (d->binding - texture_count);
				else if (d->readonly) idx = uniform_count + (d->binding - texture_count);
				else idx = uniform_count + ro_buffer_count + (d->binding - rw_texture_count);
				char resname[128];
				if (d->instance_name) snprintf(resname, sizeof(resname), "%s_%s", d->instance_name, d->member_names[0]);
				else snprintf(resname, sizeof(resname), "%s", d->member_names[0]);
				sfmt_append(ctx->tp_out, ", device %s%s* %s [[buffer(%d)]]",
					d->readonly ? "const " : "", cspv_hlsl_type_name(d->member_types[0]->elem), resname, idx);
			} else {
				sfmt_append(ctx->tp_out, ", constant cf_ub_%s& %s [[buffer(%d)]]", d->name, d->name, d->binding);
			}
		} else if (d->kind == CSPV_D_OPAQUE) {
			bool rw_image = d->type->kind == CSPV_T_IMAGE2D && !d->readonly;
			int idx = (compute && rw_image) ? texture_count + d->binding : d->binding;
			if (d->type->kind == CSPV_T_SAMPLER2D) {
				sfmt_append(ctx->tp_out, ", %s %s_tex [[texture(%d)]], sampler %s_smp [[sampler(%d)]]",
					cspv_msl_sampler_tex(d->type), d->name, idx, d->name, idx);
			} else {
				sfmt_append(ctx->tp_out, ", %s %s [[texture(%d)]]", cspv_msl_image_type(d), d->name, idx);
			}
		}
	}
	sappend(ctx->tp_out, ")\n{\n");

	// Threadgroup storage for shared variables, then aggregate-init the shader
	// struct (resources in member order; everything else value-initialized).
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_SHARED) continue;
		if (d->type->kind == CSPV_T_ARRAY) {
			sfmt_append(ctx->tp_out, "\tthreadgroup %s cf_sh_%s[%d];\n", cspv_hlsl_type_name(d->type->elem), d->name, d->type->cols);
		} else {
			sfmt_append(ctx->tp_out, "\tthreadgroup %s cf_sh_%s;\n", cspv_hlsl_type_name(d->type), d->name);
		}
	}
	sappend(ctx->tp_out, "\tcf_shader s = {");
	{
		bool first = true;
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			const char* sep = first ? " " : ", ";
			if (d->kind == CSPV_D_BLOCK) {
				if (d->is_buffer && d->instance_name) sfmt_append(ctx->tp_out, "%s%s_%s", sep, d->instance_name, d->member_names[0]);
				else if (d->is_buffer) sfmt_append(ctx->tp_out, "%s%s", sep, d->member_names[0]);
				else sfmt_append(ctx->tp_out, "%s&%s", sep, d->name);
				first = false;
			} else if (d->kind == CSPV_D_OPAQUE) {
				if (d->type->kind == CSPV_T_SAMPLER2D) sfmt_append(ctx->tp_out, "%s%s_tex, %s_smp", sep, d->name, d->name);
				else sfmt_append(ctx->tp_out, "%s%s", sep, d->name);
				first = false;
			} else if (d->kind == CSPV_D_SHARED) {
				if (d->type->kind == CSPV_T_ARRAY) sfmt_append(ctx->tp_out, "%scf_sh_%s", sep, d->name);
				else sfmt_append(ctx->tp_out, "%s&cf_sh_%s", sep, d->name);
				first = false;
			}
		}
	}
	sappend(ctx->tp_out, " };\n");

	// Bridge stage inputs and initialize mutable globals.
	if (ctx->stage == CSPV_STAGE_VERTEX) {
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && d->is_input) sfmt_append(ctx->tp_out, "\ts.%s = cf_in.%s;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\ts.gl_VertexIndex = int(cf_vid);\n\ts.gl_InstanceIndex = int(cf_iid);\n");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "\ts.gl_FragCoord = cf_in.cf_position;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && d->is_input) sfmt_append(ctx->tp_out, "\ts.%s = cf_in.%s;\n", d->name, d->name);
		}
	} else {
		sappend(ctx->tp_out,
			"\ts.gl_GlobalInvocationID = cf_dtid;\n\ts.gl_LocalInvocationID = cf_gtid;\n"
			"\ts.gl_WorkGroupID = cf_gid;\n\ts.gl_LocalInvocationIndex = cf_gidx;\n");
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_GLOBAL && !d->is_const && d->init) {
			sfmt_append(ctx->tp_out, "\ts.%s = ", d->name);
			cspv_tp_init(g, d->init);
			sappend(ctx->tp_out, ";\n");
		}
	}

	sappend(ctx->tp_out, "\ts.cf_main_();\n");

	if (ctx->stage == CSPV_STAGE_VERTEX) {
		sappend(ctx->tp_out, "\tcf_vs_out cf_out;\n\tcf_out.cf_position = s.gl_Position;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && !d->is_input) sfmt_append(ctx->tp_out, "\tcf_out.%s = s.%s;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\treturn cf_out;\n}\n");
	} else if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		sappend(ctx->tp_out, "\tcf_ps_out cf_out;\n");
		if (ctx->frag_depth_var) sappend(ctx->tp_out, "\tcf_out.cf_depth = s.gl_FragDepth;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && !d->is_input) sfmt_append(ctx->tp_out, "\tcf_out.%s = s.%s;\n", d->name, d->name);
		}
		sappend(ctx->tp_out, "\treturn cf_out;\n}\n");
	} else {
		sappend(ctx->tp_out, "}\n");
	}

	afree(buffer_structs);
	afree(gg.rename_from);
	afree(gg.rename_to);
	afree(gg.shadows);
	afree(gg.shadow_marks);
	afree(gg.hoisted);
	afree(gg.hoisted_ids);
}

//--------------------------------------------------------------------------------------------------
// WGSL transpiler. A printer of its own over the same type-stamped AST: WGSL's declaration
// syntax (`var x: T`, `fn f(p: T) -> R`), strict typing (no implicit conversions, no
// scalar/vector mixing in bitwise ops or builtin calls), immutable parameters, pointer
// out-params, select() for ?:, no overloading and no comma operator diverge too far from
// the C-family printer to share it.
//
// Binding contract (the WebGPU backend relies on it exactly): CF set N is @group(N). In a
// resource group (graphics sets 0/2, compute sets 0/1), sampled texture i in binding order
// is @binding(2i) and its sampler @binding(2i+1); storage textures j follow at 2n+j and
// storage buffers k at 2n+m+k. In a uniform group (graphics 1/3, compute 2), block slot u is
// @binding(u). A storage image both loaded and stored whose format has no read_write
// storage access in WebGPU (anything but r32f/r32ui) splits: the store side keeps its
// binding as a write-only storage texture, and the load side becomes a texture_2d read with
// textureLoad, bound after every other binding of its group in order of first load. Every
// binding lands in CSPV_Reflection.wgsl_bindings, every split in wgsl_splits.
//
// Other conventions: mutable globals, stage IO and gl_* builtins are var<private>, bridged by
// a generated `main` entry point (the user's main becomes cspv_main_). Atomically used
// shared/storage integers become atomic<u32|i32> (vector elements flatten into scalar
// atomics); their plain reads and writes become atomicLoad/atomicStore. out/inout parameters
// are ptr<function, T>; an argument that is not a whole local variable goes through a
// temporary copied back after the statement, its subscripts evaluated once before the call.
// atomicCompSwap is a retry loop over atomicCompareExchangeWeak. Overloaded functions get
// _cspv<k> suffixes.

typedef struct cspv_wg_atom
{
	cspv_decl* decl;   // CSPV_D_SHARED, or a buffer CSPV_D_BLOCK.
	int member;        // Buffer member index; -1 for shared variables.
	int cols;          // Vector elements flatten into `cols` scalar atomics; 1 for scalars.
	cspv_type* scalar; // t_uint or t_int.
} cspv_wg_atom;

typedef struct cspv_wg_image
{
	cspv_decl* decl;
	bool loaded;
	bool stored;
	bool split;
	int load_order;    // Order of first imageLoad across the module.
	int binding;
	int load_binding;
	const char* access;
} cspv_wg_image;

typedef struct cspv_wg_hoist
{
	cspv_expr* arg;
	int temp;
} cspv_wg_hoist;

typedef struct cspv_wg
{
	cspv_ctx* ctx;
	int indent;
	unsigned helpers;                 // CSPV_WGH_* bits: helper functions to append.
	CK_MAP(int) reserved;             // Interned WGSL keywords, reserved words, and builtin names.
	CK_MAP(int) used;                 // Interned names referenced anywhere in the module.
	CK_DYNA const char** rename_from; // Interned; module-scope renames (anonymous block members).
	CK_DYNA const char** rename_to;
	CK_DYNA const char** shadows;     // Locals and parameters in scope.
	CK_DYNA bool* shadow_ptr;         // Parallel to shadows: an out/inout parameter (a pointer).
	CK_DYNA int* shadow_marks;
	CK_DYNA cspv_wg_atom* atoms;
	CK_DYNA cspv_wg_image* images;
	CK_DYNA cspv_wg_hoist* hoists;    // Out-argument temporaries of the statement being printed.
	CK_DYNA cspv_decl** written;      // Buffer blocks the module writes.
	CK_MAP(const char*) lowered;      // Expression node -> interned text of the temporary computing it.
	CK_MAP(int) func_effects;         // Function decl -> 1 visiting, 2 no outside writes, 3 writes outside its locals.
	CK_SDYNA char* saved_out;         // tp_out while an expression prints into a scratch string.
	int temp_counter;
	int load_counter;
} cspv_wg;

enum
{
	CSPV_WGH_MOD = 1u << 0,     // + (n - 1): cspv_mod, cspv_mod2..4.
	CSPV_WGH_INVERSE = 1u << 4, // + (n - 2): cspv_inverse2..4.
	CSPV_WGH_DIAG = 1u << 7,    // + (n - 2): cspv_diag2..4.
	CSPV_WGH_MATCVT = 1u << 10, // + (from - 2) * 3 + (to - 2): cspv_mat<to>_from<from>.
	CSPV_WGH_MAT2_VEC4 = 1u << 19,
};

static void cspv_wg_free(cspv_ctx* ctx)
{
	cspv_wg* g = ctx->wg;
	if (!g) return;
	map_free(g->reserved);
	map_free(g->used);
	afree(g->rename_from);
	afree(g->rename_to);
	afree(g->shadows);
	afree(g->shadow_ptr);
	afree(g->shadow_marks);
	afree(g->atoms);
	afree(g->images);
	afree(g->hoists);
	afree(g->written);
	map_free(g->lowered);
	map_free(g->func_effects);
	sfree(g->saved_out);
	ctx->wg = NULL;
}

static void cspv_wg_init_reserved(cspv_wg* g)
{
	static const char* words[] = {
		// Keywords.
		"alias", "break", "case", "const", "const_assert", "continue", "continuing", "default", "diagnostic",
		"discard", "else", "enable", "false", "fn", "for", "if", "let", "loop", "override", "requires",
		"return", "struct", "switch", "true", "var", "while",
		// Reserved words.
		"NULL", "Self", "abstract", "active", "alignas", "alignof", "as", "asm", "asm_fragment", "async",
		"attribute", "auto", "await", "become", "binding_array", "cast", "catch", "class", "co_await",
		"co_return", "co_yield", "coherent", "column_major", "common", "compile", "compile_fragment",
		"concept", "const_cast", "consteval", "constexpr", "constinit", "crate", "debugger", "decltype",
		"delete", "demote", "demote_to_helper", "do", "dynamic_cast", "enum", "explicit", "export",
		"extends", "extern", "external", "fallthrough", "filter", "final", "finally", "friend", "from",
		"fxgroup", "get", "goto", "groupshared", "highp", "impl", "implements", "import", "inline",
		"instanceof", "interface", "layout", "lowp", "macro", "macro_rules", "match", "mediump", "meta",
		"mod", "module", "move", "mut", "mutable", "namespace", "new", "nil", "noexcept", "noinline",
		"nointerpolation", "non_coherent", "noncoherent", "noperspective", "null", "nullptr", "of",
		"operator", "package", "packoffset", "partition", "pass", "patch", "pixelfragment", "precise",
		"precision", "premerge", "priv", "protected", "pub", "public", "readonly", "ref", "regardless",
		"register", "reinterpret_cast", "require", "resource", "restrict", "self", "set", "shared",
		"sizeof", "smooth", "snorm", "static", "static_assert", "static_cast", "std", "subroutine",
		"super", "target", "template", "this", "thread_local", "throw", "trait", "try", "type", "typedef",
		"typeid", "typename", "typeof", "union", "unless", "unorm", "unsafe", "unsized", "use", "using",
		"varying", "virtual", "volatile", "wgsl", "where", "with", "writeonly", "yield",
		// Predeclared types and the builtins this printer emits (user names must not shadow them).
		"f32", "f16", "i32", "u32", "bool", "array", "atomic", "ptr", "sampler", "sampler_comparison",
		"vec2", "vec3", "vec4", "mat2x2", "mat3x3", "mat4x4", "vec2f", "vec3f", "vec4f", "vec2i", "vec3i",
		"vec4i", "vec2u", "vec3u", "vec4u", "mat2x2f", "mat3x3f", "mat4x4f",
		"select", "bitcast", "atan2", "inverseSqrt", "dpdx", "dpdy", "fwidth", "saturate", "arrayLength",
		"workgroupBarrier", "storageBarrier", "atomicLoad", "atomicStore", "atomicAdd", "atomicSub",
		"atomicMin", "atomicMax", "atomicAnd", "atomicOr", "atomicXor", "atomicExchange",
		"atomicCompareExchangeWeak", "textureSample", "textureSampleLevel", "textureSampleGrad",
		"textureSampleCompare", "textureSampleCompareLevel", "textureLoad", "textureStore",
		"textureDimensions", "textureNumLayers", "pack4x8unorm", "pack4x8snorm", "pack2x16unorm",
		"pack2x16snorm", "pack2x16float", "unpack4x8unorm", "unpack4x8snorm", "unpack2x16unorm",
		"unpack2x16snorm", "unpack2x16float", "transpose", "determinant", "all", "any",
	};
	for (int i = 0; i < (int)(sizeof(words) / sizeof(words[0])); i++) {
		map_set(g->reserved, (uint64_t)(uintptr_t)sintern(words[i]), 1);
	}
}

// A user identifier as WGSL spells it: reserved words and colliding builtin names gain a
// trailing underscore. `name` must be interned.
static const char* cspv_wg_id(cspv_wg* g, const char* name)
{
	if (!map_has(g->reserved, (uint64_t)(uintptr_t)name)) return name;
	char buf[160];
	snprintf(buf, sizeof(buf), "%s_", name);
	return sintern(buf);
}

static void cspv_wg_indent(cspv_wg* g)
{
	for (int i = 0; i < g->indent; i++) spush(g->ctx->tp_out, '\t');
}

static const char* cspv_wg_texture_type(cspv_type* t)
{
	bool u = t->elem && t->elem->kind == CSPV_T_UINT;
	switch (t->cols) {
	case CSPV_SDIM_CUBE: return "texture_cube<f32>";
	case CSPV_SDIM_3D: return "texture_3d<f32>";
	case CSPV_SDIM_2D_ARRAY: return "texture_2d_array<f32>";
	case CSPV_SDIM_2D_SHADOW: return "texture_depth_2d";
	case CSPV_SDIM_CUBE_SHADOW: return "texture_depth_cube";
	case CSPV_SDIM_2D_ARRAY_SHADOW: return "texture_depth_2d_array";
	default: return u ? "texture_2d<u32>" : "texture_2d<f32>";
	}
}

static bool cspv_wg_shadow_dim(int sdim)
{
	return sdim == CSPV_SDIM_2D_SHADOW || sdim == CSPV_SDIM_CUBE_SHADOW || sdim == CSPV_SDIM_2D_ARRAY_SHADOW;
}

// WGSL texel format behind an image's SPIR-V format enum (see cspv_parse_layout).
static const char* cspv_wg_format(int format)
{
	switch (format) {
	case 1: return "rgba32float";
	case 2: return "rgba16float";
	case 3: return "r32float";
	case 4: return "rgba8unorm";
	case 6: return "rg32float";
	case 7: return "rg16float";
	case 9: return "r16float";
	case 13: return "rg8unorm";
	case 15: return "r8unorm";
	case 32: return "rgba8uint";
	case 33: return "r32uint";
	default: return "rgba8unorm";
	}
}

static bool cspv_wg_format_uint(int format)
{
	return format == 32 || format == 33;
}

static const char* cspv_wg_type(cspv_wg* g, cspv_type* t)
{
	char buf[192];
	switch (t->kind) {
	case CSPV_T_VOID: return "void";
	case CSPV_T_BOOL: return "bool";
	case CSPV_T_INT: return "i32";
	case CSPV_T_UINT: return "u32";
	case CSPV_T_FLOAT: return "f32";
	case CSPV_T_VEC:
		switch (t->elem->kind) {
		case CSPV_T_FLOAT: snprintf(buf, sizeof(buf), "vec%df", t->cols); break;
		case CSPV_T_INT: snprintf(buf, sizeof(buf), "vec%di", t->cols); break;
		case CSPV_T_UINT: snprintf(buf, sizeof(buf), "vec%du", t->cols); break;
		default: snprintf(buf, sizeof(buf), "vec%d<bool>", t->cols); break;
		}
		return sintern(buf);
	case CSPV_T_MAT:
		snprintf(buf, sizeof(buf), "mat%dx%df", t->cols, t->rows ? t->rows : t->cols);
		return sintern(buf);
	case CSPV_T_ARRAY:
		if (t->cols < 0) snprintf(buf, sizeof(buf), "array<%s>", cspv_wg_type(g, t->elem));
		else snprintf(buf, sizeof(buf), "array<%s, %d>", cspv_wg_type(g, t->elem), t->cols);
		return sintern(buf);
	case CSPV_T_STRUCT: return cspv_wg_id(g, t->name);
	case CSPV_T_SAMPLER2D: return cspv_wg_texture_type(t);
	default: return "?";
	}
}

static cspv_type* cspv_wg_rtype(cspv_wg* g, cspv_expr* e)
{
	if (e->rtype) return e->rtype;
	switch (e->kind) {
	case CSPV_E_FLOAT_LIT: return g->ctx->t_float;
	case CSPV_E_INT_LIT: return g->ctx->t_int;
	case CSPV_E_UINT_LIT: return g->ctx->t_uint;
	case CSPV_E_BOOL_LIT: return g->ctx->t_bool;
	case CSPV_E_UNARY:
		if (e->u.un.op == '-' || e->u.un.op == '+') return cspv_wg_rtype(g, e->u.un.e);
		return NULL;
	default: return NULL;
	}
}

// The type an expression has after the conversion codegen recorded on it.
static cspv_type* cspv_wg_etype(cspv_wg* g, cspv_expr* e)
{
	return e->want ? e->want : cspv_wg_rtype(g, e);
}

//--------------------------------------------------------------------------------------------------
// WGSL: layouts. Host-shareable structs print with @size attributes wherever WGSL's natural
// layout would place the next member earlier than std140 (uniform) / std430 (storage) does,
// so the bytes CF packs for SDL_GPU stay valid unchanged.

static void cspv_wg_natural_layout(cspv_wg* g, cspv_type* t, bool uniform, int line, int* align, int* size)
{
	switch (t->kind) {
	case CSPV_T_FLOAT: case CSPV_T_INT: case CSPV_T_UINT:
		*align = 4; *size = 4;
		return;
	case CSPV_T_VEC:
		if (t->cols == 2) { *align = 8; *size = 8; }
		else if (t->cols == 3) { *align = 16; *size = 12; }
		else { *align = 16; *size = 16; }
		return;
	case CSPV_T_MAT: {
		int rows = t->rows ? t->rows : t->cols;
		*align = rows == 2 ? 8 : 16;
		*size = t->cols * (rows == 2 ? 8 : 16);
		return;
	}
	case CSPV_T_ARRAY: {
		int ea = 0, es = 0;
		cspv_wg_natural_layout(g, t->elem, uniform, line, &ea, &es);
		int stride = (es + ea - 1) / ea * ea;
		*align = uniform && ea < 16 ? 16 : ea;
		*size = stride * (t->cols < 0 ? 1 : t->cols);
		return;
	}
	case CSPV_T_STRUCT:
		// Printed with std430 @size padding (see cspv_wg_struct_body): the natural layout is
		// the std430 layout by construction.
		cspv_std430_layout(g->ctx, t, line, align, size);
		if (uniform && *align < 16) *align = 16;
		return;
	default:
		cspv_errorf(g->ctx, line, "type '%s' cannot be shared with the host in WGSL output", cspv_type_name(t));
	}
}

// Member list of a host-shareable struct, each member landing on its std140/std430 offset.
// atom_of (optional, parallel to the members) marks atomically used members.
static void cspv_wg_struct_body(cspv_wg* g, int n, cspv_type** types, const char** names, bool uniform,
	cspv_wg_atom** atom_of, int line)
{
	cspv_ctx* ctx = g->ctx;
	int* offsets = (int*)cspv_arena_alloc(&ctx->arena, sizeof(int) * (n + 1));
	int* nat_sizes = (int*)cspv_arena_alloc(&ctx->arena, sizeof(int) * (n + 1));
	int offset = 0;
	int max_align = 4;
	for (int i = 0; i < n; i++) {
		cspv_type* mt = types[i];
		if (mt->kind == CSPV_T_MAT && uniform && (mt->rows ? mt->rows : mt->cols) == 2) {
			cspv_errorf(ctx, line, "mat2 in a uniform block is not supported in WGSL output (std140 pads its columns)");
		}
		if (mt->kind == CSPV_T_BOOL || (mt->kind == CSPV_T_VEC && mt->elem->kind == CSPV_T_BOOL)) {
			cspv_errorf(ctx, line, "bool members of uniform/buffer blocks are not supported in WGSL output ('%s')", names[i]);
		}
		int align = 0, size = 0;
		if (mt->kind == CSPV_T_ARRAY && mt->cols < 0) {
			cspv_std430_layout(ctx, mt->elem, line, &align, &size);
			size = 0;
		} else if (uniform) {
			cspv_std140_layout(ctx, mt, line, &align, &size);
		} else {
			cspv_std430_layout(ctx, mt, line, &align, &size);
		}
		offset = (offset + align - 1) / align * align;
		offsets[i] = offset;
		offset += size;
		if (align > max_align) max_align = align;
		int na = 0, ns = 0;
		if (mt->kind == CSPV_T_ARRAY && mt->cols < 0) ns = 0;
		else cspv_wg_natural_layout(g, mt, uniform, line, &na, &ns);
		nat_sizes[i] = ns;
	}
	int total = (offset + max_align - 1) / max_align * max_align;
	for (int i = 0; i < n; i++) {
		cspv_type* mt = types[i];
		bool runtime = mt->kind == CSPV_T_ARRAY && mt->cols < 0;
		int next = i + 1 < n ? offsets[i + 1] : total;
		int span = next - offsets[i];
		sappend(ctx->tp_out, "\t");
		if (!runtime && span > nat_sizes[i] && !(uniform && i + 1 == n)) sfmt_append(ctx->tp_out, "@size(%d) ", span);
		sfmt_append(ctx->tp_out, "%s: ", cspv_wg_id(g, names[i]));
		cspv_wg_atom* a = atom_of ? atom_of[i] : NULL;
		if (a) {
			const char* at = a->scalar->kind == CSPV_T_INT ? "atomic<i32>" : "atomic<u32>";
			if (mt->kind == CSPV_T_ARRAY) {
				if (mt->cols < 0) sfmt_append(ctx->tp_out, "array<%s>", at);
				else sfmt_append(ctx->tp_out, "array<%s, %d>", at, mt->cols * a->cols);
			} else if (a->cols > 1) {
				sfmt_append(ctx->tp_out, "array<%s, %d>", at, a->cols);
			} else {
				sappend(ctx->tp_out, at);
			}
		} else {
			sappend(ctx->tp_out, cspv_wg_type(g, mt));
		}
		sappend(ctx->tp_out, ",\n");
	}
}

//--------------------------------------------------------------------------------------------------
// WGSL: module analysis (atomics, image access, referenced names, written parameters).

typedef void (*cspv_wg_visit)(cspv_wg* g, cspv_expr* e, void* user);

static void cspv_wg_walk_expr(cspv_wg* g, cspv_expr* e, cspv_wg_visit fn, void* user)
{
	if (!e) return;
	fn(g, e, user);
	switch (e->kind) {
	case CSPV_E_BINARY: cspv_wg_walk_expr(g, e->u.bin.l, fn, user); cspv_wg_walk_expr(g, e->u.bin.r, fn, user); break;
	case CSPV_E_UNARY: cspv_wg_walk_expr(g, e->u.un.e, fn, user); break;
	case CSPV_E_COND:
		cspv_wg_walk_expr(g, e->u.cond.c, fn, user);
		cspv_wg_walk_expr(g, e->u.cond.a, fn, user);
		cspv_wg_walk_expr(g, e->u.cond.b, fn, user);
		break;
	case CSPV_E_CALL:
		for (int i = 0; i < (int)asize(e->u.call.args); i++) cspv_wg_walk_expr(g, e->u.call.args[i], fn, user);
		break;
	case CSPV_E_MEMBER: case CSPV_E_LENGTH: cspv_wg_walk_expr(g, e->u.member.base, fn, user); break;
	case CSPV_E_INDEX: cspv_wg_walk_expr(g, e->u.index.base, fn, user); cspv_wg_walk_expr(g, e->u.index.index, fn, user); break;
	default: break;
	}
}

static void cspv_wg_walk_stmt(cspv_wg* g, cspv_stmt* s, cspv_wg_visit fn, void* user)
{
	if (!s) return;
	switch (s->kind) {
	case CSPV_S_BLOCK: for (int i = 0; i < (int)asize(s->u.block); i++) cspv_wg_walk_stmt(g, s->u.block[i], fn, user); break;
	case CSPV_S_DECL: for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) cspv_wg_walk_expr(g, n->u.decl.init, fn, user); break;
	case CSPV_S_EXPR: cspv_wg_walk_expr(g, s->u.expr, fn, user); break;
	case CSPV_S_IF:
		cspv_wg_walk_expr(g, s->u.if_s.cond, fn, user);
		cspv_wg_walk_stmt(g, s->u.if_s.then_s, fn, user);
		cspv_wg_walk_stmt(g, s->u.if_s.else_s, fn, user);
		break;
	case CSPV_S_FOR:
		cspv_wg_walk_stmt(g, s->u.for_s.init, fn, user);
		cspv_wg_walk_expr(g, s->u.for_s.cond, fn, user);
		cspv_wg_walk_expr(g, s->u.for_s.iter, fn, user);
		cspv_wg_walk_stmt(g, s->u.for_s.body, fn, user);
		break;
	case CSPV_S_WHILE: case CSPV_S_DO:
		cspv_wg_walk_expr(g, s->u.while_s.cond, fn, user);
		cspv_wg_walk_stmt(g, s->u.while_s.body, fn, user);
		break;
	case CSPV_S_SWITCH: {
		cspv_wg_walk_expr(g, s->u.switch_s.sel, fn, user);
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			for (int j = 0; j < (int)asize(groups[i].stmts); j++) cspv_wg_walk_stmt(g, groups[i].stmts[j], fn, user);
		}
		break;
	}
	case CSPV_S_RETURN: cspv_wg_walk_expr(g, s->u.ret, fn, user); break;
	default: break;
	}
}

static bool cspv_wg_is_atomic_call(const char* name)
{
	return !strcmp(name, "atomicAdd") || !strcmp(name, "atomicMin") || !strcmp(name, "atomicMax") ||
		!strcmp(name, "atomicAnd") || !strcmp(name, "atomicOr") || !strcmp(name, "atomicXor") ||
		!strcmp(name, "atomicExchange") || !strcmp(name, "atomicCompSwap");
}

static bool cspv_wg_is_cas(cspv_expr* e)
{
	return e->kind == CSPV_E_CALL && e->u.call.array_size == -1 && !strcmp(e->u.call.name, "atomicCompSwap");
}

// The user function a call resolves to (overloads matched on argument types), or NULL for
// intrinsics and constructors.
static cspv_decl* cspv_wg_resolve(cspv_wg* g, cspv_expr* e)
{
	if (e->kind != CSPV_E_CALL || e->u.call.array_size != -1) return NULL;
	cspv_ctx* ctx = g->ctx;
	int argc = (int)asize(e->u.call.args);
	cspv_decl* first = NULL;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC || d->name != e->u.call.name || d->num_params != argc) continue;
		if (!first) first = d;
		bool match = true;
		for (int p = 0; p < argc && match; p++) {
			cspv_type* at = d->params[p].qual ? cspv_wg_rtype(g, e->u.call.args[p]) : cspv_wg_etype(g, e->u.call.args[p]);
			if (at != d->params[p].type) match = false;
		}
		if (match) return d;
	}
	return first;
}

// Name of a user function in WGSL: main moves aside for the entry point; overloads gain a
// _cspv<k> suffix by declaration order.
static const char* cspv_wg_func_name(cspv_wg* g, cspv_decl* f)
{
	if (f->name == g_cspv_kw.kw_main) return "cspv_main_";
	cspv_ctx* ctx = g->ctx;
	int count = 0, index = 0;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC || d->name != f->name) continue;
		if (d == f) index = count;
		count++;
	}
	if (count == 1) return cspv_wg_id(g, f->name);
	char buf[160];
	snprintf(buf, sizeof(buf), "%s_cspv%d", f->name, index);
	return sintern(buf);
}

static bool cspv_wg_shadowed(cspv_wg* g, const char* name)
{
	for (int i = (int)asize(g->shadows) - 1; i >= 0; i--) {
		if (g->shadows[i] == name) return true;
	}
	return false;
}

// Declaration behind a storage root: a shared variable (member -1), or a buffer block member
// (anonymous: the member name; named instance: instance.member).
static cspv_decl* cspv_wg_storage_root(cspv_wg* g, cspv_expr* e, int* member)
{
	cspv_ctx* ctx = g->ctx;
	const char* inst = NULL;
	const char* name = NULL;
	if (e->kind == CSPV_E_REF) {
		name = e->u.name;
		if (cspv_wg_shadowed(g, name)) return NULL;
	} else if (e->kind == CSPV_E_MEMBER && e->u.member.base->kind == CSPV_E_REF) {
		inst = e->u.member.base->u.name;
		name = e->u.member.member;
		if (cspv_wg_shadowed(g, inst)) return NULL;
	} else {
		return NULL;
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (!inst && d->kind == CSPV_D_SHARED && d->name == name) { *member = -1; return d; }
		if (d->kind == CSPV_D_BLOCK && d->is_buffer && d->instance_name == inst) {
			for (int j = 0; j < d->num_members; j++) {
				if (d->member_names[j] == name) { *member = j; return d; }
			}
		}
	}
	return NULL;
}

static cspv_wg_atom* cspv_wg_find_atom(cspv_wg* g, cspv_decl* d, int member)
{
	for (int i = 0; i < (int)asize(g->atoms); i++) {
		if (g->atoms[i].decl == d && g->atoms[i].member == member) return g->atoms + i;
	}
	return NULL;
}

static int cspv_wg_swizzle_comp(char c)
{
	switch (c) {
	case 'x': case 'r': case 's': return 0;
	case 'y': case 'g': case 't': return 1;
	case 'z': case 'b': case 'p': return 2;
	case 'w': case 'a': case 'q': return 3;
	default: return -1;
	}
}

// A path into an atomic variable: root[index] with optional vector components.
typedef struct cspv_wg_apath
{
	cspv_wg_atom* atom;
	cspv_expr* index; // NULL for a non-array variable.
	int comps[4];
	int ncomps;       // 0: the whole element.
} cspv_wg_apath;

static bool cspv_wg_atom_path(cspv_wg* g, cspv_expr* e, cspv_wg_apath* p)
{
	if (!asize(g->atoms)) return false;
	memset(p, 0, sizeof(*p));
	cspv_expr* x = e;
	if (x->kind == CSPV_E_MEMBER) {
		cspv_type* bt = cspv_wg_rtype(g, x->u.member.base);
		if (bt && bt->kind == CSPV_T_VEC) {
			const char* m = x->u.member.member;
			for (int i = 0; m[i] && i < 4; i++) p->comps[p->ncomps++] = cspv_wg_swizzle_comp(m[i]);
			x = x->u.member.base;
		}
	}
	int member = 0;
	cspv_decl* d = NULL;
	if (x->kind == CSPV_E_INDEX) {
		d = cspv_wg_storage_root(g, x->u.index.base, &member);
		if (!d) return false;
		p->index = x->u.index.index;
	} else {
		d = cspv_wg_storage_root(g, x, &member);
		if (!d) return false;
	}
	p->atom = cspv_wg_find_atom(g, d, member);
	return p->atom != NULL;
}

static void cspv_wg_note_atomic(cspv_wg* g, cspv_expr* dest, int line)
{
	cspv_ctx* ctx = g->ctx;
	cspv_expr* x = dest;
	if (x->kind == CSPV_E_MEMBER) {
		cspv_type* bt = cspv_wg_rtype(g, x->u.member.base);
		if (bt && bt->kind == CSPV_T_VEC) x = x->u.member.base;
	}
	if (x->kind == CSPV_E_INDEX) x = x->u.index.base;
	int member = 0;
	cspv_decl* d = cspv_wg_storage_root(g, x, &member);
	if (!d) cspv_errorf(ctx, line, "atomic destinations in WGSL output must be shared variables or storage buffer members");
	if (cspv_wg_find_atom(g, d, member)) return;
	cspv_type* t = member < 0 ? d->type : d->member_types[member];
	if (t->kind == CSPV_T_ARRAY) t = t->elem;
	int cols = 1;
	if (t->kind == CSPV_T_VEC) {
		cols = t->cols;
		if (cols == 3 && member >= 0) cspv_errorf(ctx, line, "atomics on vec3 storage buffer elements are not supported in WGSL output");
		t = t->elem;
	}
	if (t->kind != CSPV_T_INT && t->kind != CSPV_T_UINT) {
		cspv_errorf(ctx, line, "atomic destinations must be int or uint (scalars, vectors, or arrays of them) in WGSL output");
	}
	cspv_wg_atom a;
	a.decl = d;
	a.member = member;
	a.cols = cols;
	a.scalar = t;
	apush(g->atoms, a);
}

static cspv_wg_image* cspv_wg_find_image(cspv_wg* g, const char* name)
{
	for (int i = 0; i < (int)asize(g->images); i++) {
		if (g->images[i].decl->name == name) return g->images + i;
	}
	return NULL;
}

static cspv_decl* cspv_wg_resolve(cspv_wg* g, cspv_expr* e);

// The buffer block (or shared variable) an lvalue writes into, or NULL.
static cspv_decl* cspv_wg_lvalue_storage(cspv_wg* g, cspv_expr* e)
{
	int member = 0;
	for (;;) {
		cspv_decl* d = cspv_wg_storage_root(g, e, &member);
		if (d) return d;
		if (e->kind == CSPV_E_MEMBER) e = e->u.member.base;
		else if (e->kind == CSPV_E_INDEX) e = e->u.index.base;
		else return NULL;
	}
}

static void cspv_wg_note_write(cspv_wg* g, cspv_expr* lvalue)
{
	cspv_decl* d = cspv_wg_lvalue_storage(g, lvalue);
	if (!d || d->kind != CSPV_D_BLOCK) return;
	for (int i = 0; i < (int)asize(g->written); i++) {
		if (g->written[i] == d) return;
	}
	apush(g->written, d);
}

static bool cspv_wg_is_written(cspv_wg* g, cspv_decl* d)
{
	for (int i = 0; i < (int)asize(g->written); i++) {
		if (g->written[i] == d) return true;
	}
	return false;
}

static void cspv_wg_analyze_visit(cspv_wg* g, cspv_expr* e, void* user)
{
	(void)user;
	if (e->kind == CSPV_E_REF) {
		map_set(g->used, (uint64_t)(uintptr_t)e->u.name, 1);
		return;
	}
	if (e->kind == CSPV_E_BINARY && cspv_tp_is_assign_op(e->u.bin.op)) {
		cspv_wg_note_write(g, e->u.bin.l);
		return;
	}
	if (e->kind == CSPV_E_UNARY && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) {
		cspv_wg_note_write(g, e->u.un.e);
		return;
	}
	if (e->kind != CSPV_E_CALL) return;
	const char* name = e->u.call.name;
	if (cspv_wg_is_atomic_call(name) && asize(e->u.call.args)) {
		cspv_wg_note_atomic(g, e->u.call.args[0], e->line);
		cspv_wg_note_write(g, e->u.call.args[0]);
	}
	cspv_decl* f = cspv_wg_resolve(g, e);
	for (int i = 0; f && i < f->num_params; i++) {
		if (f->params[i].qual) cspv_wg_note_write(g, e->u.call.args[i]);
	}
	bool load = !strcmp(name, "imageLoad");
	if ((load || !strcmp(name, "imageStore")) && asize(e->u.call.args) && e->u.call.args[0]->kind == CSPV_E_REF) {
		cspv_wg_image* im = cspv_wg_find_image(g, e->u.call.args[0]->u.name);
		if (im) {
			if (load) {
				if (!im->loaded) im->load_order = g->load_counter++;
				im->loaded = true;
			} else {
				im->stored = true;
			}
		}
	}
}

// Root variable name of an lvalue path (strips members and subscripts).
static const char* cspv_wg_lvalue_root(cspv_expr* e)
{
	while (e->kind == CSPV_E_MEMBER || e->kind == CSPV_E_INDEX) {
		e = e->kind == CSPV_E_MEMBER ? e->u.member.base : e->u.index.base;
	}
	return e->kind == CSPV_E_REF ? e->u.name : NULL;
}

typedef struct cspv_wg_written
{
	const char* name;
	bool written;
} cspv_wg_written;

static void cspv_wg_written_visit(cspv_wg* g, cspv_expr* e, void* user)
{
	cspv_wg_written* w = (cspv_wg_written*)user;
	if (e->kind == CSPV_E_BINARY && cspv_tp_is_assign_op(e->u.bin.op)) {
		if (cspv_wg_lvalue_root(e->u.bin.l) == w->name) w->written = true;
	} else if (e->kind == CSPV_E_UNARY && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) {
		if (cspv_wg_lvalue_root(e->u.un.e) == w->name) w->written = true;
	} else if (e->kind == CSPV_E_CALL) {
		cspv_decl* f = cspv_wg_resolve(g, e);
		if (f) {
			for (int i = 0; i < f->num_params; i++) {
				if (f->params[i].qual && cspv_wg_lvalue_root(e->u.call.args[i]) == w->name) w->written = true;
			}
		}
	}
}

// WGSL parameters are immutable: an `in` parameter the body writes is copied into a var.
static bool cspv_wg_param_written(cspv_wg* g, cspv_decl* f, const char* name)
{
	cspv_wg_written w;
	w.name = name;
	w.written = false;
	cspv_wg_walk_stmt(g, f->body, cspv_wg_written_visit, &w);
	return w.written;
}

//--------------------------------------------------------------------------------------------------
// WGSL: expressions. `wrap` is what the context needs from the printed form: 0 anything,
// 1 a binary expression must be parenthesized (WGSL forbids mixing many operator classes
// without parentheses), 2 also a unary one (postfix bases, unary operands).

static void cspv_wg_expr(cspv_wg* g, cspv_expr* e, int wrap);
static void cspv_wg_expr_to(cspv_wg* g, cspv_expr* e, cspv_type* want, int wrap);
static void cspv_wg_node(cspv_wg* g, cspv_expr* e, int wrap);

static void cspv_wg_float_lit(cspv_wg* g, double v)
{
	char buf[64];
	snprintf(buf, sizeof(buf), "%.9g", v);
	bool has_mark = false;
	for (const char* p = buf; *p; p++) {
		if (*p == '.' || *p == 'e' || *p == 'E') { has_mark = true; break; }
	}
	sfmt_append(g->ctx->tp_out, has_mark ? "%s" : "%s.0", buf);
}

static void cspv_wg_int_lit(cspv_wg* g, int32_t v)
{
	if (v < 0) sfmt_append(g->ctx->tp_out, "(%d)", v);
	else sfmt_append(g->ctx->tp_out, "%d", v);
}

static bool cspv_wg_is_numeric(cspv_type* t)
{
	if (!t) return false;
	if (t->kind != CSPV_T_VEC && t->kind != CSPV_T_INT && t->kind != CSPV_T_UINT && t->kind != CSPV_T_FLOAT) return false;
	cspv_type_kind k = cspv_elem_type(t)->kind;
	return k == CSPV_T_INT || k == CSPV_T_UINT || k == CSPV_T_FLOAT;
}

static bool cspv_wg_is_scalar_or_vec(cspv_type* t)
{
	return t && (t->kind == CSPV_T_VEC || t->kind == CSPV_T_BOOL || t->kind == CSPV_T_INT ||
		t->kind == CSPV_T_UINT || t->kind == CSPV_T_FLOAT);
}

// Print `e` converted to `want`'s element kind (keeping its own component count), the way
// codegen converted it implicitly. Integer literals convert in place.
static void cspv_wg_expr_to(cspv_wg* g, cspv_expr* e, cspv_type* want, int wrap)
{
	cspv_type* have = cspv_wg_rtype(g, e);
	if (want && have && cspv_wg_is_scalar_or_vec(want) && cspv_wg_is_scalar_or_vec(have)) {
		cspv_type* we = cspv_elem_type(want);
		cspv_type* he = cspv_elem_type(have);
		if (we->kind != he->kind) {
			if (e->kind == CSPV_E_INT_LIT || e->kind == CSPV_E_UINT_LIT) {
				if (we->kind == CSPV_T_FLOAT) { cspv_wg_float_lit(g, e->kind == CSPV_E_INT_LIT ? (double)(int32_t)e->u.ival : (double)(uint32_t)e->u.ival); return; }
				if (we->kind == CSPV_T_UINT) { sfmt_append(g->ctx->tp_out, "%uu", (uint32_t)e->u.ival); return; }
				if (we->kind == CSPV_T_INT) { cspv_wg_int_lit(g, (int32_t)e->u.ival); return; }
			}
			if (e->kind == CSPV_E_FLOAT_LIT && (we->kind == CSPV_T_INT || we->kind == CSPV_T_UINT)) {
				sfmt_append(g->ctx->tp_out, we->kind == CSPV_T_UINT ? "%uu" : "%d", we->kind == CSPV_T_UINT ? (uint32_t)e->u.fval : (uint32_t)(int32_t)e->u.fval);
				return;
			}
			if (e->kind == CSPV_E_UNARY && e->u.un.op == '-' && we->kind == CSPV_T_FLOAT &&
			    (e->u.un.e->kind == CSPV_E_INT_LIT || e->u.un.e->kind == CSPV_E_UINT_LIT)) {
				if (wrap >= 2) spush(g->ctx->tp_out, '(');
				spush(g->ctx->tp_out, '-');
				cspv_wg_float_lit(g, (double)e->u.un.e->u.ival);
				if (wrap >= 2) spush(g->ctx->tp_out, ')');
				return;
			}
			cspv_type* target = cspv_vec_type(g->ctx, we, cspv_num_components(have));
			sfmt_append(g->ctx->tp_out, "%s(", cspv_wg_type(g, target));
			cspv_wg_node(g, e, 0);
			spush(g->ctx->tp_out, ')');
			return;
		}
	}
	cspv_wg_node(g, e, wrap);
}

static void cspv_wg_expr(cspv_wg* g, cspv_expr* e, int wrap)
{
	cspv_wg_expr_to(g, e, e->want, wrap);
}

// `e` converted to `elem` and splatted to `n` components (n == 1: just converted).
static void cspv_wg_splat(cspv_wg* g, cspv_expr* e, cspv_type* elem, int n)
{
	cspv_type* t = cspv_wg_rtype(g, e);
	if (n > 1 && t && t->kind != CSPV_T_VEC) {
		sfmt_append(g->ctx->tp_out, "%s(", cspv_wg_type(g, cspv_vec_type(g->ctx, elem, n)));
		cspv_wg_expr_to(g, e, elem, 0);
		spush(g->ctx->tp_out, ')');
		return;
	}
	cspv_wg_expr_to(g, e, t ? cspv_vec_type(g->ctx, elem, cspv_num_components(t)) : elem, 0);
}

static void cspv_wg_ref(cspv_wg* g, const char* name)
{
	for (int i = (int)asize(g->shadows) - 1; i >= 0; i--) {
		if (g->shadows[i] == name) {
			if (g->shadow_ptr[i]) sfmt_append(g->ctx->tp_out, "(*%s)", cspv_wg_id(g, name));
			else sappend(g->ctx->tp_out, cspv_wg_id(g, name));
			return;
		}
	}
	for (int i = 0; i < (int)asize(g->rename_from); i++) {
		if (g->rename_from[i] == name) {
			sappend(g->ctx->tp_out, g->rename_to[i]);
			return;
		}
	}
	sappend(g->ctx->tp_out, cspv_wg_id(g, name));
}

// Module-scope variable holding a buffer block (or a shared variable for member -1).
static void cspv_wg_storage_var(cspv_wg* g, cspv_decl* d, int member)
{
	if (member < 0) {
		sappend(g->ctx->tp_out, cspv_wg_id(g, d->name));
	} else if (d->instance_name) {
		sfmt_append(g->ctx->tp_out, "%s.%s", cspv_wg_id(g, d->instance_name), cspv_wg_id(g, d->member_names[member]));
	} else {
		sfmt_append(g->ctx->tp_out, "cspv_sb_%s.%s", d->name, cspv_wg_id(g, d->member_names[member]));
	}
}

static cspv_type* cspv_wg_atom_var_type(cspv_wg_atom* a)
{
	return a->member < 0 ? a->decl->type : a->decl->member_types[a->member];
}

// The scalar atomic a path addresses (component `comp` of a flattened vector element).
static void cspv_wg_atom_lv(cspv_wg* g, cspv_wg_apath* p, int comp)
{
	cspv_wg_storage_var(g, p->atom->decl, p->atom->member);
	int cols = p->atom->cols;
	if (!p->index && cols == 1) return;
	spush(g->ctx->tp_out, '[');
	if (cols > 1) {
		if (p->index) {
			sappend(g->ctx->tp_out, "u32(");
			cspv_wg_expr(g, p->index, 0);
			sfmt_append(g->ctx->tp_out, ") * %du + %du", cols, comp);
		} else {
			sfmt_append(g->ctx->tp_out, "%d", comp);
		}
	} else {
		cspv_wg_expr(g, p->index, 0);
	}
	spush(g->ctx->tp_out, ']');
}

static void cspv_wg_atom_check_element(cspv_wg* g, cspv_wg_apath* p, int line)
{
	if (!p->index && cspv_wg_atom_var_type(p->atom)->kind == CSPV_T_ARRAY) {
		cspv_errorf(g->ctx, line, "an atomically used array can only be accessed by element in WGSL output");
	}
}

static void cspv_wg_atom_read(cspv_wg* g, cspv_wg_apath* p, int line)
{
	cspv_wg_atom_check_element(g, p, line);
	int n = p->ncomps ? p->ncomps : p->atom->cols;
	if (n == 1) {
		sappend(g->ctx->tp_out, "atomicLoad(&");
		cspv_wg_atom_lv(g, p, p->ncomps ? p->comps[0] : 0);
		spush(g->ctx->tp_out, ')');
		return;
	}
	sfmt_append(g->ctx->tp_out, "%s(", cspv_wg_type(g, cspv_vec_type(g->ctx, p->atom->scalar, n)));
	for (int i = 0; i < n; i++) {
		if (i) sappend(g->ctx->tp_out, ", ");
		sappend(g->ctx->tp_out, "atomicLoad(&");
		cspv_wg_atom_lv(g, p, p->ncomps ? p->comps[i] : i);
		spush(g->ctx->tp_out, ')');
	}
	spush(g->ctx->tp_out, ')');
}

static int cspv_wg_op_class(int op)
{
	switch (op) {
	case '*': case '/': case '%': return 1;
	case '+': case '-': return 2;
	case CSPV_P_SHL: case CSPV_P_SHR: return 3;
	case '<': case '>': case CSPV_P_LE: case CSPV_P_GE: case CSPV_P_EQ: case CSPV_P_NE: return 4;
	case '&': return 5;
	case '|': return 6;
	case '^': return 7;
	case CSPV_P_AND: return 8;
	case CSPV_P_OR: return 9;
	default: return 0;
	}
}

// Whether a binary child of a binary `pop` needs parentheses under WGSL's grammar.
static int cspv_wg_child_wrap(int pop, cspv_expr* c, bool right)
{
	if (c->kind != CSPV_E_BINARY) return 1;
	int pc = cspv_wg_op_class(pop);
	int cc = cspv_wg_op_class(c->u.bin.op);
	if (cc == 0) return 1;
	if (pc <= 2 && cc <= 2) {
		if (cc < pc) return 0;
		if (cc == pc && !right) return 0;
		return 1;
	}
	if (pc == 4 && cc <= 3) return 0;
	if ((pc == 8 || pc == 9) && cc <= 4) return 0;
	if (pc == cc && pc >= 5 && !right) return 0;
	return 1;
}

// A shift amount: WGSL wants u32 (vecN<u32> for vector shifts).
static void cspv_wg_shift_amount(cspv_wg* g, cspv_expr* r, int n)
{
	cspv_type* rt = cspv_wg_rtype(g, r);
	int rn = rt ? cspv_num_components(rt) : 1;
	if (r->kind == CSPV_E_INT_LIT || r->kind == CSPV_E_UINT_LIT) {
		if (n > 1) sfmt_append(g->ctx->tp_out, "vec%du(%uu)", n, (uint32_t)r->u.ival);
		else sfmt_append(g->ctx->tp_out, "%uu", (uint32_t)r->u.ival);
		return;
	}
	bool ru = rt && cspv_elem_type(rt)->kind == CSPV_T_UINT;
	if (ru && rn == n) { cspv_wg_expr(g, r, 1); return; }
	if (n > 1 && rn == 1) {
		sfmt_append(g->ctx->tp_out, "vec%du(", n);
		if (!ru) sappend(g->ctx->tp_out, "u32(");
		cspv_wg_expr(g, r, 0);
		if (!ru) spush(g->ctx->tp_out, ')');
		spush(g->ctx->tp_out, ')');
		return;
	}
	if (n > 1) sfmt_append(g->ctx->tp_out, "vec%du(", n);
	else sappend(g->ctx->tp_out, "u32(");
	cspv_wg_expr(g, r, 0);
	spush(g->ctx->tp_out, ')');
}

static void cspv_wg_call(cspv_wg* g, cspv_expr* e);

static void cspv_wg_binary(cspv_wg* g, cspv_expr* e, int wrap)
{
	cspv_ctx* ctx = g->ctx;
	int op = e->u.bin.op;
	cspv_expr* l = e->u.bin.l;
	cspv_expr* r = e->u.bin.r;
	if (cspv_tp_is_assign_op(op)) cspv_errorf(ctx, e->line, "assignments inside expressions are not supported in WGSL output");
	if (op == ',') cspv_errorf(ctx, e->line, "the comma operator is not supported in WGSL output outside for-loop updates");
	cspv_type* lt = cspv_wg_rtype(g, l);
	cspv_type* rt = cspv_wg_rtype(g, r);
	// `a < b, c > d` in an argument list would parse as a template list: ordered comparisons
	// always carry their own parentheses.
	bool ordered = op == '<' || op == '>' || op == CSPV_P_LE || op == CSPV_P_GE;
	bool paren = wrap >= 1 || ordered;
	if (paren) spush(ctx->tp_out, '(');

	if (op == CSPV_P_AND || op == CSPV_P_OR) {
		cspv_wg_expr(g, l, cspv_wg_child_wrap(op, l, false));
		sappend(ctx->tp_out, op == CSPV_P_AND ? " && " : " || ");
		cspv_wg_expr(g, r, cspv_wg_child_wrap(op, r, true));
	} else if (op == CSPV_P_SHL || op == CSPV_P_SHR) {
		cspv_wg_expr(g, l, 1);
		sappend(ctx->tp_out, op == CSPV_P_SHL ? " << " : " >> ");
		cspv_wg_shift_amount(g, r, lt ? cspv_num_components(lt) : 1);
	} else {
		bool equality = op == CSPV_P_EQ || op == CSPV_P_NE;
		if (equality && ((lt && (lt->kind == CSPV_T_STRUCT || lt->kind == CSPV_T_ARRAY || lt->kind == CSPV_T_MAT)) ||
		                 (rt && (rt->kind == CSPV_T_STRUCT || rt->kind == CSPV_T_ARRAY || rt->kind == CSPV_T_MAT)))) {
			cspv_errorf(ctx, e->line, "==/!= on structs, arrays, or matrices is not supported in WGSL output");
		}
		bool vec_eq = equality && ((lt && lt->kind == CSPV_T_VEC) || (rt && rt->kind == CSPV_T_VEC));
		// Re-balance mixed element kinds the way codegen did (int -> uint -> float).
		cspv_type* elem = NULL;
		if (cspv_wg_is_numeric(lt) && cspv_wg_is_numeric(rt)) {
			cspv_type_kind lk = cspv_elem_type(lt)->kind;
			cspv_type_kind rk = cspv_elem_type(rt)->kind;
			elem = cspv_promo_rank(lk) >= cspv_promo_rank(rk) ? cspv_elem_type(lt) : cspv_elem_type(rt);
		}
		int ln = lt && lt->kind != CSPV_T_MAT ? cspv_num_components(lt) : 0;
		int rn = rt && rt->kind != CSPV_T_MAT ? cspv_num_components(rt) : 0;
		// Bitwise ops and vector equality take no scalar/vector mixing: splat the scalar side.
		bool splat = (op == '&' || op == '|' || op == '^' || vec_eq) && ln && rn && ln != rn;
		bool mat_div = op == '/' && lt && lt->kind == CSPV_T_MAT;
		if (vec_eq) sappend(ctx->tp_out, op == CSPV_P_EQ ? "all(" : "any(");
		int lw = vec_eq ? 1 : cspv_wg_child_wrap(op, l, false);
		int rw = vec_eq ? 1 : cspv_wg_child_wrap(op, r, true);
		if (elem && splat && ln == 1) cspv_wg_splat(g, l, elem, rn);
		else if (elem) cspv_wg_expr_to(g, l, cspv_vec_type(ctx, elem, ln), lw);
		else cspv_wg_expr(g, l, lw);
		if (mat_div) {
			sappend(ctx->tp_out, " * (1.0 / ");
			cspv_wg_expr_to(g, r, ctx->t_float, 1);
			spush(ctx->tp_out, ')');
		} else {
			sfmt_append(ctx->tp_out, " %s ", cspv_tp_op_str(op));
			if (elem && splat && rn == 1) cspv_wg_splat(g, r, elem, ln);
			else if (elem) cspv_wg_expr_to(g, r, cspv_vec_type(ctx, elem, rn), rw);
			else cspv_wg_expr(g, r, rw);
		}
		if (vec_eq) spush(ctx->tp_out, ')');
	}
	if (paren) spush(ctx->tp_out, ')');
}

static void cspv_wg_node(cspv_wg* g, cspv_expr* e, int wrap)
{
	cspv_ctx* ctx = g->ctx;
	const char* lowered = map_get(g->lowered, (uint64_t)(uintptr_t)e);
	if (lowered) {
		sappend(ctx->tp_out, lowered);
		return;
	}
	if ((e->kind == CSPV_E_REF || e->kind == CSPV_E_MEMBER || e->kind == CSPV_E_INDEX) && asize(g->atoms)) {
		cspv_wg_apath p;
		if (cspv_wg_atom_path(g, e, &p)) {
			cspv_wg_atom_read(g, &p, e->line);
			return;
		}
	}
	switch (e->kind) {
	case CSPV_E_FLOAT_LIT: cspv_wg_float_lit(g, e->u.fval); break;
	case CSPV_E_INT_LIT: cspv_wg_int_lit(g, (int32_t)e->u.ival); break;
	case CSPV_E_UINT_LIT: sfmt_append(ctx->tp_out, "%uu", (uint32_t)e->u.ival); break;
	case CSPV_E_BOOL_LIT: sappend(ctx->tp_out, e->u.bval ? "true" : "false"); break;
	case CSPV_E_REF: cspv_wg_ref(g, e->u.name); break;

	case CSPV_E_MEMBER: {
		cspv_type* bt = cspv_wg_rtype(g, e->u.member.base);
		const char* m = e->u.member.member;
		if (bt && bt->kind == CSPV_T_VEC) {
			cspv_wg_expr(g, e->u.member.base, 2);
			spush(ctx->tp_out, '.');
			static const char xyzw[] = "xyzw";
			for (int i = 0; m[i]; i++) {
				int c = cspv_wg_swizzle_comp(m[i]);
				spush(ctx->tp_out, (m[i] == 's' || m[i] == 't' || m[i] == 'p' || m[i] == 'q') ? xyzw[c] : m[i]);
			}
		} else if (bt && bt->kind != CSPV_T_STRUCT) {
			// Scalar swizzle: .x is the scalar itself, wider ones splat.
			int n = (int)strlen(m);
			if (n == 1) {
				cspv_wg_expr(g, e->u.member.base, wrap);
			} else {
				sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, cspv_vec_type(ctx, bt, n)));
				cspv_wg_expr(g, e->u.member.base, 0);
				spush(ctx->tp_out, ')');
			}
		} else {
			cspv_wg_expr(g, e->u.member.base, 2);
			sfmt_append(ctx->tp_out, ".%s", cspv_wg_id(g, m));
		}
		break;
	}

	case CSPV_E_INDEX:
		cspv_wg_expr(g, e->u.index.base, 2);
		spush(ctx->tp_out, '[');
		cspv_wg_expr(g, e->u.index.index, 0);
		spush(ctx->tp_out, ']');
		break;

	case CSPV_E_LENGTH: {
		cspv_expr* b = e->u.member.base;
		cspv_type* bt = cspv_wg_rtype(g, b);
		if (bt && bt->kind == CSPV_T_ARRAY && bt->cols >= 0) {
			sfmt_append(ctx->tp_out, "%d", bt->cols);
		} else {
			cspv_wg_apath p;
			if (cspv_wg_atom_path(g, b, &p)) cspv_errorf(ctx, e->line, ".length() of an atomically used array is not supported in WGSL output");
			sappend(ctx->tp_out, "i32(arrayLength(&");
			cspv_wg_expr(g, b, 2);
			sappend(ctx->tp_out, "))");
		}
		break;
	}

	case CSPV_E_CALL:
		cspv_wg_call(g, e);
		break;

	case CSPV_E_UNARY: {
		int op = e->u.un.op;
		if (op == CSPV_P_INC || op == CSPV_P_DEC) {
			cspv_errorf(ctx, e->line, "++/-- inside expressions is not supported in WGSL output");
		}
		if (op == '+') {
			cspv_wg_expr(g, e->u.un.e, wrap);
			break;
		}
		cspv_type* t = cspv_wg_rtype(g, e->u.un.e);
		if (op == '-' && t && cspv_wg_is_numeric(t) && cspv_elem_type(t)->kind == CSPV_T_UINT) {
			// WGSL has no unary minus on unsigned values; GLSL's wraps.
			sfmt_append(ctx->tp_out, "(%s(0u) - ", cspv_wg_type(g, t));
			cspv_wg_expr(g, e->u.un.e, 1);
			spush(ctx->tp_out, ')');
			break;
		}
		if (op == '-' && t && t->kind == CSPV_T_MAT) {
			// No unary minus on matrices.
			spush(ctx->tp_out, '(');
			cspv_wg_expr(g, e->u.un.e, 1);
			sappend(ctx->tp_out, " * -1.0)");
			break;
		}
		if (wrap >= 2) spush(ctx->tp_out, '(');
		spush(ctx->tp_out, (char)op);
		cspv_wg_expr(g, e->u.un.e, 2);
		if (wrap >= 2) spush(ctx->tp_out, ')');
		break;
	}

	case CSPV_E_BINARY:
		cspv_wg_binary(g, e, wrap);
		break;

	case CSPV_E_COND: {
		cspv_type* t = cspv_wg_etype(g, e->u.cond.a);
		if (!t) t = cspv_wg_etype(g, e->u.cond.b);
		if (t && !cspv_wg_is_scalar_or_vec(t)) {
			cspv_errorf(ctx, e->line, "?: on struct, array, or matrix values is not supported in WGSL output");
		}
		sappend(ctx->tp_out, "select(");
		cspv_wg_expr(g, e->u.cond.b, 0);
		sappend(ctx->tp_out, ", ");
		cspv_wg_expr(g, e->u.cond.a, 0);
		sappend(ctx->tp_out, ", ");
		cspv_wg_expr(g, e->u.cond.c, 0);
		spush(ctx->tp_out, ')');
		break;
	}
	}
}

//--------------------------------------------------------------------------------------------------
// WGSL: calls.

// Constructors. WGSL constructors take exactly-typed components: every argument converts to
// the element type explicitly; diagonal and resizing matrix constructors go through helpers.
static void cspv_wg_ctor(cspv_wg* g, cspv_expr* e, cspv_type* t)
{
	cspv_ctx* ctx = g->ctx;
	CK_DYNA cspv_expr** args = e->u.call.args;
	int argc = (int)asize(args);
	if (t->kind == CSPV_T_STRUCT) {
		sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
		for (int i = 0; i < argc; i++) {
			if (i) sappend(ctx->tp_out, ", ");
			cspv_wg_expr_to(g, args[i], i < (int)asize(t->field_types) ? t->field_types[i] : NULL, 0);
		}
		spush(ctx->tp_out, ')');
		return;
	}
	if (t->kind == CSPV_T_MAT) {
		int cols = t->cols;
		int rows = t->rows ? t->rows : t->cols;
		if (argc == 1) {
			cspv_type* a = cspv_wg_rtype(g, args[0]);
			if (a && a->kind == CSPV_T_MAT) {
				if (a->cols == cols) {
					sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
					cspv_wg_expr(g, args[0], 0);
				} else {
					g->helpers |= CSPV_WGH_MATCVT << ((a->cols - 2) * 3 + (cols - 2));
					sfmt_append(ctx->tp_out, "cspv_mat%d_from%d(", cols, a->cols);
					cspv_wg_expr(g, args[0], 0);
				}
			} else if (a && a->kind == CSPV_T_VEC) {
				g->helpers |= CSPV_WGH_MAT2_VEC4;
				sappend(ctx->tp_out, "cspv_mat2_from_vec4(");
				cspv_wg_expr_to(g, args[0], ctx->t_vec[2], 0);
			} else {
				g->helpers |= CSPV_WGH_DIAG << (cols - 2);
				sfmt_append(ctx->tp_out, "cspv_diag%d(", cols);
				cspv_wg_expr_to(g, args[0], ctx->t_float, 0);
			}
			spush(ctx->tp_out, ')');
			return;
		}
		bool all_scalar = argc == cols * rows;
		bool all_cols = argc == cols;
		for (int i = 0; i < argc; i++) {
			cspv_type* a = cspv_wg_rtype(g, args[i]);
			if (!a || a->kind == CSPV_T_VEC) all_scalar = false;
			if (!a || a->kind != CSPV_T_VEC || a->cols != rows) all_cols = false;
		}
		if (!all_scalar && !all_cols) {
			cspv_errorf(ctx, e->line, "matrix constructors mixing vectors and scalars are not supported in WGSL output");
		}
		sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
		for (int i = 0; i < argc; i++) {
			if (i) sappend(ctx->tp_out, ", ");
			cspv_type* a = cspv_wg_rtype(g, args[i]);
			cspv_wg_expr_to(g, args[i], cspv_vec_type(ctx, ctx->t_float, cspv_num_components(a)), 0);
		}
		spush(ctx->tp_out, ')');
		return;
	}
	if (t->kind == CSPV_T_VEC) {
		int n = t->cols;
		cspv_type* elem = t->elem;
		if (argc == 1) {
			cspv_type* a = cspv_wg_rtype(g, args[0]);
			if (a && a->kind == CSPV_T_VEC && a->cols > n) {
				static const char* swz[3] = { "xy", "xyz", "xyzw" };
				if (a->elem == elem) {
					cspv_wg_expr(g, args[0], 2);
					sfmt_append(ctx->tp_out, ".%s", swz[n - 2]);
				} else {
					sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
					cspv_wg_expr(g, args[0], 2);
					sfmt_append(ctx->tp_out, ".%s)", swz[n - 2]);
				}
				return;
			}
			sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
			if (a && a->kind == CSPV_T_VEC) cspv_wg_expr(g, args[0], 0); // Conversion constructor.
			else if (a && a->kind == CSPV_T_BOOL && elem->kind != CSPV_T_BOOL) {
				sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, elem));
				cspv_wg_expr(g, args[0], 0);
				spush(ctx->tp_out, ')');
			} else if (a && elem->kind == CSPV_T_BOOL && a->kind != CSPV_T_BOOL) {
				sappend(ctx->tp_out, "bool(");
				cspv_wg_expr(g, args[0], 0);
				spush(ctx->tp_out, ')');
			} else cspv_wg_expr_to(g, args[0], elem, 0);
			spush(ctx->tp_out, ')');
			return;
		}
		sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
		int remaining = n;
		for (int i = 0; i < argc && remaining > 0; i++) {
			if (i) sappend(ctx->tp_out, ", ");
			cspv_type* a = cspv_wg_rtype(g, args[i]);
			if (a && a->kind == CSPV_T_MAT) cspv_errorf(ctx, e->line, "vector constructors from matrices are not supported in WGSL output");
			int k = a ? cspv_num_components(a) : 1;
			bool same = a && cspv_elem_type(a)->kind == elem->kind;
			bool boolish = a && (cspv_elem_type(a)->kind == CSPV_T_BOOL) != (elem->kind == CSPV_T_BOOL);
			if (k > remaining) {
				// Partially consumed trailing vector.
				static const char* swz[4] = { "x", "xy", "xyz", "xyzw" };
				cspv_type* part = cspv_vec_type(ctx, elem, remaining);
				if (!same) sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, part));
				cspv_wg_expr(g, args[i], 2);
				sfmt_append(ctx->tp_out, ".%s", swz[remaining - 1]);
				if (!same) spush(ctx->tp_out, ')');
				remaining = 0;
				break;
			}
			if (boolish) {
				sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, cspv_vec_type(ctx, elem, k)));
				cspv_wg_expr(g, args[i], 0);
				spush(ctx->tp_out, ')');
			} else {
				cspv_wg_expr_to(g, args[i], cspv_vec_type(ctx, elem, k), 0);
			}
			remaining -= k;
		}
		spush(ctx->tp_out, ')');
		return;
	}
	// Scalar conversions (from a vector: its first component).
	sfmt_append(ctx->tp_out, "%s(", cspv_wg_type(g, t));
	if (argc == 1) {
		cspv_type* a = cspv_wg_rtype(g, args[0]);
		cspv_wg_expr(g, args[0], a && a->kind == CSPV_T_VEC ? 2 : 0);
		if (a && a->kind == CSPV_T_VEC) sappend(ctx->tp_out, ".x");
	}
	spush(ctx->tp_out, ')');
}

static const char* cspv_wg_sampler_name(const char* name)
{
	char buf[160];
	snprintf(buf, sizeof(buf), "cspv_smp_%s", name);
	return sintern(buf);
}

// Array-layer coordinate: GLSL selects round-to-nearest of the float layer.
static void cspv_wg_layer(cspv_wg* g, cspv_expr* p, const char* comp)
{
	sappend(g->ctx->tp_out, "i32(floor(");
	cspv_wg_expr(g, p, 2);
	sfmt_append(g->ctx->tp_out, ".%s + 0.5))", comp);
}

static void cspv_wg_texture(cspv_wg* g, cspv_expr* e)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	const char* name = e->u.call.name;
	CK_DYNA cspv_expr** args = e->u.call.args;
	const char* s = args[0]->u.name;
	const char* tex = cspv_wg_id(g, s);
	const char* smp = cspv_wg_sampler_name(s);
	int sdim = args[0]->rtype->cols;
	bool frag = ctx->stage == CSPV_STAGE_FRAGMENT;
	bool shadow = cspv_wg_shadow_dim(sdim);
	bool arrayed = sdim == CSPV_SDIM_2D_ARRAY;
	bool sample = !strcmp(name, "texture") || !strcmp(name, "textureLod") || !strcmp(name, "textureGrad") || !strcmp(name, "textureOffset");
	if (sample && args[0]->rtype->elem && args[0]->rtype->elem->kind == CSPV_T_UINT) {
		cspv_errorf(ctx, e->line, "'%s' on a usampler2D is not supported in WGSL output (integer textures cannot be filtered; use texelFetch)", name);
	}
	if (shadow && sample) {
		// Comparison fetches are level zero, as on every other backend (single-mip shadow
		// maps); textureLod's lod and textureGrad's gradients drop accordingly.
		sfmt_append(*out, "textureSampleCompareLevel(%s, %s, ", tex, smp);
		if (sdim == CSPV_SDIM_2D_ARRAY_SHADOW) {
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".xy, ");
			cspv_wg_layer(g, args[1], "z");
			sappend(*out, ", ");
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".w)");
		} else if (sdim == CSPV_SDIM_CUBE_SHADOW) {
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".xyz, ");
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".w)");
		} else {
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".xy, ");
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".z)");
		}
		return;
	}
	if (sample) {
		bool lod = !strcmp(name, "textureLod");
		bool grad = !strcmp(name, "textureGrad");
		bool offset = !strcmp(name, "textureOffset");
		bool level0 = !frag && !lod && !grad; // No derivatives outside fragment shaders.
		sfmt_append(*out, "%s(%s, %s, ", grad ? "textureSampleGrad" : (lod || level0) ? "textureSampleLevel" : "textureSample", tex, smp);
		if (arrayed) {
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".xy, ");
			cspv_wg_layer(g, args[1], "z");
		} else {
			cspv_wg_expr(g, args[1], 0);
		}
		if (lod) {
			sappend(*out, ", ");
			cspv_wg_expr_to(g, args[2], ctx->t_float, 0);
		} else if (grad) {
			sappend(*out, ", ");
			cspv_wg_expr(g, args[2], 0);
			sappend(*out, ", ");
			cspv_wg_expr(g, args[3], 0);
		} else if (level0) {
			sappend(*out, ", 0.0");
		}
		if (offset) {
			sappend(*out, ", ");
			cspv_wg_expr(g, args[2], 0);
		}
		spush(*out, ')');
		return;
	}
	if (!strcmp(name, "texelFetch")) {
		sfmt_append(*out, "textureLoad(%s, ", tex);
		if (arrayed) {
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".xy, ");
			cspv_wg_expr(g, args[1], 2);
			sappend(*out, ".z");
		} else {
			cspv_wg_expr(g, args[1], 0);
		}
		sappend(*out, ", ");
		cspv_wg_expr(g, args[2], 0);
		spush(*out, ')');
		return;
	}
	// textureSize.
	if (arrayed || sdim == CSPV_SDIM_2D_ARRAY_SHADOW) {
		sfmt_append(*out, "vec3i(vec3u(textureDimensions(%s, ", tex);
		cspv_wg_expr(g, args[1], 0);
		sfmt_append(*out, "), textureNumLayers(%s)))", tex);
	} else {
		sfmt_append(*out, sdim == CSPV_SDIM_3D ? "vec3i(textureDimensions(%s, " : "vec2i(textureDimensions(%s, ", tex);
		cspv_wg_expr(g, args[1], 0);
		sappend(*out, "))");
	}
}

static int cspv_wg_hoist_temp(cspv_wg* g, cspv_expr* arg)
{
	for (int i = 0; i < (int)asize(g->hoists); i++) {
		if (g->hoists[i].arg == arg) return g->hoists[i].temp;
	}
	return -1;
}

// An out/inout argument that can pass straight through: a whole local variable (as &x) or an
// out/inout parameter of the current function (already a pointer).
static bool cspv_wg_out_arg_direct(cspv_wg* g, cspv_expr* a, bool* is_ptr)
{
	if (a->kind != CSPV_E_REF) return false;
	for (int i = (int)asize(g->shadows) - 1; i >= 0; i--) {
		if (g->shadows[i] == a->u.name) {
			*is_ptr = g->shadow_ptr[i];
			return true;
		}
	}
	return false;
}

static void cspv_wg_user_call(cspv_wg* g, cspv_expr* e, cspv_decl* f)
{
	cspv_ctx* ctx = g->ctx;
	CK_DYNA cspv_expr** args = e->u.call.args;
	sfmt_append(ctx->tp_out, "%s(", cspv_wg_func_name(g, f));
	for (int i = 0; i < f->num_params; i++) {
		if (i) sappend(ctx->tp_out, ", ");
		cspv_param* p = f->params + i;
		cspv_expr* a = args[i];
		if (p->type->kind == CSPV_T_SAMPLER2D) {
			if (a->kind != CSPV_E_REF) cspv_errorf(ctx, e->line, "sampler arguments must name a sampler in WGSL output");
			sfmt_append(ctx->tp_out, "%s, %s", cspv_wg_id(g, a->u.name), cspv_wg_sampler_name(a->u.name));
		} else if (p->type->kind == CSPV_T_IMAGE2D) {
			cspv_errorf(ctx, e->line, "%s function parameters are not supported in WGSL output", cspv_type_name(p->type));
		} else if (p->qual) {
			int t = cspv_wg_hoist_temp(g, a);
			bool is_ptr = false;
			if (t >= 0) sfmt_append(ctx->tp_out, "&cspv_o%d", t);
			else if (cspv_wg_out_arg_direct(g, a, &is_ptr)) sfmt_append(ctx->tp_out, is_ptr ? "%s" : "&%s", cspv_wg_id(g, a->u.name));
			else cspv_errorf(ctx, e->line, "out/inout argument %d of '%s' must be a local variable here in WGSL output", i + 1, f->name);
		} else {
			cspv_wg_expr_to(g, a, p->type, 0);
		}
	}
	spush(ctx->tp_out, ')');
}

static const char* cspv_wg_rename_intrinsic(const char* name, int argc)
{
	if (!strcmp(name, "inversesqrt")) return "inverseSqrt";
	if (!strcmp(name, "dFdx")) return "dpdx";
	if (!strcmp(name, "dFdy")) return "dpdy";
	if (!strcmp(name, "atan") && argc == 2) return "atan2";
	if (!strcmp(name, "packUnorm4x8")) return "pack4x8unorm";
	if (!strcmp(name, "packSnorm4x8")) return "pack4x8snorm";
	if (!strcmp(name, "packUnorm2x16")) return "pack2x16unorm";
	if (!strcmp(name, "packSnorm2x16")) return "pack2x16snorm";
	if (!strcmp(name, "packHalf2x16")) return "pack2x16float";
	if (!strcmp(name, "unpackUnorm4x8")) return "unpack4x8unorm";
	if (!strcmp(name, "unpackSnorm4x8")) return "unpack4x8snorm";
	if (!strcmp(name, "unpackUnorm2x16")) return "unpack2x16unorm";
	if (!strcmp(name, "unpackSnorm2x16")) return "unpack2x16snorm";
	if (!strcmp(name, "unpackHalf2x16")) return "unpack2x16float";
	return name;
}

// GLSL genType intrinsics whose scalar arguments splat against vector ones.
static bool cspv_wg_splats(const char* name)
{
	return !strcmp(name, "min") || !strcmp(name, "max") || !strcmp(name, "clamp") || !strcmp(name, "mix") ||
		!strcmp(name, "step") || !strcmp(name, "smoothstep") || !strcmp(name, "pow") || !strcmp(name, "mod") ||
		!strcmp(name, "atan");
}

static void cspv_wg_call(cspv_wg* g, cspv_expr* e)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	const char* name = e->u.call.name;
	CK_DYNA cspv_expr** args = e->u.call.args;
	int argc = (int)asize(args);

	if (e->u.call.array_size != -1) {
		cspv_type* elem = cspv_lookup_type(ctx, name);
		int len = e->u.call.array_size ? e->u.call.array_size : argc;
		sfmt_append(*out, "array<%s, %d>(", cspv_wg_type(g, elem), len);
		for (int i = 0; i < argc; i++) {
			if (i) sappend(*out, ", ");
			cspv_wg_expr_to(g, args[i], elem, 0);
		}
		spush(*out, ')');
		return;
	}
	cspv_type* ctor = cspv_lookup_type(ctx, name);
	if (ctor) {
		cspv_wg_ctor(g, e, ctor);
		return;
	}
	cspv_decl* f = cspv_wg_resolve(g, e);
	if (f) {
		cspv_wg_user_call(g, e, f);
		return;
	}
	if (argc >= 1 && args[0]->kind == CSPV_E_REF && args[0]->rtype && args[0]->rtype->kind == CSPV_T_SAMPLER2D) {
		cspv_wg_texture(g, e);
		return;
	}

	// Storage images.
	if (!strcmp(name, "imageLoad") || !strcmp(name, "imageStore") || !strcmp(name, "imageSize")) {
		if (args[0]->kind != CSPV_E_REF) cspv_errorf(ctx, e->line, "'%s' needs an image variable in WGSL output", name);
		const char* img = cspv_wg_id(g, args[0]->u.name);
		cspv_wg_image* im = cspv_wg_find_image(g, args[0]->u.name);
		if (!strcmp(name, "imageLoad")) {
			if (im && im->split) sfmt_append(*out, "textureLoad(cspv_ld_%s, ", args[0]->u.name);
			else sfmt_append(*out, "textureLoad(%s, ", img);
			cspv_wg_expr(g, args[1], 0);
			sappend(*out, im && im->split ? ", 0)" : ")");
		} else if (!strcmp(name, "imageStore")) {
			sfmt_append(*out, "textureStore(%s, ", img);
			cspv_wg_expr(g, args[1], 0);
			sappend(*out, ", ");
			cspv_wg_expr(g, args[2], 0);
			spush(*out, ')');
		} else {
			bool dim3 = args[0]->rtype && args[0]->rtype->kind == CSPV_T_IMAGE2D && args[0]->rtype->rows == CSPV_IDIM_3D;
			sfmt_append(*out, "%s(textureDimensions(%s))", dim3 ? "vec3i" : "vec2i", img);
		}
		return;
	}

	// Relational vector intrinsics: WGSL comparisons are already component-wise.
	const char* rel = cspv_hlsl_relational_op(name);
	if (rel) {
		cspv_type* at = cspv_wg_rtype(g, args[0]);
		cspv_type* bt = cspv_wg_rtype(g, args[1]);
		cspv_type* elem = NULL;
		if (cspv_wg_is_numeric(at) && cspv_wg_is_numeric(bt)) {
			cspv_type_kind ak = cspv_elem_type(at)->kind;
			cspv_type_kind bk = cspv_elem_type(bt)->kind;
			elem = cspv_promo_rank(ak) >= cspv_promo_rank(bk) ? cspv_elem_type(at) : cspv_elem_type(bt);
		}
		spush(*out, '(');
		if (elem) cspv_wg_expr_to(g, args[0], cspv_vec_type(ctx, elem, cspv_num_components(at)), 1);
		else cspv_wg_expr(g, args[0], 1);
		sfmt_append(*out, " %s ", rel);
		if (elem) cspv_wg_expr_to(g, args[1], cspv_vec_type(ctx, elem, cspv_num_components(bt)), 1);
		else cspv_wg_expr(g, args[1], 1);
		spush(*out, ')');
		return;
	}
	if (!strcmp(name, "not")) {
		sappend(*out, "(!");
		cspv_wg_expr(g, args[0], 2);
		spush(*out, ')');
		return;
	}

	// Barriers.
	if (!strcmp(name, "barrier") || !strcmp(name, "groupMemoryBarrier") || !strcmp(name, "memoryBarrierShared")) {
		sappend(*out, "workgroupBarrier()");
		return;
	}
	if (!strcmp(name, "memoryBarrier") || !strcmp(name, "memoryBarrierBuffer") || !strcmp(name, "memoryBarrierImage")) {
		sappend(*out, "storageBarrier()");
		return;
	}

	// Atomics.
	if (cspv_wg_is_atomic_call(name)) {
		cspv_wg_apath p;
		if (!cspv_wg_atom_path(g, args[0], &p)) cspv_errorf(ctx, e->line, "unsupported atomic destination in WGSL output");
		cspv_wg_atom_check_element(g, &p, e->line);
		if (p.ncomps > 1 || (p.ncomps == 0 && p.atom->cols > 1)) {
			cspv_errorf(ctx, e->line, "atomic destinations must be scalars in WGSL output");
		}
		if (cspv_wg_is_cas(e)) cspv_errorf(ctx, e->line, "atomicCompSwap was not lowered to a statement in WGSL output");
		sfmt_append(*out, "%s(&", name);
		cspv_wg_atom_lv(g, &p, p.ncomps ? p.comps[0] : 0);
		for (int i = 1; i < argc; i++) {
			sappend(*out, ", ");
			cspv_wg_expr_to(g, args[i], p.atom->scalar, 0);
		}
		spush(*out, ')');
		return;
	}

	// Bit casts, sized by the result.
	if (!strcmp(name, "floatBitsToInt") || !strcmp(name, "floatBitsToUint") ||
	    !strcmp(name, "intBitsToFloat") || !strcmp(name, "uintBitsToFloat")) {
		sfmt_append(*out, "bitcast<%s>(", cspv_wg_type(g, e->rtype));
		cspv_wg_expr(g, args[0], 0);
		spush(*out, ')');
		return;
	}

	// isnan/isinf on the bit pattern (WGSL has neither, and may assume finite math).
	if (!strcmp(name, "isnan") || !strcmp(name, "isinf")) {
		cspv_type* at = cspv_wg_rtype(g, args[0]);
		int n = at ? cspv_num_components(at) : 1;
		const char* ut = cspv_wg_type(g, cspv_vec_type(ctx, ctx->t_uint, n));
		sfmt_append(*out, "((bitcast<%s>(", ut);
		cspv_wg_expr(g, args[0], 0);
		if (n > 1) sfmt_append(*out, ") & %s(0x7fffffffu)) %s %s(0x7f800000u))", ut, !strcmp(name, "isnan") ? ">" : "==", ut);
		else sfmt_append(*out, ") & 0x7fffffffu) %s 0x7f800000u)", !strcmp(name, "isnan") ? ">" : "==");
		return;
	}

	// Integer bit ops. GLSL's counts and bit positions are int (no bit found: -1, which a u32
	// all-ones result converts to), its offsets and field widths int where WGSL's are u32.
	{
		const char* bit = NULL;
		if (!strcmp(name, "bitCount")) bit = "countOneBits";
		else if (!strcmp(name, "findLSB")) bit = "firstTrailingBit";
		else if (!strcmp(name, "findMSB")) bit = "firstLeadingBit";
		if (bit && argc == 1) {
			cspv_type* at = cspv_wg_rtype(g, args[0]);
			int n = at ? cspv_num_components(at) : 1;
			sfmt_append(*out, "%s(%s(", cspv_wg_type(g, cspv_vec_type(ctx, ctx->t_int, n)), bit);
			cspv_wg_expr(g, args[0], 0);
			sappend(*out, "))");
			return;
		}
		if (!strcmp(name, "bitfieldReverse") && argc == 1) {
			sappend(*out, "reverseBits(");
			cspv_wg_expr(g, args[0], 0);
			spush(*out, ')');
			return;
		}
		bool extract = !strcmp(name, "bitfieldExtract");
		if ((extract && argc == 3) || (!strcmp(name, "bitfieldInsert") && argc == 4)) {
			sappend(*out, extract ? "extractBits(" : "insertBits(");
			for (int i = 0; i < argc; i++) {
				bool count = i >= argc - 2;
				if (i) sappend(*out, ", ");
				if (count) sappend(*out, "u32(");
				cspv_wg_expr(g, args[i], 0);
				if (count) spush(*out, ')');
			}
			spush(*out, ')');
			return;
		}
	}

	if (!strcmp(name, "inverse")) {
		cspv_type* at = cspv_wg_rtype(g, args[0]);
		int n = at ? at->cols : 4;
		g->helpers |= CSPV_WGH_INVERSE << (n - 2);
		sfmt_append(*out, "cspv_inverse%d(", n);
		cspv_wg_expr(g, args[0], 0);
		spush(*out, ')');
		return;
	}

	// mix with a boolean selector is a select.
	if (!strcmp(name, "mix") && argc == 3) {
		cspv_type* st = cspv_wg_rtype(g, args[2]);
		if (st && cspv_elem_type(st)->kind == CSPV_T_BOOL) {
			sappend(*out, "select(");
			cspv_wg_expr(g, args[0], 0);
			sappend(*out, ", ");
			cspv_wg_expr(g, args[1], 0);
			sappend(*out, ", ");
			cspv_wg_expr(g, args[2], 0);
			spush(*out, ')');
			return;
		}
	}

	// Everything else: renames, with genType scalar arguments splatted.
	int cols = 1;
	cspv_type* elem = NULL;
	bool splat = cspv_wg_splats(name);
	if (splat) {
		for (int i = 0; i < argc; i++) {
			cspv_type* t = cspv_wg_etype(g, args[i]);
			if (t && t->kind == CSPV_T_VEC && t->cols > cols) cols = t->cols;
			if (t && !elem) elem = cspv_elem_type(t);
		}
	}
	if (!strcmp(name, "mod")) {
		g->helpers |= CSPV_WGH_MOD << (cols - 1);
		if (cols > 1) sfmt_append(*out, "cspv_mod%d(", cols);
		else sappend(*out, "cspv_mod(");
	} else {
		sfmt_append(*out, "%s(", cspv_wg_rename_intrinsic(name, argc));
	}
	for (int i = 0; i < argc; i++) {
		if (i) sappend(*out, ", ");
		cspv_type* t = cspv_wg_etype(g, args[i]);
		if (splat && cols > 1 && t && t->kind != CSPV_T_VEC) {
			sfmt_append(*out, "%s(", cspv_wg_type(g, cspv_vec_type(ctx, cspv_elem_type(t), cols)));
			cspv_wg_expr(g, args[i], 0);
			spush(*out, ')');
		} else {
			cspv_wg_expr(g, args[i], 0);
		}
	}
	spush(*out, ')');
	(void)elem;
}

//--------------------------------------------------------------------------------------------------
// WGSL: statements.

static void cspv_wg_stmt(cspv_wg* g, cspv_stmt* s);

static void cspv_wg_push_shadow(cspv_wg* g, const char* name, bool is_ptr)
{
	apush(g->shadows, name);
	apush(g->shadow_ptr, is_ptr);
}

static void cspv_wg_scope_begin(cspv_wg* g)
{
	apush(g->shadow_marks, (int)asize(g->shadows));
}

static void cspv_wg_scope_end(cspv_wg* g)
{
	int mark = apop(g->shadow_marks);
	while ((int)asize(g->shadows) > mark) {
		apop(g->shadows);
		apop(g->shadow_ptr);
	}
}

// GLSL fixes an out/inout l-value at the call: its subscripts evaluate once, before the call,
// so the copy-back lands where the copy-in read even if the call changes the index.
static void cspv_wg_pin_subscripts(cspv_wg* g, cspv_expr* e)
{
	while (e->kind == CSPV_E_MEMBER || e->kind == CSPV_E_INDEX) {
		if (e->kind == CSPV_E_MEMBER) {
			e = e->u.member.base;
			continue;
		}
		cspv_expr* x = e->u.index.index;
		if (x->kind != CSPV_E_INT_LIT && x->kind != CSPV_E_UINT_LIT) {
			char buf[32];
			snprintf(buf, sizeof(buf), "cspv_i%d", g->temp_counter++);
			const char* t = sintern(buf);
			cspv_wg_indent(g);
			sfmt_append(g->ctx->tp_out, "let %s = ", t);
			cspv_wg_node(g, x, 0);
			sappend(g->ctx->tp_out, ";\n");
			map_set(g->lowered, (uint64_t)(uintptr_t)x, t);
		}
		e = e->u.index.base;
	}
}

static void cspv_wg_hoist_visit(cspv_wg* g, cspv_expr* e, void* user)
{
	(void)user;
	if (e->kind != CSPV_E_CALL) return;
	cspv_decl* f = cspv_wg_resolve(g, e);
	if (!f) return;
	for (int i = 0; i < f->num_params; i++) {
		if (!f->params[i].qual) continue;
		cspv_expr* a = e->u.call.args[i];
		bool is_ptr = false;
		if (cspv_wg_out_arg_direct(g, a, &is_ptr) || cspv_wg_hoist_temp(g, a) >= 0) continue;
		cspv_wg_pin_subscripts(g, a);
		int t = g->temp_counter++;
		cspv_wg_indent(g);
		sfmt_append(g->ctx->tp_out, "var cspv_o%d: %s", t, cspv_wg_type(g, f->params[i].type));
		if (f->params[i].qual == 2) {
			sappend(g->ctx->tp_out, " = ");
			cspv_wg_expr(g, a, 0);
		}
		sappend(g->ctx->tp_out, ";\n");
		cspv_wg_hoist h;
		h.arg = a;
		h.temp = t;
		apush(g->hoists, h);
	}
}

// Pre-order walk that skips subtrees already lowered into temporaries (their calls were
// handled where they printed).
static void cspv_wg_hoist_walk(cspv_wg* g, cspv_expr* e)
{
	if (!e || map_get(g->lowered, (uint64_t)(uintptr_t)e)) return;
	cspv_wg_hoist_visit(g, e, NULL);
	switch (e->kind) {
	case CSPV_E_BINARY: cspv_wg_hoist_walk(g, e->u.bin.l); cspv_wg_hoist_walk(g, e->u.bin.r); break;
	case CSPV_E_UNARY: cspv_wg_hoist_walk(g, e->u.un.e); break;
	case CSPV_E_COND: cspv_wg_hoist_walk(g, e->u.cond.c); cspv_wg_hoist_walk(g, e->u.cond.a); cspv_wg_hoist_walk(g, e->u.cond.b); break;
	case CSPV_E_CALL: for (int i = 0; i < (int)asize(e->u.call.args); i++) cspv_wg_hoist_walk(g, e->u.call.args[i]); break;
	case CSPV_E_MEMBER: case CSPV_E_LENGTH: cspv_wg_hoist_walk(g, e->u.member.base); break;
	case CSPV_E_INDEX: cspv_wg_hoist_walk(g, e->u.index.base); cspv_wg_hoist_walk(g, e->u.index.index); break;
	default: break;
	}
}

// Temporaries for the out/inout arguments in `e` that cannot pass as pointers.
static int cspv_wg_hoist_begin(cspv_wg* g, cspv_expr* e)
{
	int base = (int)asize(g->hoists);
	// A statement-level comma hoists per side as cspv_wg_expr_stmt prints it; a nested one is
	// lowered, so the walk would skip it anyway.
	if (e && e->kind == CSPV_E_BINARY && e->u.bin.op == ',') return base;
	cspv_wg_hoist_walk(g, e);
	return base;
}

static void cspv_wg_assign(cspv_wg* g, cspv_expr* lhs, int op, cspv_expr* rhs, const char* rhs_text, bool inline_form, int line);

// Copy the temporaries of the current statement back into their arguments.
static void cspv_wg_hoist_end(cspv_wg* g, int base)
{
	int n = (int)asize(g->hoists);
	for (int i = base; i < n; i++) {
		char tmp[32];
		snprintf(tmp, sizeof(tmp), "cspv_o%d", g->hoists[i].temp);
		cspv_wg_assign(g, g->hoists[i].arg, '=', NULL, tmp, false, g->hoists[i].arg->line);
	}
	while ((int)asize(g->hoists) > base) apop(g->hoists);
}

static bool cspv_wg_multi_swizzle(cspv_wg* g, cspv_expr* e)
{
	if (e->kind != CSPV_E_MEMBER) return false;
	cspv_type* bt = cspv_wg_rtype(g, e->u.member.base);
	return bt && bt->kind == CSPV_T_VEC && strlen(e->u.member.member) > 1;
}

static void cspv_wg_rhs(cspv_wg* g, cspv_expr* rhs, const char* text, cspv_type* want, int wrap)
{
	if (text) sappend(g->ctx->tp_out, text);
	else cspv_wg_expr_to(g, rhs, want, wrap);
}

static const char* cspv_wg_atomic_rmw(int op)
{
	switch (op) {
	case CSPV_P_ADD_ASSIGN: return "atomicAdd";
	case CSPV_P_SUB_ASSIGN: return "atomicSub";
	case CSPV_P_AND_ASSIGN: return "atomicAnd";
	case CSPV_P_OR_ASSIGN: return "atomicOr";
	case CSPV_P_XOR_ASSIGN: return "atomicXor";
	default: return NULL;
	}
}

// An assignment statement `lhs op rhs` (rhs as an expression, or preprinted text of the lhs
// type). WGSL cannot assign through multi-component swizzles: those go component by component
// from a temporary. Atomic destinations become atomicStore/atomic read-modify-writes.
static void cspv_wg_assign(cspv_wg* g, cspv_expr* lhs, int op, cspv_expr* rhs, const char* rhs_text, bool inline_form, int line)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	cspv_type* lt = cspv_wg_rtype(g, lhs);
	cspv_type* rt = rhs ? cspv_wg_rtype(g, rhs) : lt;
	// Compound ops balance the rhs element kind to the lhs (shifts take u32 amounts).
	cspv_type* want = rhs ? rhs->want : NULL;
	if (op != '=' && rhs && cspv_wg_is_numeric(lt) && cspv_wg_is_numeric(rt) && cspv_elem_type(lt)->kind != cspv_elem_type(rt)->kind) {
		want = cspv_vec_type(ctx, cspv_elem_type(lt), cspv_num_components(rt));
	}

	cspv_wg_apath p;
	if (cspv_wg_atom_path(g, lhs, &p)) {
		cspv_wg_atom_check_element(g, &p, line);
		int n = p.ncomps ? p.ncomps : p.atom->cols;
		const char* rmw = op == '=' ? "atomicStore" : cspv_wg_atomic_rmw(op);
		if (!rmw) cspv_errorf(ctx, line, "'%s' on an atomically used variable is not supported in WGSL output", cspv_tp_op_str(op));
		if (n == 1) {
			if (!inline_form) cspv_wg_indent(g);
			sfmt_append(*out, "%s(&", rmw);
			cspv_wg_atom_lv(g, &p, p.ncomps ? p.comps[0] : 0);
			sappend(*out, ", ");
			cspv_wg_rhs(g, rhs, rhs_text, op == '=' ? p.atom->scalar : (want ? want : p.atom->scalar), 0);
			sappend(*out, inline_form ? ")" : ");\n");
			return;
		}
		if (inline_form) cspv_errorf(ctx, line, "vector writes to atomically used variables are not supported here in WGSL output");
		int t = g->temp_counter++;
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_indent(g);
		sfmt_append(*out, "let cspv_t%d = ", t);
		cspv_wg_rhs(g, rhs, rhs_text, want, 0);
		sappend(*out, ";\n");
		bool scalar_rhs = rt && rt->kind != CSPV_T_VEC;
		for (int i = 0; i < n; i++) {
			cspv_wg_indent(g);
			sfmt_append(*out, "%s(&", rmw);
			cspv_wg_atom_lv(g, &p, p.ncomps ? p.comps[i] : i);
			if (scalar_rhs) sfmt_append(*out, ", cspv_t%d);\n", t);
			else sfmt_append(*out, ", cspv_t%d.%c);\n", t, "xyzw"[i]);
		}
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
		return;
	}

	if (cspv_wg_multi_swizzle(g, lhs)) {
		if (inline_form) cspv_errorf(ctx, line, "multi-component swizzle assignment is not supported here in WGSL output");
		if (op == CSPV_P_SHL_ASSIGN || op == CSPV_P_SHR_ASSIGN) cspv_errorf(ctx, line, "shift-assign through a swizzle is not supported in WGSL output");
		const char* m = lhs->u.member.member;
		int t = g->temp_counter++;
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_indent(g);
		sfmt_append(*out, "let cspv_t%d = ", t);
		cspv_wg_rhs(g, rhs, rhs_text, want, 0);
		sappend(*out, ";\n");
		bool scalar_rhs = rt && rt->kind != CSPV_T_VEC;
		for (int i = 0; m[i]; i++) {
			int c = cspv_wg_swizzle_comp(m[i]);
			cspv_wg_indent(g);
			cspv_wg_expr(g, lhs->u.member.base, 2);
			sfmt_append(*out, ".%c %s ", "xyzw"[c], cspv_tp_op_str(op));
			if (scalar_rhs) sfmt_append(*out, "cspv_t%d;\n", t);
			else sfmt_append(*out, "cspv_t%d.%c;\n", t, "xyzw"[i]);
		}
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
		return;
	}

	if (!inline_form) cspv_wg_indent(g);
	if (op == CSPV_P_DIV_ASSIGN && lt && lt->kind == CSPV_T_MAT) {
		cspv_wg_node(g, lhs, 0);
		sappend(*out, " *= 1.0 / ");
		cspv_wg_rhs(g, rhs, rhs_text, ctx->t_float, 1);
	} else {
		cspv_wg_node(g, lhs, 0);
		sfmt_append(*out, " %s ", cspv_tp_op_str(op));
		if (op == CSPV_P_SHL_ASSIGN || op == CSPV_P_SHR_ASSIGN) {
			cspv_wg_shift_amount(g, rhs, lt ? cspv_num_components(lt) : 1);
		} else if ((op == CSPV_P_AND_ASSIGN || op == CSPV_P_OR_ASSIGN || op == CSPV_P_XOR_ASSIGN) &&
		           rhs && lt && rt && lt->kind == CSPV_T_VEC && rt->kind != CSPV_T_VEC) {
			cspv_wg_splat(g, rhs, cspv_elem_type(lt), lt->cols);
		} else {
			cspv_wg_rhs(g, rhs, rhs_text, want, 0);
		}
	}
	if (!inline_form) sappend(*out, ";\n");
}

static void cspv_wg_incdec(cspv_wg* g, cspv_expr* e, bool inline_form)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	bool inc = e->u.un.op == CSPV_P_INC;
	cspv_expr* x = e->u.un.e;
	cspv_type* t = cspv_wg_rtype(g, x);
	cspv_wg_apath p;
	if (cspv_wg_atom_path(g, x, &p)) {
		cspv_wg_atom_check_element(g, &p, e->line);
		if (p.ncomps > 1 || (!p.ncomps && p.atom->cols > 1)) cspv_errorf(ctx, e->line, "++/-- on an atomic vector is not supported in WGSL output");
		if (!inline_form) cspv_wg_indent(g);
		sfmt_append(*out, "%s(&", inc ? "atomicAdd" : "atomicSub");
		cspv_wg_atom_lv(g, &p, p.ncomps ? p.comps[0] : 0);
		sappend(*out, p.atom->scalar->kind == CSPV_T_UINT ? ", 1u)" : ", 1)");
		if (!inline_form) sappend(*out, ";\n");
		return;
	}
	if (cspv_wg_multi_swizzle(g, x)) cspv_errorf(ctx, e->line, "++/-- through a swizzle is not supported in WGSL output");
	if (!inline_form) cspv_wg_indent(g);
	cspv_wg_node(g, x, 0);
	bool int_scalar = t && (t->kind == CSPV_T_INT || t->kind == CSPV_T_UINT);
	if (int_scalar) {
		sappend(*out, inc ? "++" : "--");
	} else if (t) {
		sappend(*out, inc ? " += " : " -= ");
		cspv_type* el = cspv_elem_type(t);
		const char* one = el->kind == CSPV_T_FLOAT ? "1.0" : el->kind == CSPV_T_UINT ? "1u" : "1";
		if (t->kind == CSPV_T_VEC) sfmt_append(*out, "%s(%s)", cspv_wg_type(g, t), one);
		else sappend(*out, one);
	}
	if (!inline_form) sappend(*out, ";\n");
}

// Builtins whose result WGSL lets a call statement discard.
static bool cspv_wg_void_builtin(const char* name)
{
	return !strcmp(name, "imageStore") || !strcmp(name, "barrier") || !strcmp(name, "groupMemoryBarrier") ||
		!strcmp(name, "memoryBarrier") || !strcmp(name, "memoryBarrierShared") || !strcmp(name, "memoryBarrierBuffer") ||
		!strcmp(name, "memoryBarrierImage") || (cspv_wg_is_atomic_call(name) && strcmp(name, "atomicCompSwap"));
}

// Whether an expression statement prints as one simple statement (for-loop update form).
static bool cspv_wg_simple_stmt(cspv_wg* g, cspv_expr* e)
{
	if (e->kind == CSPV_E_BINARY && e->u.bin.op == ',') return false;
	cspv_wg_apath p;
	if (e->kind == CSPV_E_BINARY && cspv_tp_is_assign_op(e->u.bin.op)) {
		if (cspv_wg_multi_swizzle(g, e->u.bin.l)) return false;
		if (cspv_wg_atom_path(g, e->u.bin.l, &p) && (p.ncomps > 1 || (!p.ncomps && p.atom->cols > 1))) return false;
	}
	return true;
}

static void cspv_wg_lower(cspv_wg* g, cspv_expr* e, bool root);

static void cspv_wg_expr_stmt(cspv_wg* g, cspv_expr* e, bool inline_form)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	if (e->kind == CSPV_E_BINARY && e->u.bin.op == ',') {
		// Each side is its own statement, lowered and hoisted in turn: the right side's
		// temporaries must see the left side's writes. Never inline (cspv_wg_simple_stmt).
		cspv_expr* sides[2] = { e->u.bin.l, e->u.bin.r };
		for (int i = 0; i < 2; i++) {
			cspv_wg_lower(g, sides[i], true);
			int base = cspv_wg_hoist_begin(g, sides[i]);
			cspv_wg_expr_stmt(g, sides[i], false);
			cspv_wg_hoist_end(g, base);
		}
		return;
	}
	if (e->kind == CSPV_E_BINARY && cspv_tp_is_assign_op(e->u.bin.op)) {
		cspv_wg_assign(g, e->u.bin.l, e->u.bin.op, e->u.bin.r, NULL, inline_form, e->line);
		return;
	}
	if (e->kind == CSPV_E_UNARY && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) {
		cspv_wg_incdec(g, e, inline_form);
		return;
	}
	if (!inline_form) cspv_wg_indent(g);
	bool plain = e->kind == CSPV_E_CALL && (cspv_wg_resolve(g, e) || cspv_wg_void_builtin(e->u.call.name));
	if (!plain) sappend(*out, "_ = ");
	cspv_wg_expr(g, e, 0);
	if (!inline_form) sappend(*out, ";\n");
}

static void cspv_wg_collect_locals(cspv_stmt* s, CK_DYNA const char*** names)
{
	if (!s) return;
	switch (s->kind) {
	case CSPV_S_BLOCK: for (int i = 0; i < (int)asize(s->u.block); i++) cspv_wg_collect_locals(s->u.block[i], names); break;
	case CSPV_S_DECL: for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) apush(*names, n->u.decl.name); break;
	case CSPV_S_IF: cspv_wg_collect_locals(s->u.if_s.then_s, names); cspv_wg_collect_locals(s->u.if_s.else_s, names); break;
	case CSPV_S_FOR: cspv_wg_collect_locals(s->u.for_s.init, names); cspv_wg_collect_locals(s->u.for_s.body, names); break;
	case CSPV_S_WHILE: case CSPV_S_DO: cspv_wg_collect_locals(s->u.while_s.body, names); break;
	case CSPV_S_SWITCH: {
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			for (int j = 0; j < (int)asize(groups[i].stmts); j++) cspv_wg_collect_locals(groups[i].stmts[j], names);
		}
		break;
	}
	default: break;
	}
}

// discard is statement-only, so it reaches an expression solely through a call.
static bool cspv_wg_stmt_discards(cspv_stmt* s)
{
	if (!s) return false;
	switch (s->kind) {
	case CSPV_S_DISCARD: return true;
	case CSPV_S_BLOCK:
		for (int i = 0; i < (int)asize(s->u.block); i++) {
			if (cspv_wg_stmt_discards(s->u.block[i])) return true;
		}
		return false;
	case CSPV_S_IF: return cspv_wg_stmt_discards(s->u.if_s.then_s) || cspv_wg_stmt_discards(s->u.if_s.else_s);
	case CSPV_S_FOR: return cspv_wg_stmt_discards(s->u.for_s.init) || cspv_wg_stmt_discards(s->u.for_s.body);
	case CSPV_S_WHILE: case CSPV_S_DO: return cspv_wg_stmt_discards(s->u.while_s.body);
	case CSPV_S_SWITCH: {
		cspv_switch_group* groups = s->u.switch_s.groups;
		for (int i = 0; i < (int)asize(groups); i++) {
			for (int j = 0; j < (int)asize(groups[i].stmts); j++) {
				if (cspv_wg_stmt_discards(groups[i].stmts[j])) return true;
			}
		}
		return false;
	}
	default: return false;
	}
}

static bool cspv_wg_module_name(cspv_wg* g, const char* name)
{
	cspv_ctx* ctx = g->ctx;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_FUNC || d->kind == CSPV_D_PROTO) continue;
		if (d->name == name || d->instance_name == name) return true;
		if (d->kind == CSPV_D_BLOCK && !d->instance_name) {
			for (int j = 0; j < d->num_members; j++) {
				if (d->member_names[j] == name) return true;
			}
		}
	}
	return false;
}

typedef struct cspv_wg_fx_scan
{
	cspv_decl* f;
	CK_DYNA const char** locals;
	bool effects;
} cspv_wg_fx_scan;

static bool cspv_wg_func_effects(cspv_wg* g, cspv_decl* f);

// Names match by scope-free comparison, so a local shadowing a module name counts as the
// module name (conservative).
static bool cspv_wg_fx_local(cspv_wg* g, cspv_wg_fx_scan* scan, const char* root)
{
	if (!root || cspv_wg_module_name(g, root)) return false;
	for (int i = 0; i < scan->f->num_params; i++) {
		if (scan->f->params[i].name == root) return true;
	}
	for (int i = 0; i < (int)asize(scan->locals); i++) {
		if (scan->locals[i] == root) return true;
	}
	return false;
}

static void cspv_wg_fx_visit(cspv_wg* g, cspv_expr* e, void* user)
{
	cspv_wg_fx_scan* scan = (cspv_wg_fx_scan*)user;
	if (scan->effects) return;
	if (e->kind == CSPV_E_BINARY && cspv_tp_is_assign_op(e->u.bin.op)) {
		if (!cspv_wg_fx_local(g, scan, cspv_wg_lvalue_root(e->u.bin.l))) scan->effects = true;
	} else if (e->kind == CSPV_E_UNARY && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) {
		if (!cspv_wg_fx_local(g, scan, cspv_wg_lvalue_root(e->u.un.e))) scan->effects = true;
	} else if (e->kind == CSPV_E_CALL) {
		const char* name = e->u.call.name;
		if (e->u.call.array_size == -1 && (cspv_wg_is_atomic_call(name) || !strcmp(name, "imageStore"))) {
			scan->effects = true;
			return;
		}
		cspv_decl* f = cspv_wg_resolve(g, e);
		if (!f) return;
		if (cspv_wg_func_effects(g, f)) scan->effects = true;
		for (int i = 0; i < f->num_params; i++) {
			if (f->params[i].qual && !cspv_wg_fx_local(g, scan, cspv_wg_lvalue_root(e->u.call.args[i]))) scan->effects = true;
		}
	}
}

// Whether calling `f` writes anything outside its own locals and parameters: module
// variables, stage outputs, buffers, shared memory, images, atomics, transitively. A
// discard counts too: select() would run it unconditionally.
static bool cspv_wg_func_effects(cspv_wg* g, cspv_decl* f)
{
	uint64_t key = (uint64_t)(uintptr_t)f;
	int state = map_get(g->func_effects, key);
	if (state) return state == 3;
	map_set(g->func_effects, key, 1);
	cspv_wg_fx_scan scan;
	scan.f = f;
	scan.locals = NULL;
	scan.effects = cspv_wg_stmt_discards(f->body);
	cspv_wg_collect_locals(f->body, &scan.locals);
	cspv_wg_walk_stmt(g, f->body, cspv_wg_fx_visit, &scan);
	afree(scan.locals);
	map_set(g->func_effects, key, scan.effects ? 3 : 2);
	return scan.effects;
}

// Whether evaluating `e` writes anything: assignments, ++/--, out/inout arguments, atomics,
// imageStore, and calls to functions that write outside their locals or discard.
static bool cspv_wg_effects(cspv_wg* g, cspv_expr* e)
{
	if (!e) return false;
	switch (e->kind) {
	case CSPV_E_BINARY:
		if (cspv_tp_is_assign_op(e->u.bin.op)) return true;
		return cspv_wg_effects(g, e->u.bin.l) || cspv_wg_effects(g, e->u.bin.r);
	case CSPV_E_UNARY:
		if (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC) return true;
		return cspv_wg_effects(g, e->u.un.e);
	case CSPV_E_COND:
		return cspv_wg_effects(g, e->u.cond.c) || cspv_wg_effects(g, e->u.cond.a) || cspv_wg_effects(g, e->u.cond.b);
	case CSPV_E_CALL: {
		const char* name = e->u.call.name;
		if (e->u.call.array_size == -1 && (cspv_wg_is_atomic_call(name) || !strcmp(name, "imageStore"))) return true;
		cspv_decl* f = cspv_wg_resolve(g, e);
		if (f && cspv_wg_func_effects(g, f)) return true;
		for (int i = 0; f && i < f->num_params; i++) {
			if (f->params[i].qual) return true;
		}
		for (int i = 0; i < (int)asize(e->u.call.args); i++) {
			if (cspv_wg_effects(g, e->u.call.args[i])) return true;
		}
		return false;
	}
	case CSPV_E_MEMBER: case CSPV_E_LENGTH: return cspv_wg_effects(g, e->u.member.base);
	case CSPV_E_INDEX: return cspv_wg_effects(g, e->u.index.base) || cspv_wg_effects(g, e->u.index.index);
	default: return false;
	}
}

// Whether `e` (below its root) holds anything cspv_wg_lower turns into statements.
static bool cspv_wg_needs_lowering(cspv_wg* g, cspv_expr* e, bool root)
{
	if (!e) return false;
	switch (e->kind) {
	case CSPV_E_BINARY:
		if (!root && (cspv_tp_is_assign_op(e->u.bin.op) || e->u.bin.op == ',')) return true;
		if ((e->u.bin.op == CSPV_P_AND || e->u.bin.op == CSPV_P_OR) && cspv_wg_effects(g, e->u.bin.r)) return true;
		return cspv_wg_needs_lowering(g, e->u.bin.l, false) || cspv_wg_needs_lowering(g, e->u.bin.r, false);
	case CSPV_E_UNARY:
		if (!root && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) return true;
		return cspv_wg_needs_lowering(g, e->u.un.e, false);
	case CSPV_E_COND: {
		cspv_type* t = e->rtype ? e->rtype : cspv_wg_etype(g, e->u.cond.a);
		if (!cspv_wg_is_scalar_or_vec(t) || cspv_wg_effects(g, e->u.cond.a) || cspv_wg_effects(g, e->u.cond.b)) return true;
		return cspv_wg_needs_lowering(g, e->u.cond.c, false);
	}
	case CSPV_E_CALL:
		if (cspv_wg_is_cas(e)) return true;
		for (int i = 0; i < (int)asize(e->u.call.args); i++) {
			if (cspv_wg_needs_lowering(g, e->u.call.args[i], false)) return true;
		}
		return false;
	case CSPV_E_MEMBER: case CSPV_E_LENGTH: return cspv_wg_needs_lowering(g, e->u.member.base, false);
	case CSPV_E_INDEX: return cspv_wg_needs_lowering(g, e->u.index.base, false) || cspv_wg_needs_lowering(g, e->u.index.index, false);
	default: return false;
	}
}

static const char* cspv_wg_capture(cspv_wg* g, cspv_expr* e)
{
	g->saved_out = g->ctx->tp_out;
	g->ctx->tp_out = NULL;
	cspv_wg_node(g, e, 2);
	const char* text = sintern(g->ctx->tp_out ? g->ctx->tp_out : "");
	sfree(g->ctx->tp_out);
	g->ctx->tp_out = g->saved_out;
	g->saved_out = NULL;
	return text;
}

static const char* cspv_wg_temp_name(cspv_wg* g, int t)
{
	char buf[32];
	snprintf(buf, sizeof(buf), "cspv_t%d", t);
	return sintern(buf);
}

static void cspv_wg_lower(cspv_wg* g, cspv_expr* e, bool root);
static void cspv_wg_expr_stmt(cspv_wg* g, cspv_expr* e, bool inline_form);

// `target = e;` as a statement, e lowered and its out-arguments hoisted first.
static void cspv_wg_store_value(cspv_wg* g, const char* target, cspv_expr* e, cspv_type* t)
{
	cspv_wg_lower(g, e, false);
	int base = cspv_wg_hoist_begin(g, e);
	cspv_wg_indent(g);
	sfmt_append(g->ctx->tp_out, "%s = ", target);
	cspv_wg_expr_to(g, e, t, 0);
	sappend(g->ctx->tp_out, ";\n");
	cspv_wg_hoist_end(g, base);
}

// atomicCompSwap is strong; atomicCompareExchangeWeak may fail spuriously, so it retries until
// it exchanges or observes a value other than the comparator. Operands evaluate once.
static void cspv_wg_cas(cspv_wg* g, cspv_expr* e)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	CK_DYNA cspv_expr** args = e->u.call.args;
	cspv_wg_apath p;
	if (!cspv_wg_atom_path(g, args[0], &p)) cspv_errorf(ctx, e->line, "unsupported atomic destination in WGSL output");
	cspv_wg_atom_check_element(g, &p, e->line);
	if (p.ncomps > 1 || (p.ncomps == 0 && p.atom->cols > 1)) {
		cspv_errorf(ctx, e->line, "atomic destinations must be scalars in WGSL output");
	}
	cspv_wg_pin_subscripts(g, args[0]);
	const char* st = cspv_wg_type(g, p.atom->scalar);
	int t = g->temp_counter++;
	for (int i = 1; i < 3; i++) {
		int base = cspv_wg_hoist_begin(g, args[i]);
		cspv_wg_indent(g);
		sfmt_append(*out, "let cspv_%c%d: %s = ", i == 1 ? 'c' : 'v', t, st);
		cspv_wg_expr_to(g, args[i], p.atom->scalar, 0);
		sappend(*out, ";\n");
		cspv_wg_hoist_end(g, base);
	}
	cspv_wg_indent(g);
	sfmt_append(*out, "var cspv_t%d: %s;\n", t, st);
	cspv_wg_indent(g);
	sappend(*out, "loop\n");
	cspv_wg_indent(g);
	sappend(*out, "{\n");
	g->indent++;
	cspv_wg_indent(g);
	sfmt_append(*out, "let cspv_r%d = atomicCompareExchangeWeak(&", t);
	cspv_wg_atom_lv(g, &p, p.ncomps ? p.comps[0] : 0);
	sfmt_append(*out, ", cspv_c%d, cspv_v%d);\n", t, t);
	cspv_wg_indent(g);
	sfmt_append(*out, "cspv_t%d = cspv_r%d.old_value;\n", t, t);
	cspv_wg_indent(g);
	sfmt_append(*out, "if (cspv_r%d.exchanged || cspv_r%d.old_value != cspv_c%d) { break; }\n", t, t, t);
	g->indent--;
	cspv_wg_indent(g);
	sappend(*out, "}\n");
	map_set(g->lowered, (uint64_t)(uintptr_t)e, cspv_wg_temp_name(g, t));
}

// GLSL expressions WGSL can only state as statements, emitted ahead of the statement using
// them, each node then printing as its temporary: assignments and ++/-- used as values, ?:
// on non-scalar/vector values or with side-effecting arms (only the taken arm may run),
// && / || with a side-effecting right side, and atomicCompSwap (a retry loop). `root`: e is
// the statement's own expression.
static void cspv_wg_lower(cspv_wg* g, cspv_expr* e, bool root)
{
	if (!e || !cspv_wg_needs_lowering(g, e, root)) return;
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	uint64_t key = (uint64_t)(uintptr_t)e;
	switch (e->kind) {
	case CSPV_E_BINARY: {
		int op = e->u.bin.op;
		cspv_expr* l = e->u.bin.l;
		cspv_expr* r = e->u.bin.r;
		// A statement-level comma is a statement sequence, lowered side by side as it prints.
		if (op == ',' && root) return;
		if (cspv_tp_is_assign_op(op)) {
			cspv_wg_lower(g, l, false);
			cspv_wg_lower(g, r, false);
			if (root) return;
			int base = cspv_wg_hoist_begin(g, r);
			cspv_wg_assign(g, l, op, r, NULL, false, e->line);
			cspv_wg_hoist_end(g, base);
			map_set(g->lowered, key, cspv_wg_capture(g, l));
			return;
		}
		if (op == ',' && !root) {
			cspv_wg_lower(g, l, true);
			int base = cspv_wg_hoist_begin(g, l);
			cspv_wg_expr_stmt(g, l, false);
			cspv_wg_hoist_end(g, base);
			cspv_wg_lower(g, r, false);
			map_set(g->lowered, key, cspv_wg_capture(g, r));
			return;
		}
		if ((op == CSPV_P_AND || op == CSPV_P_OR) && cspv_wg_effects(g, r)) {
			const char* t = cspv_wg_temp_name(g, g->temp_counter++);
			cspv_wg_lower(g, l, false);
			int base = cspv_wg_hoist_begin(g, l);
			cspv_wg_indent(g);
			sfmt_append(*out, "var %s: bool = ", t);
			cspv_wg_expr(g, l, 0);
			sappend(*out, ";\n");
			cspv_wg_hoist_end(g, base);
			cspv_wg_indent(g);
			sfmt_append(*out, op == CSPV_P_AND ? "if (%s)\n" : "if (!%s)\n", t);
			cspv_wg_indent(g);
			sappend(*out, "{\n");
			g->indent++;
			cspv_wg_store_value(g, t, r, ctx->t_bool);
			g->indent--;
			cspv_wg_indent(g);
			sappend(*out, "}\n");
			map_set(g->lowered, key, t);
			return;
		}
		cspv_wg_lower(g, l, false);
		cspv_wg_lower(g, r, false);
		return;
	}
	case CSPV_E_UNARY: {
		cspv_expr* x = e->u.un.e;
		if (!root && (e->u.un.op == CSPV_P_INC || e->u.un.op == CSPV_P_DEC)) {
			cspv_wg_lower(g, x, false);
			if (e->u.un.postfix) {
				const char* t = cspv_wg_temp_name(g, g->temp_counter++);
				cspv_wg_indent(g);
				sfmt_append(*out, "let %s = ", t);
				cspv_wg_node(g, x, 0);
				sappend(*out, ";\n");
				cspv_wg_incdec(g, e, false);
				map_set(g->lowered, key, t);
			} else {
				cspv_wg_incdec(g, e, false);
				map_set(g->lowered, key, cspv_wg_capture(g, x));
			}
			return;
		}
		cspv_wg_lower(g, x, false);
		return;
	}
	case CSPV_E_COND: {
		cspv_type* t = e->rtype ? e->rtype : cspv_wg_etype(g, e->u.cond.a);
		cspv_wg_lower(g, e->u.cond.c, false);
		if (cspv_wg_is_scalar_or_vec(t) && !cspv_wg_effects(g, e->u.cond.a) && !cspv_wg_effects(g, e->u.cond.b)) return;
		const char* tn = cspv_wg_temp_name(g, g->temp_counter++);
		cspv_wg_indent(g);
		sfmt_append(*out, "var %s: %s;\n", tn, cspv_wg_type(g, t));
		int base = cspv_wg_hoist_begin(g, e->u.cond.c);
		cspv_wg_indent(g);
		sappend(*out, "if (");
		cspv_wg_expr(g, e->u.cond.c, 0);
		sappend(*out, ")\n");
		cspv_wg_hoist_end(g, base);
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_store_value(g, tn, e->u.cond.a, t);
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
		cspv_wg_indent(g);
		sappend(*out, "else\n");
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_store_value(g, tn, e->u.cond.b, t);
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
		map_set(g->lowered, key, tn);
		return;
	}
	case CSPV_E_CALL:
		for (int i = 0; i < (int)asize(e->u.call.args); i++) cspv_wg_lower(g, e->u.call.args[i], false);
		if (cspv_wg_is_cas(e)) cspv_wg_cas(g, e);
		return;
	case CSPV_E_MEMBER: case CSPV_E_LENGTH:
		cspv_wg_lower(g, e->u.member.base, false);
		return;
	case CSPV_E_INDEX:
		cspv_wg_lower(g, e->u.index.base, false);
		cspv_wg_lower(g, e->u.index.index, false);
		return;
	default:
		return;
	}
}

static void cspv_wg_decl(cspv_wg* g, cspv_stmt* s, bool inline_form)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) {
		cspv_type* t = n->u.decl.type;
		cspv_expr* init = n->u.decl.init;
		if (!inline_form) cspv_wg_indent(g);
		if (t->kind == CSPV_T_ARRAY && t->cols < 0 && init && init->kind == CSPV_E_CALL && init->u.call.array_size != -1) {
			int len = init->u.call.array_size ? init->u.call.array_size : (int)asize(init->u.call.args);
			sfmt_append(*out, "var %s: array<%s, %d>", cspv_wg_id(g, n->u.decl.name), cspv_wg_type(g, t->elem), len);
		} else {
			sfmt_append(*out, "var %s: %s", cspv_wg_id(g, n->u.decl.name), cspv_wg_type(g, t));
		}
		if (init) {
			sappend(*out, " = ");
			cspv_wg_expr_to(g, init, t, 0);
		}
		cspv_wg_push_shadow(g, n->u.decl.name, false);
		if (!inline_form) sappend(*out, ";\n");
	}
}

// Statements of a body printed inside an already-open brace pair.
static void cspv_wg_body(cspv_wg* g, cspv_stmt* s)
{
	cspv_wg_scope_begin(g);
	if (s->kind == CSPV_S_BLOCK) {
		for (int i = 0; i < (int)asize(s->u.block); i++) cspv_wg_stmt(g, s->u.block[i]);
	} else {
		cspv_wg_stmt(g, s);
	}
	cspv_wg_scope_end(g);
}

static void cspv_wg_block(cspv_wg* g, cspv_stmt* s)
{
	cspv_wg_indent(g);
	sappend(g->ctx->tp_out, "{\n");
	g->indent++;
	cspv_wg_body(g, s);
	g->indent--;
	cspv_wg_indent(g);
	sappend(g->ctx->tp_out, "}\n");
}

// A condition evaluated ahead of its statement when out-argument temporaries must copy back
// first. Returns the temp's index, or -1 when the condition prints in place.
static int cspv_wg_pre_eval(cspv_wg* g, cspv_expr* e, cspv_type* t)
{
	cspv_wg_lower(g, e, false);
	int base = cspv_wg_hoist_begin(g, e);
	if ((int)asize(g->hoists) == base) return -1;
	int tmp = g->temp_counter++;
	cspv_wg_indent(g);
	sfmt_append(g->ctx->tp_out, "let cspv_t%d = ", tmp);
	cspv_wg_expr_to(g, e, t, 0);
	sappend(g->ctx->tp_out, ";\n");
	cspv_wg_hoist_end(g, base);
	return tmp;
}

static void cspv_wg_if(cspv_wg* g, cspv_stmt* s)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	int tmp = cspv_wg_pre_eval(g, s->u.if_s.cond, g->ctx->t_bool);
	cspv_wg_indent(g);
	if (tmp >= 0) sfmt_append(*out, "if (cspv_t%d)\n", tmp);
	else {
		sappend(*out, "if (");
		cspv_wg_expr(g, s->u.if_s.cond, 0);
		sappend(*out, ")\n");
	}
	cspv_wg_block(g, s->u.if_s.then_s);
	if (s->u.if_s.else_s) {
		cspv_wg_indent(g);
		sappend(*out, "else\n");
		cspv_wg_block(g, s->u.if_s.else_s);
	}
}

static bool cspv_wg_terminates(cspv_stmt* s)
{
	return s->kind == CSPV_S_BREAK || s->kind == CSPV_S_RETURN || s->kind == CSPV_S_CONTINUE || s->kind == CSPV_S_DISCARD;
}

static void cspv_wg_switch(cspv_wg* g, cspv_stmt* s)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	cspv_type* st = cspv_wg_rtype(g, s->u.switch_s.sel);
	bool sel_uint = st && cspv_elem_type(st)->kind == CSPV_T_UINT;
	int tmp = cspv_wg_pre_eval(g, s->u.switch_s.sel, st);
	cspv_wg_indent(g);
	if (tmp >= 0) sfmt_append(*out, "switch (cspv_t%d)\n", tmp);
	else {
		sappend(*out, "switch (");
		cspv_wg_expr(g, s->u.switch_s.sel, 0);
		sappend(*out, ")\n");
	}
	cspv_wg_indent(g);
	sappend(*out, "{\n");
	g->indent++;
	cspv_switch_group* groups = s->u.switch_s.groups;
	int ng = (int)asize(groups);
	bool has_default = false;
	for (int i = 0; i < ng; i++) {
		cspv_switch_group* grp = groups + i;
		cspv_wg_indent(g);
		sappend(*out, "case ");
		bool first = true;
		for (int j = 0; j < (int)asize(grp->labels); j++) {
			if (!first) sappend(*out, ", ");
			first = false;
			if (sel_uint) sfmt_append(*out, "%uu", (uint32_t)grp->labels[j]);
			else sfmt_append(*out, "%d", (int32_t)grp->labels[j]);
		}
		if (grp->is_default) {
			if (!first) sappend(*out, ", ");
			sappend(*out, "default");
			has_default = true;
		}
		sappend(*out, ":\n");
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_scope_begin(g);
		// WGSL clauses never fall through: a GLSL group that does runs on into the next
		// groups' statements up to the first terminator.
		for (int k = i; k < ng; k++) {
			cspv_switch_group* run = groups + k;
			for (int j = 0; j < (int)asize(run->stmts); j++) cspv_wg_stmt(g, run->stmts[j]);
			int n = (int)asize(run->stmts);
			if (n && cspv_wg_terminates(run->stmts[n - 1])) break;
		}
		cspv_wg_scope_end(g);
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
	}
	if (!has_default) {
		cspv_wg_indent(g);
		sappend(*out, "default:\n");
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		cspv_wg_indent(g);
		sappend(*out, "}\n");
	}
	g->indent--;
	cspv_wg_indent(g);
	sappend(*out, "}\n");
}

// Whether a loop condition must be evaluated by statements at the top of each iteration.
static bool cspv_wg_complex_cond(cspv_wg* g, cspv_expr* cond)
{
	return cond && (cspv_wg_effects(g, cond) || cspv_wg_needs_lowering(g, cond, false));
}

// `if (!cond) { break; }` (or `break if !cond;` closing a continuing block), with the
// condition's statements emitted first.
static void cspv_wg_loop_exit(cspv_wg* g, cspv_expr* cond, bool break_if)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	int tmp = cspv_wg_pre_eval(g, cond, g->ctx->t_bool);
	cspv_wg_indent(g);
	sappend(*out, break_if ? "break if !" : "if (!");
	if (tmp >= 0) sfmt_append(*out, "cspv_t%d", tmp);
	else cspv_wg_expr(g, cond, 2);
	sappend(*out, break_if ? ";\n" : ") { break; }\n");
}

static void cspv_wg_for(cspv_wg* g, cspv_stmt* s)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	cspv_stmt* init = s->u.for_s.init;
	cspv_expr* iter = s->u.for_s.iter;
	bool init_inline = !init || (init->kind == CSPV_S_DECL && !init->u.decl.next_decl) ||
		(init->kind == CSPV_S_EXPR && cspv_wg_simple_stmt(g, init->u.expr) &&
		 !(init->u.expr->kind == CSPV_E_BINARY && init->u.expr->u.bin.op == ','));
	bool iter_inline = (!iter || (cspv_wg_simple_stmt(g, iter) && !cspv_wg_needs_lowering(g, iter, true))) &&
		!cspv_wg_complex_cond(g, s->u.for_s.cond);
	if (init && init->kind == CSPV_S_DECL && init->u.decl.init && cspv_wg_needs_lowering(g, init->u.decl.init, false)) init_inline = false;
	if (init && init->kind == CSPV_S_EXPR && cspv_wg_needs_lowering(g, init->u.expr, true)) init_inline = false;
	cspv_wg_scope_begin(g);
	bool wrapped = !init_inline || !iter_inline;
	if (wrapped) {
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		if (init) cspv_wg_stmt(g, init);
	}
	if (iter_inline) {
		cspv_wg_indent(g);
		sappend(*out, "for (");
		if (init && init_inline) {
			if (init->kind == CSPV_S_DECL) cspv_wg_decl(g, init, true);
			else cspv_wg_expr_stmt(g, init->u.expr, true);
		}
		sappend(*out, "; ");
		if (s->u.for_s.cond) cspv_wg_expr(g, s->u.for_s.cond, 0);
		sappend(*out, "; ");
		if (iter) cspv_wg_expr_stmt(g, iter, true);
		sappend(*out, ")\n");
		cspv_wg_block(g, s->u.for_s.body);
	} else {
		cspv_wg_indent(g);
		sappend(*out, "loop\n");
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		if (s->u.for_s.cond) cspv_wg_loop_exit(g, s->u.for_s.cond, false);
		cspv_wg_body(g, s->u.for_s.body);
		if (iter) {
			cspv_wg_indent(g);
			sappend(*out, "continuing\n");
			cspv_wg_indent(g);
			sappend(*out, "{\n");
			g->indent++;
			cspv_wg_lower(g, iter, true);
			int base = cspv_wg_hoist_begin(g, iter);
			cspv_wg_expr_stmt(g, iter, false);
			cspv_wg_hoist_end(g, base);
			g->indent--;
			cspv_wg_indent(g);
			sappend(*out, "}\n");
		}
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
	}
	if (wrapped) {
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
	}
	cspv_wg_scope_end(g);
}

static void cspv_wg_stmt(cspv_wg* g, cspv_stmt* s)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	switch (s->kind) {
	case CSPV_S_BLOCK:
		cspv_wg_block(g, s);
		break;

	case CSPV_S_DECL: {
		for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) cspv_wg_lower(g, n->u.decl.init, false);
		int base = (int)asize(g->hoists);
		for (cspv_stmt* n = s; n; n = n->u.decl.next_decl) cspv_wg_hoist_walk(g, n->u.decl.init);
		cspv_wg_decl(g, s, false);
		cspv_wg_hoist_end(g, base);
		break;
	}

	case CSPV_S_EXPR: {
		cspv_wg_lower(g, s->u.expr, true);
		int base = cspv_wg_hoist_begin(g, s->u.expr);
		cspv_wg_expr_stmt(g, s->u.expr, false);
		cspv_wg_hoist_end(g, base);
		break;
	}

	case CSPV_S_IF:
		cspv_wg_if(g, s);
		break;

	case CSPV_S_FOR:
		cspv_wg_for(g, s);
		break;

	case CSPV_S_WHILE:
		if (cspv_wg_complex_cond(g, s->u.while_s.cond)) {
			cspv_wg_indent(g);
			sappend(*out, "loop\n");
			cspv_wg_indent(g);
			sappend(*out, "{\n");
			g->indent++;
			cspv_wg_loop_exit(g, s->u.while_s.cond, false);
			cspv_wg_body(g, s->u.while_s.body);
			g->indent--;
			cspv_wg_indent(g);
			sappend(*out, "}\n");
			break;
		}
		cspv_wg_indent(g);
		sappend(*out, "while (");
		cspv_wg_expr(g, s->u.while_s.cond, 0);
		sappend(*out, ")\n");
		cspv_wg_block(g, s->u.while_s.body);
		break;

	case CSPV_S_DO:
		cspv_wg_indent(g);
		sappend(*out, "loop\n");
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_body(g, s->u.while_s.body);
		cspv_wg_indent(g);
		sappend(*out, "continuing\n");
		cspv_wg_indent(g);
		sappend(*out, "{\n");
		g->indent++;
		cspv_wg_loop_exit(g, s->u.while_s.cond, true);
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
		g->indent--;
		cspv_wg_indent(g);
		sappend(*out, "}\n");
		break;

	case CSPV_S_SWITCH:
		cspv_wg_switch(g, s);
		break;

	case CSPV_S_RETURN:
		if (s->u.ret) {
			int tmp = cspv_wg_pre_eval(g, s->u.ret, s->u.ret->want ? s->u.ret->want : cspv_wg_rtype(g, s->u.ret));
			cspv_wg_indent(g);
			if (tmp >= 0) {
				sfmt_append(*out, "return cspv_t%d;\n", tmp);
			} else {
				sappend(*out, "return ");
				cspv_wg_expr(g, s->u.ret, 0);
				sappend(*out, ";\n");
			}
		} else {
			cspv_wg_indent(g);
			sappend(*out, "return;\n");
		}
		break;

	case CSPV_S_DISCARD:
		cspv_wg_indent(g);
		sappend(*out, "discard;\n");
		break;

	case CSPV_S_BREAK:
		cspv_wg_indent(g);
		sappend(*out, "break;\n");
		break;

	case CSPV_S_CONTINUE:
		cspv_wg_indent(g);
		sappend(*out, "continue;\n");
		break;
	}
}

// Every path through s returns, the way WGSL's behavior analysis sees it. Loops, switches, and
// discard count as falling through, which only costs a dead return.
static bool cspv_wg_always_returns(cspv_stmt* s)
{
	if (!s) return false;
	switch (s->kind) {
	case CSPV_S_RETURN: return true;
	case CSPV_S_BLOCK:
		for (int i = 0; i < (int)asize(s->u.block); i++) {
			if (cspv_wg_always_returns(s->u.block[i])) return true;
		}
		return false;
	case CSPV_S_IF: return cspv_wg_always_returns(s->u.if_s.then_s) && cspv_wg_always_returns(s->u.if_s.else_s);
	default: return false;
	}
}

static void cspv_wg_func(cspv_wg* g, cspv_decl* d)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	cspv_wg_scope_begin(g);
	sfmt_append(*out, "fn %s(", cspv_wg_func_name(g, d));
	bool* copied = (bool*)cspv_arena_alloc(&ctx->arena, sizeof(bool) * (d->num_params + 1));
	for (int i = 0; i < d->num_params; i++) {
		if (i) sappend(*out, ", ");
		cspv_param* p = d->params + i;
		const char* pn = cspv_wg_id(g, p->name);
		copied[i] = false;
		if (p->type->kind == CSPV_T_SAMPLER2D) {
			sfmt_append(*out, "%s: %s, %s: %s", pn, cspv_wg_texture_type(p->type), cspv_wg_sampler_name(p->name),
				cspv_wg_shadow_dim(p->type->cols) ? "sampler_comparison" : "sampler");
			cspv_wg_push_shadow(g, p->name, false);
		} else if (p->qual) {
			sfmt_append(*out, "%s: ptr<function, %s>", pn, cspv_wg_type(g, p->type));
			cspv_wg_push_shadow(g, p->name, true);
		} else if (cspv_wg_param_written(g, d, p->name)) {
			copied[i] = true;
			sfmt_append(*out, "cspv_p_%s: %s", p->name, cspv_wg_type(g, p->type));
			cspv_wg_push_shadow(g, p->name, false);
		} else {
			sfmt_append(*out, "%s: %s", pn, cspv_wg_type(g, p->type));
			cspv_wg_push_shadow(g, p->name, false);
		}
	}
	spush(*out, ')');
	if (d->type->kind != CSPV_T_VOID) sfmt_append(*out, " -> %s", cspv_wg_type(g, d->type));
	sappend(*out, "\n{\n");
	g->indent = 1;
	for (int i = 0; i < d->num_params; i++) {
		if (!copied[i]) continue;
		sfmt_append(*out, "\tvar %s: %s = cspv_p_%s;\n", cspv_wg_id(g, d->params[i].name), cspv_wg_type(g, d->params[i].type), d->params[i].name);
	}
	cspv_wg_body(g, d->body);
	// WGSL rejects a value-returning function whose end is reachable; GLSL leaves it undefined.
	if (d->type->kind != CSPV_T_VOID && !cspv_wg_always_returns(d->body)) {
		sfmt_append(*out, "\treturn %s();\n", cspv_wg_type(g, d->type));
	}
	g->indent = 0;
	sappend(*out, "}\n");
	cspv_wg_scope_end(g);
}

//--------------------------------------------------------------------------------------------------
// WGSL: module.

static void cspv_wg_helpers(cspv_wg* g)
{
	CK_SDYNA char** out = &g->ctx->tp_out;
	unsigned h = g->helpers;
	for (int n = 1; n <= 4; n++) {
		if (!(h & (CSPV_WGH_MOD << (n - 1)))) continue;
		const char* t = n == 1 ? "f32" : n == 2 ? "vec2f" : n == 3 ? "vec3f" : "vec4f";
		if (n == 1) sappend(*out, "\nfn cspv_mod(x: f32, y: f32) -> f32\n");
		else sfmt_append(*out, "\nfn cspv_mod%d(x: %s, y: %s) -> %s\n", n, t, t, t);
		sappend(*out, "{\n\treturn x - y * floor(x / y);\n}\n");
	}
	for (int n = 2; n <= 4; n++) {
		if (!(h & (CSPV_WGH_DIAG << (n - 2)))) continue;
		sfmt_append(*out, "\nfn cspv_diag%d(s: f32) -> mat%dx%df\n{\n\treturn mat%dx%df(", n, n, n, n, n);
		for (int c = 0; c < n; c++) {
			for (int r = 0; r < n; r++) {
				if (c || r) sappend(*out, ", ");
				sappend(*out, c == r ? "s" : "0.0");
			}
		}
		sappend(*out, ");\n}\n");
	}
	if (h & CSPV_WGH_MAT2_VEC4) sappend(*out, "\nfn cspv_mat2_from_vec4(v: vec4f) -> mat2x2f\n{\n\treturn mat2x2f(v.xy, v.zw);\n}\n");
	for (int from = 2; from <= 4; from++) {
		for (int to = 2; to <= 4; to++) {
			if (!(h & (CSPV_WGH_MATCVT << ((from - 2) * 3 + (to - 2))))) continue;
			sfmt_append(*out, "\nfn cspv_mat%d_from%d(m: mat%dx%df) -> mat%dx%df\n{\n\treturn mat%dx%df(", to, from, from, from, to, to, to, to);
			static const char* swz[3] = { "xy", "xyz", "xyzw" };
			for (int c = 0; c < to; c++) {
				if (c) sappend(*out, ", ");
				if (c < from) {
					if (to < from) sfmt_append(*out, "m[%d].%s", c, swz[to - 2]);
					else if (to == from) sfmt_append(*out, "m[%d]", c);
					else {
						sfmt_append(*out, "vec%df(m[%d]", to, c);
						for (int r = from; r < to; r++) sappend(*out, r == c ? ", 1.0" : ", 0.0");
						spush(*out, ')');
					}
				} else {
					sfmt_append(*out, "vec%df(", to);
					for (int r = 0; r < to; r++) {
						if (r) sappend(*out, ", ");
						sappend(*out, r == c ? "1.0" : "0.0");
					}
					spush(*out, ')');
				}
			}
			sappend(*out, ");\n}\n");
		}
	}
	if (h & (CSPV_WGH_INVERSE << 0)) {
		sappend(*out,
			"\nfn cspv_inverse2(m: mat2x2f) -> mat2x2f\n{\n"
			"\tlet d = 1.0 / determinant(m);\n"
			"\treturn mat2x2f(m[1][1] * d, -m[0][1] * d, -m[1][0] * d, m[0][0] * d);\n}\n");
	}
	if (h & (CSPV_WGH_INVERSE << 1)) {
		sappend(*out,
			"\nfn cspv_inverse3(m: mat3x3f) -> mat3x3f\n{\n"
			"\tlet r0 = cross(m[1], m[2]);\n"
			"\tlet r1 = cross(m[2], m[0]);\n"
			"\tlet r2 = cross(m[0], m[1]);\n"
			"\treturn transpose(mat3x3f(r0, r1, r2)) * (1.0 / dot(r2, m[2]));\n}\n");
	}
	if (h & (CSPV_WGH_INVERSE << 2)) {
		sappend(*out,
			"\nfn cspv_inverse4(m: mat4x4f) -> mat4x4f\n{\n"
			"\tlet a00 = m[0][0]; let a01 = m[0][1]; let a02 = m[0][2]; let a03 = m[0][3];\n"
			"\tlet a10 = m[1][0]; let a11 = m[1][1]; let a12 = m[1][2]; let a13 = m[1][3];\n"
			"\tlet a20 = m[2][0]; let a21 = m[2][1]; let a22 = m[2][2]; let a23 = m[2][3];\n"
			"\tlet a30 = m[3][0]; let a31 = m[3][1]; let a32 = m[3][2]; let a33 = m[3][3];\n"
			"\tlet b00 = a00 * a11 - a01 * a10; let b01 = a00 * a12 - a02 * a10;\n"
			"\tlet b02 = a00 * a13 - a03 * a10; let b03 = a01 * a12 - a02 * a11;\n"
			"\tlet b04 = a01 * a13 - a03 * a11; let b05 = a02 * a13 - a03 * a12;\n"
			"\tlet b06 = a20 * a31 - a21 * a30; let b07 = a20 * a32 - a22 * a30;\n"
			"\tlet b08 = a20 * a33 - a23 * a30; let b09 = a21 * a32 - a22 * a31;\n"
			"\tlet b10 = a21 * a33 - a23 * a31; let b11 = a22 * a33 - a23 * a32;\n"
			"\tlet d = 1.0 / (b00 * b11 - b01 * b10 + b02 * b09 + b03 * b08 - b04 * b07 + b05 * b06);\n"
			"\treturn mat4x4f(\n"
			"\t\t(a11 * b11 - a12 * b10 + a13 * b09) * d, (a02 * b10 - a01 * b11 - a03 * b09) * d,\n"
			"\t\t(a31 * b05 - a32 * b04 + a33 * b03) * d, (a22 * b04 - a21 * b05 - a23 * b03) * d,\n"
			"\t\t(a12 * b08 - a10 * b11 - a13 * b07) * d, (a00 * b11 - a02 * b08 + a03 * b07) * d,\n"
			"\t\t(a32 * b02 - a30 * b05 - a33 * b01) * d, (a20 * b05 - a22 * b02 + a23 * b01) * d,\n"
			"\t\t(a10 * b10 - a11 * b08 + a13 * b06) * d, (a01 * b08 - a00 * b10 - a03 * b06) * d,\n"
			"\t\t(a30 * b04 - a31 * b02 + a33 * b00) * d, (a21 * b02 - a20 * b04 - a23 * b00) * d,\n"
			"\t\t(a11 * b07 - a10 * b09 - a12 * b06) * d, (a00 * b09 - a01 * b07 + a02 * b06) * d,\n"
			"\t\t(a31 * b01 - a30 * b03 - a32 * b00) * d, (a20 * b03 - a21 * b01 + a22 * b00) * d);\n}\n");
	}
}

static void cspv_wg_sort_by_binding(cspv_decl** list)
{
	for (int i = 1; i < (int)asize(list); i++) {
		cspv_decl* d = list[i];
		int j = i - 1;
		while (j >= 0 && list[j]->binding > d->binding) { list[j + 1] = list[j]; j--; }
		list[j + 1] = d;
	}
}

static void cspv_wg_reflect(cspv_wg* g, const char* name, int set, int slot, int binding, CSPV_WgslBindingKind kind)
{
	CSPV_WgslBinding b;
	memset(&b, 0, sizeof(b));
	b.name = name;
	b.set = set;
	b.slot = slot;
	b.binding = binding;
	b.kind = kind;
	apush(g->ctx->reflection.wgsl_bindings, b);
}

static CSPV_WgslTextureDim cspv_wg_dim(int sdim)
{
	switch (sdim) {
	case CSPV_SDIM_CUBE: case CSPV_SDIM_CUBE_SHADOW: return CSPV_WGSL_DIM_CUBE;
	case CSPV_SDIM_3D: return CSPV_WGSL_DIM_3D;
	case CSPV_SDIM_2D_ARRAY: case CSPV_SDIM_2D_ARRAY_SHADOW: return CSPV_WGSL_DIM_2D_ARRAY;
	default: return CSPV_WGSL_DIM_2D;
	}
}

// Resource groups: textures/samplers, storage textures, storage buffers, split load sides.
static void cspv_wg_resources(cspv_wg* g)
{
	cspv_ctx* ctx = g->ctx;
	CK_SDYNA char** out = &ctx->tp_out;
	for (int set = 0; set < 4; set++) {
		CK_DYNA cspv_decl** samp = NULL;
		CK_DYNA cspv_decl** imgs = NULL;
		CK_DYNA cspv_decl** bufs = NULL;
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->set != set) continue;
			if (d->kind == CSPV_D_OPAQUE && d->type->kind == CSPV_T_SAMPLER2D) apush(samp, d);
			else if (d->kind == CSPV_D_OPAQUE) apush(imgs, d);
			else if (d->kind == CSPV_D_BLOCK && d->is_buffer) apush(bufs, d);
		}
		cspv_wg_sort_by_binding(samp);
		cspv_wg_sort_by_binding(imgs);
		cspv_wg_sort_by_binding(bufs);
		int n = (int)asize(samp);
		int m = (int)asize(imgs);
		int p = (int)asize(bufs);
		if (n + m + p) spush(*out, '\n');
		for (int i = 0; i < n; i++) {
			cspv_decl* d = samp[i];
			bool shadow = cspv_wg_shadow_dim(d->type->cols);
			sfmt_append(*out, "@group(%d) @binding(%d) var %s: %s;\n", set, 2 * i, cspv_wg_id(g, d->name), cspv_wg_texture_type(d->type));
			sfmt_append(*out, "@group(%d) @binding(%d) var %s: %s;\n", set, 2 * i + 1, cspv_wg_sampler_name(d->name), shadow ? "sampler_comparison" : "sampler");
			cspv_wg_reflect(g, d->name, set, d->binding, 2 * i, CSPV_WGSL_SAMPLED_TEXTURE);
			CSPV_WgslBinding* b = &alast(ctx->reflection.wgsl_bindings);
			b->dim = cspv_wg_dim(d->type->cols);
			b->sample_type = shadow ? CSPV_WGSL_SAMPLE_DEPTH : (d->type->elem && d->type->elem->kind == CSPV_T_UINT) ? CSPV_WGSL_SAMPLE_UINT : CSPV_WGSL_SAMPLE_FLOAT;
			cspv_wg_reflect(g, d->name, set, d->binding, 2 * i + 1, CSPV_WGSL_SAMPLER);
			alast(ctx->reflection.wgsl_bindings).comparison = shadow;
		}
		for (int j = 0; j < m; j++) {
			cspv_decl* d = imgs[j];
			cspv_wg_image* im = cspv_wg_find_image(g, d->name);
			im->binding = 2 * n + j;
			bool dim3 = d->type->rows == CSPV_IDIM_3D;
			sfmt_append(*out, "@group(%d) @binding(%d) var %s: texture_storage_%s<%s, %s>;\n", set, im->binding,
				cspv_wg_id(g, d->name), dim3 ? "3d" : "2d", cspv_wg_format(d->type->cols), im->access);
			cspv_wg_reflect(g, d->name, set, d->binding, im->binding, CSPV_WGSL_STORAGE_TEXTURE);
			CSPV_WgslBinding* b = &alast(ctx->reflection.wgsl_bindings);
			b->dim = dim3 ? CSPV_WGSL_DIM_3D : CSPV_WGSL_DIM_2D;
			b->access = !strcmp(im->access, "read") ? CSPV_WGSL_ACCESS_READ : !strcmp(im->access, "write") ? CSPV_WGSL_ACCESS_WRITE : CSPV_WGSL_ACCESS_READ_WRITE;
			b->image_format = d->type->cols;
			b->format = cspv_wg_format(d->type->cols);
		}
		for (int k = 0; k < p; k++) {
			cspv_decl* d = bufs[k];
			// Graphics stages get read-only storage unless the shader writes it (WebGPU has no
			// writable storage in vertex shaders at all).
			bool written = cspv_wg_is_written(g, d);
			bool read_only = d->readonly || (ctx->stage != CSPV_STAGE_COMPUTE && !written);
			if (ctx->stage == CSPV_STAGE_VERTEX && written) {
				cspv_errorf(ctx, d->line, "vertex shaders cannot write storage buffers in WGSL output (WebGPU), '%s'", d->name);
			}
			cspv_wg_atom** atom_of = (cspv_wg_atom**)cspv_arena_alloc(&ctx->arena, sizeof(cspv_wg_atom*) * (d->num_members + 1));
			for (int j = 0; j < d->num_members; j++) {
				atom_of[j] = cspv_wg_find_atom(g, d, j);
				if (atom_of[j] && read_only) cspv_errorf(ctx, d->line, "atomics on readonly buffer '%s' are not supported in WGSL output", d->name);
			}
			sfmt_append(*out, "struct cspv_SB_%s\n{\n", d->name);
			cspv_wg_struct_body(g, d->num_members, d->member_types, d->member_names, false, atom_of, d->line);
			sappend(*out, "}\n");
			if (d->instance_name) {
				sfmt_append(*out, "@group(%d) @binding(%d) var<storage, %s> %s: cspv_SB_%s;\n", set, 2 * n + m + k,
					read_only ? "read" : "read_write", cspv_wg_id(g, d->instance_name), d->name);
			} else {
				sfmt_append(*out, "@group(%d) @binding(%d) var<storage, %s> cspv_sb_%s: cspv_SB_%s;\n", set, 2 * n + m + k,
					read_only ? "read" : "read_write", d->name, d->name);
			}
			cspv_wg_reflect(g, d->name, set, d->binding, 2 * n + m + k, CSPV_WGSL_STORAGE_BUFFER);
			alast(ctx->reflection.wgsl_bindings).access = read_only ? CSPV_WGSL_ACCESS_READ : CSPV_WGSL_ACCESS_READ_WRITE;
		}
		// Split load sides, after everything else in the group, in order of first load.
		int next = 2 * n + m + p;
		for (int order = 0; order < g->load_counter; order++) {
			for (int j = 0; j < m; j++) {
				cspv_wg_image* im = cspv_wg_find_image(g, imgs[j]->name);
				if (!im->split || im->load_order != order) continue;
				im->load_binding = next++;
				bool u = cspv_wg_format_uint(imgs[j]->type->cols);
				bool dim3 = imgs[j]->type->rows == CSPV_IDIM_3D;
				sfmt_append(*out, "@group(%d) @binding(%d) var cspv_ld_%s: texture_%s<%s>;\n", set, im->load_binding, imgs[j]->name,
					dim3 ? "3d" : "2d", u ? "u32" : "f32");
				cspv_wg_reflect(g, imgs[j]->name, set, imgs[j]->binding, im->load_binding, CSPV_WGSL_SPLIT_LOAD_TEXTURE);
				CSPV_WgslBinding* b = &alast(ctx->reflection.wgsl_bindings);
				b->dim = dim3 ? CSPV_WGSL_DIM_3D : CSPV_WGSL_DIM_2D;
				b->sample_type = u ? CSPV_WGSL_SAMPLE_UINT : CSPV_WGSL_SAMPLE_FLOAT;
				b->image_format = imgs[j]->type->cols;
				b->format = cspv_wg_format(imgs[j]->type->cols);
				CSPV_WgslSplit sp;
				sp.name = imgs[j]->name;
				sp.set = set;
				sp.store_binding = im->binding;
				sp.load_binding = im->load_binding;
				apush(ctx->reflection.wgsl_splits, sp);
			}
		}
		afree(samp);
		afree(imgs);
		afree(bufs);
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || d->is_buffer) continue;
		sfmt_append(*out, "\nstruct cspv_UB_%s\n{\n", d->name);
		cspv_wg_struct_body(g, d->num_members, d->member_types, d->member_names, true, NULL, d->line);
		sappend(*out, "}\n");
		if (d->instance_name) {
			sfmt_append(*out, "@group(%d) @binding(%d) var<uniform> %s: cspv_UB_%s;\n", d->set, d->binding, cspv_wg_id(g, d->instance_name), d->name);
		} else {
			sfmt_append(*out, "@group(%d) @binding(%d) var<uniform> cspv_ub_%s: cspv_UB_%s;\n", d->set, d->binding, d->name, d->name);
		}
		cspv_wg_reflect(g, d->name, d->set, d->binding, d->binding, CSPV_WGSL_UNIFORM_BUFFER);
	}
}

static bool cspv_wg_used(cspv_wg* g, const char* name)
{
	return map_has(g->used, (uint64_t)(uintptr_t)sintern(name));
}

// Structs reachable from buffer blocks print with std430 padding.
static void cspv_wg_mark_buffer_struct(CK_DYNA cspv_type*** list, cspv_type* t)
{
	while (t->kind == CSPV_T_ARRAY) t = t->elem;
	if (t->kind != CSPV_T_STRUCT) return;
	for (int i = 0; i < (int)asize(*list); i++) {
		if ((*list)[i] == t) return;
	}
	apush(*list, t);
	for (int i = 0; i < (int)asize(t->field_types); i++) cspv_wg_mark_buffer_struct(list, t->field_types[i]);
}

static void cspv_emit_wgsl(cspv_ctx* ctx)
{
	cspv_wg* g = (cspv_wg*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_wg));
	memset(g, 0, sizeof(*g));
	g->ctx = ctx;
	ctx->wg = g;
	cspv_wg_init_reserved(g);
	CK_SDYNA char** out = &ctx->tp_out;
	CSPV_Stage stage = ctx->stage;

	// ---- Validation and analysis. ----
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_INOUT && !cspv_wg_is_scalar_or_vec(d->type)) {
			cspv_errorf(ctx, d->line, "stage inputs/outputs must be scalars or vectors in WGSL output ('%s')", d->name);
		}
		if (d->kind == CSPV_D_INOUT && cspv_elem_type(d->type)->kind == CSPV_T_BOOL) {
			cspv_errorf(ctx, d->line, "bool stage inputs/outputs are not supported in WGSL output ('%s')", d->name);
		}
		if (d->kind == CSPV_D_FUNC) {
			for (int p = 0; p < d->num_params; p++) {
				if (d->params[p].type->kind == CSPV_T_IMAGE2D) cspv_errorf(ctx, d->line, "%s function parameters are not supported in WGSL output", cspv_type_name(d->params[p].type));
			}
		}
		if (d->kind == CSPV_D_OPAQUE && d->type->kind == CSPV_T_IMAGE2D) {
			cspv_wg_image im;
			memset(&im, 0, sizeof(im));
			im.decl = d;
			im.load_order = -1;
			apush(g->images, im);
		}
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_FUNC) cspv_wg_walk_stmt(g, d->body, cspv_wg_analyze_visit, NULL);
		else if (d->kind == CSPV_D_GLOBAL && d->init) cspv_wg_walk_expr(g, d->init, cspv_wg_analyze_visit, NULL);
	}
	for (int i = 0; i < (int)asize(g->images); i++) {
		cspv_wg_image* im = g->images + i;
		int format = im->decl->type->cols;
		if (im->decl->readonly) im->access = "read";
		else if (im->decl->writeonly) im->access = "write";
		else if (im->loaded && im->stored) {
			if (format == 3 || format == 33) im->access = "read_write";
			else { im->access = "write"; im->split = true; }
		} else if (im->loaded) im->access = "read";
		else im->access = "write";
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || d->instance_name) continue;
		for (int j = 0; j < d->num_members; j++) {
			char buf[256];
			snprintf(buf, sizeof(buf), "cspv_%s_%s.%s", d->is_buffer ? "sb" : "ub", d->name, cspv_wg_id(g, d->member_names[j]));
			apush(g->rename_from, d->member_names[j]);
			apush(g->rename_to, sintern(buf));
		}
	}

	// ---- Module-scope declarations. ----
	*out = NULL;
	sappend(*out, "// Generated by cute_spirv.h (WGSL transpiler backend).\n");
	if (stage == CSPV_STAGE_FRAGMENT) sappend(*out, "diagnostic(off, derivative_uniformity);\n");

	CK_DYNA cspv_type** buffer_structs = NULL;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_BLOCK || !d->is_buffer) continue;
		for (int j = 0; j < d->num_members; j++) cspv_wg_mark_buffer_struct(&buffer_structs, d->member_types[j]);
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_STRUCT) continue;
		bool laid = false;
		for (int j = 0; j < (int)asize(buffer_structs); j++) {
			if (buffer_structs[j] == d->type) laid = true;
		}
		sfmt_append(*out, "\nstruct %s\n{\n", cspv_wg_id(g, d->name));
		if (laid) {
			cspv_wg_struct_body(g, (int)asize(d->type->field_types), d->type->field_types, d->type->field_names, false, NULL, d->line);
		} else {
			for (int j = 0; j < (int)asize(d->type->field_types); j++) {
				sfmt_append(*out, "\t%s: %s,\n", cspv_wg_id(g, d->type->field_names[j]), cspv_wg_type(g, d->type->field_types[j]));
			}
		}
		sappend(*out, "}\n");
	}
	afree(buffer_structs);

	cspv_wg_resources(g);

	bool any_private = false;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_SHARED) {
			if (!any_private) spush(*out, '\n');
			any_private = true;
			cspv_wg_atom* a = cspv_wg_find_atom(g, d, -1);
			sfmt_append(*out, "var<workgroup> %s: ", cspv_wg_id(g, d->name));
			if (a) {
				const char* at = a->scalar->kind == CSPV_T_INT ? "atomic<i32>" : "atomic<u32>";
				if (d->type->kind == CSPV_T_ARRAY) sfmt_append(*out, "array<%s, %d>;\n", at, d->type->cols * a->cols);
				else if (a->cols > 1) sfmt_append(*out, "array<%s, %d>;\n", at, a->cols);
				else sfmt_append(*out, "%s;\n", at);
			} else {
				sfmt_append(*out, "%s;\n", cspv_wg_type(g, d->type));
			}
		}
	}
	spush(*out, '\n');
	if (stage == CSPV_STAGE_VERTEX) {
		sappend(*out, "var<private> gl_Position: vec4f;\n");
		if (cspv_wg_used(g, "gl_VertexIndex")) sappend(*out, "var<private> gl_VertexIndex: i32;\n");
		if (cspv_wg_used(g, "gl_InstanceIndex")) sappend(*out, "var<private> gl_InstanceIndex: i32;\n");
	} else if (stage == CSPV_STAGE_FRAGMENT) {
		if (cspv_wg_used(g, "gl_FragCoord")) sappend(*out, "var<private> gl_FragCoord: vec4f;\n");
		if (ctx->frag_depth_var) sappend(*out, "var<private> gl_FragDepth: f32;\n");
	} else {
		if (cspv_wg_used(g, "gl_GlobalInvocationID")) sappend(*out, "var<private> gl_GlobalInvocationID: vec3u;\n");
		if (cspv_wg_used(g, "gl_LocalInvocationID")) sappend(*out, "var<private> gl_LocalInvocationID: vec3u;\n");
		if (cspv_wg_used(g, "gl_WorkGroupID")) sappend(*out, "var<private> gl_WorkGroupID: vec3u;\n");
		if (cspv_wg_used(g, "gl_NumWorkGroups")) sappend(*out, "var<private> gl_NumWorkGroups: vec3u;\n");
		if (cspv_wg_used(g, "gl_LocalInvocationIndex")) sappend(*out, "var<private> gl_LocalInvocationIndex: u32;\n");
	}
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_INOUT || (d->kind == CSPV_D_GLOBAL && !d->is_const)) {
			sfmt_append(*out, "var<private> %s: %s;\n", cspv_wg_id(g, d->name), cspv_wg_type(g, d->type));
		} else if (d->kind == CSPV_D_GLOBAL) {
			sfmt_append(*out, "const %s: %s", cspv_wg_id(g, d->name), cspv_wg_type(g, d->type));
			if (d->init) {
				sappend(*out, " = ");
				cspv_wg_expr_to(g, d->init, d->type, 0);
			}
			sappend(*out, ";\n");
		}
	}

	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_FUNC) continue;
		spush(*out, '\n');
		cspv_wg_func(g, d);
	}

	// ---- Entry point: bridge stage IO and builtins into the private globals. ----
	bool has_in = false, has_out = false;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind != CSPV_D_INOUT) continue;
		if (d->is_input) has_in = true;
		else has_out = true;
	}
	bool frag_depth = stage == CSPV_STAGE_FRAGMENT && ctx->frag_depth_var;
	if (frag_depth) has_out = true;
	if (stage == CSPV_STAGE_VERTEX) {
		if (has_in) {
			sappend(*out, "\nstruct cspv_vs_in\n{\n");
			for (int i = 0; i < (int)asize(ctx->decls); i++) {
				cspv_decl* d = ctx->decls + i;
				if (d->kind == CSPV_D_INOUT && d->is_input) sfmt_append(*out, "\t@location(%d) %s: %s,\n", d->location, cspv_wg_id(g, d->name), cspv_wg_type(g, d->type));
			}
			sappend(*out, "}\n");
		}
		sappend(*out, "\nstruct cspv_vs_out\n{\n\t@builtin(position) cspv_position: vec4f,\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && !d->is_input) {
				sfmt_append(*out, "\t@location(%d)%s %s: %s,\n", d->location, d->flat ? " @interpolate(flat)" : "", cspv_wg_id(g, d->name), cspv_wg_type(g, d->type));
			}
		}
		sappend(*out, "}\n\n@vertex\nfn main(");
		bool first = true;
		if (has_in) { sappend(*out, "cspv_in: cspv_vs_in"); first = false; }
		if (cspv_wg_used(g, "gl_VertexIndex")) { sfmt_append(*out, "%s@builtin(vertex_index) cspv_vid: u32", first ? "" : ", "); first = false; }
		if (cspv_wg_used(g, "gl_InstanceIndex")) { sfmt_append(*out, "%s@builtin(instance_index) cspv_iid: u32", first ? "" : ", "); first = false; }
		sappend(*out, ") -> cspv_vs_out\n{\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && d->is_input) sfmt_append(*out, "\t%s = cspv_in.%s;\n", cspv_wg_id(g, d->name), cspv_wg_id(g, d->name));
		}
		if (cspv_wg_used(g, "gl_VertexIndex")) sappend(*out, "\tgl_VertexIndex = i32(cspv_vid);\n");
		if (cspv_wg_used(g, "gl_InstanceIndex")) sappend(*out, "\tgl_InstanceIndex = i32(cspv_iid);\n");
	} else if (stage == CSPV_STAGE_FRAGMENT) {
		sappend(*out, "\nstruct cspv_fs_in\n{\n\t@builtin(position) cspv_frag_coord: vec4f,\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && d->is_input) {
				sfmt_append(*out, "\t@location(%d)%s %s: %s,\n", d->location, d->flat ? " @interpolate(flat)" : "", cspv_wg_id(g, d->name), cspv_wg_type(g, d->type));
			}
		}
		sappend(*out, "}\n");
		if (has_out) {
			sappend(*out, "\nstruct cspv_fs_out\n{\n");
			if (frag_depth) sappend(*out, "\t@builtin(frag_depth) cspv_frag_depth: f32,\n");
			for (int i = 0; i < (int)asize(ctx->decls); i++) {
				cspv_decl* d = ctx->decls + i;
				if (d->kind == CSPV_D_INOUT && !d->is_input) sfmt_append(*out, "\t@location(%d) %s: %s,\n", d->location, cspv_wg_id(g, d->name), cspv_wg_type(g, d->type));
			}
			sappend(*out, "}\n");
		}
		sfmt_append(*out, "\n@fragment\nfn main(cspv_in: cspv_fs_in)%s\n{\n", has_out ? " -> cspv_fs_out" : "");
		if (cspv_wg_used(g, "gl_FragCoord")) sappend(*out, "\tgl_FragCoord = cspv_in.cspv_frag_coord;\n");
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && d->is_input) sfmt_append(*out, "\t%s = cspv_in.%s;\n", cspv_wg_id(g, d->name), cspv_wg_id(g, d->name));
		}
	} else {
		static const struct { const char* glsl; const char* wgsl; const char* type; } cs[] = {
			{ "gl_GlobalInvocationID", "global_invocation_id", "vec3u" },
			{ "gl_LocalInvocationID", "local_invocation_id", "vec3u" },
			{ "gl_WorkGroupID", "workgroup_id", "vec3u" },
			{ "gl_NumWorkGroups", "num_workgroups", "vec3u" },
			{ "gl_LocalInvocationIndex", "local_invocation_index", "u32" },
		};
		sfmt_append(*out, "\n@compute @workgroup_size(%d, %d, %d)\nfn main(",
			ctx->local_size[0], ctx->local_size[1] ? ctx->local_size[1] : 1, ctx->local_size[2] ? ctx->local_size[2] : 1);
		bool first = true;
		for (int i = 0; i < 5; i++) {
			if (!cspv_wg_used(g, cs[i].glsl)) continue;
			sfmt_append(*out, "%s@builtin(%s) cspv_%s: %s", first ? "" : ", ", cs[i].wgsl, cs[i].wgsl, cs[i].type);
			first = false;
		}
		sappend(*out, ")\n{\n");
		for (int i = 0; i < 5; i++) {
			if (cspv_wg_used(g, cs[i].glsl)) sfmt_append(*out, "\t%s = cspv_%s;\n", cs[i].glsl, cs[i].wgsl);
		}
	}
	g->indent = 1;
	for (int i = 0; i < (int)asize(ctx->decls); i++) {
		cspv_decl* d = ctx->decls + i;
		if (d->kind == CSPV_D_GLOBAL && !d->is_const && d->init) {
			sfmt_append(*out, "\t%s = ", cspv_wg_id(g, d->name));
			cspv_wg_expr_to(g, d->init, d->type, 0);
			sappend(*out, ";\n");
		}
	}
	g->indent = 0;
	sappend(*out, "\tcspv_main_();\n");
	if (stage == CSPV_STAGE_VERTEX) {
		sappend(*out, "\tvar cspv_out: cspv_vs_out;\n\tcspv_out.cspv_position = gl_Position;\n");
	} else if (stage == CSPV_STAGE_FRAGMENT && has_out) {
		sappend(*out, "\tvar cspv_out: cspv_fs_out;\n");
		if (frag_depth) sappend(*out, "\tcspv_out.cspv_frag_depth = gl_FragDepth;\n");
	}
	if (stage != CSPV_STAGE_COMPUTE && has_out) {
		for (int i = 0; i < (int)asize(ctx->decls); i++) {
			cspv_decl* d = ctx->decls + i;
			if (d->kind == CSPV_D_INOUT && !d->is_input) sfmt_append(*out, "\tcspv_out.%s = %s;\n", cspv_wg_id(g, d->name), cspv_wg_id(g, d->name));
		}
	}
	if (stage == CSPV_STAGE_VERTEX || (stage == CSPV_STAGE_FRAGMENT && has_out)) sappend(*out, "\treturn cspv_out;\n");
	sappend(*out, "}\n");

	cspv_wg_helpers(g);
	cspv_wg_free(ctx);
}

//--------------------------------------------------------------------------------------------------
// Context setup.

static cspv_type* cspv_make_type(cspv_ctx* ctx, cspv_type_kind kind, cspv_type* elem, int cols, int rows)
{
	cspv_type* t = (cspv_type*)cspv_arena_alloc(&ctx->arena, sizeof(cspv_type));
	memset(t, 0, sizeof(*t));
	t->kind = kind;
	t->elem = elem;
	t->cols = cols;
	t->rows = rows;
	return t;
}

static void cspv_register_type(cspv_ctx* ctx, const char* name, cspv_type* type)
{
	map_set(ctx->type_names, (uint64_t)(uintptr_t)sintern(name), type);
}

static void cspv_init_types(cspv_ctx* ctx)
{
	ctx->t_void = cspv_make_type(ctx, CSPV_T_VOID, NULL, 0, 0);
	ctx->t_bool = cspv_make_type(ctx, CSPV_T_BOOL, NULL, 0, 0);
	ctx->t_int = cspv_make_type(ctx, CSPV_T_INT, NULL, 0, 0);
	ctx->t_uint = cspv_make_type(ctx, CSPV_T_UINT, NULL, 0, 0);
	ctx->t_float = cspv_make_type(ctx, CSPV_T_FLOAT, NULL, 0, 0);
	for (int i = 0; i < 3; i++) {
		ctx->t_vec[i] = cspv_make_type(ctx, CSPV_T_VEC, ctx->t_float, i + 2, 0);
		ctx->t_ivec[i] = cspv_make_type(ctx, CSPV_T_VEC, ctx->t_int, i + 2, 0);
		ctx->t_uvec[i] = cspv_make_type(ctx, CSPV_T_VEC, ctx->t_uint, i + 2, 0);
		ctx->t_bvec[i] = cspv_make_type(ctx, CSPV_T_VEC, ctx->t_bool, i + 2, 0);
		ctx->t_mat[i] = cspv_make_type(ctx, CSPV_T_MAT, ctx->t_float, i + 2, i + 2);
	}
	ctx->t_sampler2d = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_2D, 0);
	ctx->t_usampler2d = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_uint, CSPV_SDIM_2D, 0);
	ctx->t_samplercube = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_CUBE, 0);
	ctx->t_sampler3d = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_3D, 0);
	ctx->t_sampler2darray = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_2D_ARRAY, 0);
	ctx->t_sampler2dshadow = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_2D_SHADOW, 0);
	ctx->t_samplercubeshadow = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_CUBE_SHADOW, 0);
	ctx->t_sampler2darrayshadow = cspv_make_type(ctx, CSPV_T_SAMPLER2D, ctx->t_float, CSPV_SDIM_2D_ARRAY_SHADOW, 0);

	cspv_register_type(ctx, "bool", ctx->t_bool);
	cspv_register_type(ctx, "int", ctx->t_int);
	cspv_register_type(ctx, "uint", ctx->t_uint);
	cspv_register_type(ctx, "float", ctx->t_float);
	cspv_register_type(ctx, "vec2", ctx->t_vec[0]);
	cspv_register_type(ctx, "vec3", ctx->t_vec[1]);
	cspv_register_type(ctx, "vec4", ctx->t_vec[2]);
	cspv_register_type(ctx, "ivec2", ctx->t_ivec[0]);
	cspv_register_type(ctx, "ivec3", ctx->t_ivec[1]);
	cspv_register_type(ctx, "ivec4", ctx->t_ivec[2]);
	cspv_register_type(ctx, "uvec2", ctx->t_uvec[0]);
	cspv_register_type(ctx, "uvec3", ctx->t_uvec[1]);
	cspv_register_type(ctx, "uvec4", ctx->t_uvec[2]);
	cspv_register_type(ctx, "bvec2", ctx->t_bvec[0]);
	cspv_register_type(ctx, "bvec3", ctx->t_bvec[1]);
	cspv_register_type(ctx, "bvec4", ctx->t_bvec[2]);
	cspv_register_type(ctx, "sampler2D", ctx->t_sampler2d);
	cspv_register_type(ctx, "usampler2D", ctx->t_usampler2d);
	cspv_register_type(ctx, "samplerCube", ctx->t_samplercube);
	cspv_register_type(ctx, "sampler3D", ctx->t_sampler3d);
	cspv_register_type(ctx, "sampler2DArray", ctx->t_sampler2darray);
	cspv_register_type(ctx, "sampler2DShadow", ctx->t_sampler2dshadow);
	cspv_register_type(ctx, "samplerCubeShadow", ctx->t_samplercubeshadow);
	cspv_register_type(ctx, "sampler2DArrayShadow", ctx->t_sampler2darrayshadow);
	cspv_register_type(ctx, "mat2", ctx->t_mat[0]);
	cspv_register_type(ctx, "mat3", ctx->t_mat[1]);
	cspv_register_type(ctx, "mat4", ctx->t_mat[2]);
	// Formatless placeholders; resolved to a per-format canonical type at the
	// uniform declaration (which carries the layout format qualifier). The u and i
	// spellings, elem uint and int, insist on a format of their kind.
	cspv_register_type(ctx, "image2D", cspv_make_type(ctx, CSPV_T_IMAGE2D, NULL, -1, CSPV_IDIM_2D));
	cspv_register_type(ctx, "image3D", cspv_make_type(ctx, CSPV_T_IMAGE2D, NULL, -1, CSPV_IDIM_3D));
	cspv_register_type(ctx, "uimage2D", cspv_make_type(ctx, CSPV_T_IMAGE2D, ctx->t_uint, -1, CSPV_IDIM_2D));
	cspv_register_type(ctx, "iimage2D", cspv_make_type(ctx, CSPV_T_IMAGE2D, ctx->t_int, -1, CSPV_IDIM_2D));
}

static void cspv_add_builtin_input(cspv_ctx* ctx, const char* name, cspv_type* type, int builtin)
{
	uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, CSpvStorageInput);
	uint32_t var = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStorageInput);
	cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationBuiltIn, (uint32_t)builtin);
	cspv_name_id(ctx, var, name);
	cspv_add_symbol(ctx, sintern(name), CSPV_SYM_VAR, type, var, CSpvStorageInput, 0);
	apush(ctx->interface_ids, var);
}

// Compute-stage builtin inputs, created eagerly (unused ones are harmless).
static void cspv_init_compute_builtins(cspv_ctx* ctx)
{
	static const struct { const char* name; int builtin; bool is_index; } builtins[] = {
		{ "gl_GlobalInvocationID", 28, false },
		{ "gl_LocalInvocationID", 27, false },
		{ "gl_WorkGroupID", 26, false },
		{ "gl_NumWorkGroups", 24, false },
		{ "gl_LocalInvocationIndex", 29, true },
	};
	for (int i = 0; i < (int)(sizeof(builtins) / sizeof(builtins[0])); i++) {
		cspv_type* type = builtins[i].is_index ? ctx->t_uint : ctx->t_uvec[1];
		uint32_t ptr_tid = cspv_ptr_type_id(ctx, type, CSpvStorageInput);
		uint32_t var = cspv_new_id(ctx);
		cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_tid, var, CSpvStorageInput);
		cspv_emit3(&ctx->decos, CSpvOpDecorate, var, CSpvDecorationBuiltIn, (uint32_t)builtins[i].builtin);
		cspv_name_id(ctx, var, builtins[i].name);
		cspv_add_symbol(ctx, sintern(builtins[i].name), CSPV_SYM_VAR, type, var, CSpvStorageInput, 0);
		apush(ctx->interface_ids, var);
	}
}

// Emit the gl_PerVertex output block for vertex shaders (only member: gl_Position).
static void cspv_init_gl_pervertex(cspv_ctx* ctx)
{
	uint32_t vec4_tid = cspv_type_id(ctx, ctx->t_vec[2]);
	uint32_t struct_id = cspv_new_id(ctx);
	cspv_emit2(&ctx->globals, CSpvOpTypeStruct, struct_id, vec4_tid);
	cspv_emit2(&ctx->decos, CSpvOpDecorate, struct_id, CSpvDecorationBlock);
	uint32_t deco[4] = { struct_id, 0, CSpvDecorationBuiltIn, CSpvBuiltInPosition };
	cspv_emit(&ctx->decos, CSpvOpMemberDecorate, deco, 4);
	cspv_name_id(ctx, struct_id, "gl_PerVertex");
	uint32_t mn[2] = { struct_id, 0 };
	cspv_emit_str(&ctx->names, CSpvOpMemberName, mn, 2, "gl_Position");

	uint32_t ptr_id = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpTypePointer, ptr_id, CSpvStorageOutput, struct_id);
	ctx->gl_pervertex_var = cspv_new_id(ctx);
	cspv_emit3(&ctx->globals, CSpvOpVariable, ptr_id, ctx->gl_pervertex_var, CSpvStorageOutput);
	apush(ctx->interface_ids, ctx->gl_pervertex_var);

	cspv_symbol* sym = cspv_add_symbol(ctx, g_cspv_kw.kw_gl_Position, CSPV_SYM_GL_POSITION, ctx->t_vec[2], ctx->gl_pervertex_var, CSpvStorageOutput, 0);
	(void)sym;
}

//--------------------------------------------------------------------------------------------------
// Module assembly.

static uint32_t* cspv_assemble(cspv_ctx* ctx, size_t* out_word_count)
{
	CK_DYNA uint32_t* mod = NULL;

	// Header.
	apush(mod, CSPV_MAGIC);
	apush(mod, CSPV_VERSION);
	apush(mod, 0);            // Generator id (0: no registered tool id).
	apush(mod, ctx->next_id); // Id bound.
	apush(mod, 0);            // Schema.

	// OpCapability Shader.
	cspv_emit1(&mod, CSpvOpCapability, 1);
	if (ctx->needs_image_query) cspv_emit1(&mod, CSpvOpCapability, 50); // ImageQuery
	if (ctx->needs_extended_formats) cspv_emit1(&mod, CSpvOpCapability, 49); // StorageImageExtendedFormats

	// OpExtInstImport %glsl "GLSL.std.450".
	cspv_emit_str(&mod, CSpvOpExtInstImport, &ctx->glsl_ext_id, 1, "GLSL.std.450");

	// OpMemoryModel Logical GLSL450.
	cspv_emit2(&mod, CSpvOpMemoryModel, 0, 1);

	// OpEntryPoint <model> %main "main" <interface...>.
	{
		uint32_t model = 0; // Vertex
		if (ctx->stage == CSPV_STAGE_FRAGMENT) model = 4;
		else if (ctx->stage == CSPV_STAGE_COMPUTE) model = 5;
		CK_DYNA uint32_t* w = NULL;
		apush(w, model);
		apush(w, ctx->entry_func_id);
		cspv_push_string(&w, "main");
		for (int i = 0; i < (int)asize(ctx->interface_ids); i++) {
			apush(w, ctx->interface_ids[i]);
		}
		cspv_emit(&mod, CSpvOpEntryPoint, w, (int)asize(w));
		afree(w);
	}

	if (ctx->stage == CSPV_STAGE_FRAGMENT) {
		// OpExecutionMode %main OriginUpperLeft.
		cspv_emit2(&mod, CSpvOpExecutionMode, ctx->entry_func_id, 7);
		if (ctx->frag_depth_var) {
			cspv_emit2(&mod, CSpvOpExecutionMode, ctx->entry_func_id, 12); // DepthReplacing.
		}
	} else if (ctx->stage == CSPV_STAGE_COMPUTE) {
		// OpExecutionMode %main LocalSize x y z.
		uint32_t w[5] = { ctx->entry_func_id, 17, (uint32_t)ctx->local_size[0], (uint32_t)ctx->local_size[1], (uint32_t)ctx->local_size[2] };
		cspv_emit(&mod, CSpvOpExecutionMode, w, 5);
	}

	for (int i = 0; i < (int)asize(ctx->names); i++) apush(mod, ctx->names[i]);
	for (int i = 0; i < (int)asize(ctx->decos); i++) apush(mod, ctx->decos[i]);
	for (int i = 0; i < (int)asize(ctx->globals); i++) apush(mod, ctx->globals[i]);
	for (int i = 0; i < (int)asize(ctx->funcs); i++) apush(mod, ctx->funcs[i]);

	// Hand the ckit dynamic array to the caller (freed by cspv_free via afree).
	*out_word_count = asize(mod);
	return mod;
}

//--------------------------------------------------------------------------------------------------
// Cleanup.

static void cspv_cleanup(cspv_ctx* ctx)
{
	cspv_pp_free(ctx->pp);
	for (int i = 0; i < (int)asize(ctx->ast_exprs); i++) {
		cspv_expr* e = ctx->ast_exprs[i];
		if (e->kind == CSPV_E_CALL) afree(e->u.call.args);
	}
	for (int i = 0; i < (int)asize(ctx->ast_stmts); i++) {
		cspv_stmt* s = ctx->ast_stmts[i];
		if (s->kind == CSPV_S_BLOCK) {
			afree(s->u.block);
		} else if (s->kind == CSPV_S_SWITCH) {
			for (int j = 0; j < (int)asize(s->u.switch_s.groups); j++) {
				afree(s->u.switch_s.groups[j].labels);
				afree(s->u.switch_s.groups[j].stmts);
			}
			afree(s->u.switch_s.groups);
		}
	}
	for (int i = 0; i < (int)asize(ctx->types_with_fields); i++) {
		afree(ctx->types_with_fields[i]->field_names);
		afree(ctx->types_with_fields[i]->field_types);
	}
	afree(ctx->ast_exprs);
	afree(ctx->ast_stmts);
	afree(ctx->types_with_fields);
	afree(ctx->es_shadows);
	afree(ctx->tp_reads);
	afree(ctx->tp_atomics);
	afree(ctx->names);
	afree(ctx->decos);
	afree(ctx->globals);
	afree(ctx->funcs);
	afree(ctx->body);
	afree(ctx->local_vars);
	afree(ctx->interface_ids);
	afree(ctx->calls);
	afree(ctx->tmp_params);
	afree(ctx->tmp_param_types);
	afree(ctx->tmp_param_quals);
	afree(ctx->tmp_param_ids);
	afree(ctx->tmp_member_types);
	afree(ctx->tmp_member_names);
	afree(ctx->tmp_member_lines);
	afree(ctx->outer_body);
	afree(ctx->outer_local_vars);
	map_free(ctx->type_ids);
	map_free(ctx->ptr_type_ids);
	map_free(ctx->sampler_image_tids);
	map_free(ctx->const_ids);
	map_free(ctx->fn_type_ids);
	map_free(ctx->type_names);
	map_free(ctx->array_types);
	map_free(ctx->image_types);
	map_free(ctx->laid_struct_tids);
	map_free(ctx->laid_array_tids);
	map_free(ctx->laid_elem_tids);
	for (int i = 0; i < (int)map_size(ctx->functions); i++) {
		for (cspv_symbol* o = map_val(ctx->functions, i); o; o = o->next_overload) {
			afree(o->params);
			afree(o->param_quals);
		}
	}
	map_free(ctx->functions);
	while (asize(ctx->scopes)) cspv_pop_scope(ctx);
	afree(ctx->scopes);
	afree(ctx->files);
	sfree(ctx->pp_text);
	afree(ctx->reflection.samplers);
	afree(ctx->reflection.storage_images);
	afree(ctx->reflection.storage_buffers);
	afree(ctx->reflection.uniform_blocks);
	afree(ctx->reflection.uniform_members);
	afree(ctx->reflection.inputs);
	afree(ctx->reflection.write_sites);
	afree(ctx->reflection.loaded_images);
	afree(ctx->reflection.wgsl_bindings);
	afree(ctx->reflection.wgsl_splits);
	cspv_wg_free(ctx);
	afree(ctx->decls);
	sfree(ctx->tp_out);
	cspv_arena_free(&ctx->arena);
}

//--------------------------------------------------------------------------------------------------
// Public API.

CSPV_Result cspv_compile_ex(const char* source, CSPV_Stage stage, const CSPV_Options* opts)
{
	CSPV_Result result;
	memset(&result, 0, sizeof(result));

	// The intrinsic and preprocessor tables key on interned pointers, which the host can
	// invalidate wholesale (cf_sinuke / sintern_nuke bumps the generation). Rebuild them
	// whenever the generation moves, or every later compile fails name lookups with
	// "unknown function" on core intrinsics.
	{
		static int intern_gen = -1;
		int gen = ck_sintern_gen();
		if (gen != intern_gen) {
			intern_gen = gen;
			g_cspv_pp_kw.kw_include = 0;
			map_free(g_cspv_intrins);
		}
	}
	cspv_init_keywords();
	cspv_init_intrins();

	cspv_ctx ctx_storage;
	cspv_ctx* ctx = &ctx_storage;
	memset(ctx, 0, sizeof(*ctx));
	ctx->stage = stage;
	ctx->line = 1;
	ctx->next_id = 1;

	if (setjmp(ctx->jmp)) {
		result.success = false;
		result.error_message = ctx->error;
		cspv_cleanup(ctx);
		return result;
	}

	ctx->pp_text = cspv_preprocess(ctx, source, opts);
	ctx->p = ctx->pp_text;
	ctx->line = 1;
	ctx->file_index = 0;

	if (opts && opts->preprocess_only) {
		result.success = true;
		result.preprocessed = ctx->pp_text;
		ctx->pp_text = NULL;
		cspv_cleanup(ctx);
		return result;
	}

	ctx->glsl_ext_id = cspv_new_id(ctx);
	cspv_init_types(ctx);
	cspv_push_scope(ctx); // Global scope.
	if (stage == CSPV_STAGE_VERTEX) {
		cspv_init_gl_pervertex(ctx);
		cspv_add_builtin_input(ctx, "gl_VertexIndex", ctx->t_int, 42);   // BuiltIn VertexIndex
		cspv_add_builtin_input(ctx, "gl_InstanceIndex", ctx->t_int, 43); // BuiltIn InstanceIndex
	} else if (stage == CSPV_STAGE_FRAGMENT) {
		cspv_add_builtin_input(ctx, "gl_FragCoord", ctx->t_vec[2], 15);  // BuiltIn FragCoord
	} else if (stage == CSPV_STAGE_COMPUTE) {
		cspv_init_compute_builtins(ctx);
	}

	cspv_advance(ctx); // Prime the first token.
	cspv_gen_top_level(ctx);
	cspv_check_functions(ctx);

	if (!ctx->entry_func_id) {
		cspv_errorf(ctx, 0, "no 'void main()' entry point defined");
	}
	if (stage == CSPV_STAGE_COMPUTE && ctx->local_size[0] == 0) {
		cspv_errorf(ctx, 0, "compute shaders must declare layout(local_size_x = ..., ...) in;");
	}

	// Transpile before assembly so a transpiler errorf cannot leak the module.
	if (opts && opts->emit_glsl300) {
		cspv_emit_glsl300(ctx);
		result.glsl300 = ctx->tp_out; // Ownership moved to the result.
		ctx->tp_out = NULL;
	}
	if (opts && opts->emit_hlsl) {
		cspv_emit_hlsl(ctx);
		result.hlsl = ctx->tp_out; // Ownership moved to the result.
		ctx->tp_out = NULL;
	}
	if (opts && opts->emit_msl) {
		cspv_emit_msl(ctx);
		result.msl = ctx->tp_out; // Ownership moved to the result.
		ctx->tp_out = NULL;
	}
	if (opts && opts->emit_wgsl) {
		cspv_emit_wgsl(ctx);
		result.wgsl = ctx->tp_out; // Ownership moved to the result.
		ctx->tp_out = NULL;
	}

	result.spirv = cspv_assemble(ctx, &result.word_count);
	result.success = true;
	if (stage == CSPV_STAGE_COMPUTE) {
		ctx->reflection.local_size[0] = ctx->local_size[0];
		ctx->reflection.local_size[1] = ctx->local_size[1];
		ctx->reflection.local_size[2] = ctx->local_size[2];
	}
	result.reflection = ctx->reflection;
	memset(&ctx->reflection, 0, sizeof(ctx->reflection)); // Ownership moved to the result.
	if (opts && opts->return_preprocessed) {
		result.preprocessed = ctx->pp_text;
		ctx->pp_text = NULL;
	}
	cspv_cleanup(ctx);
	return result;
}

CSPV_Result cspv_compile(const char* source, CSPV_Stage stage)
{
	return cspv_compile_ex(source, stage, NULL);
}

void cspv_free(CSPV_Result* result)
{
	sfree(result->error_message);
	afree(result->spirv);
	afree(result->reflection.samplers);
	afree(result->reflection.storage_images);
	afree(result->reflection.storage_buffers);
	afree(result->reflection.uniform_blocks);
	afree(result->reflection.uniform_members);
	afree(result->reflection.inputs);
	afree(result->reflection.write_sites);
	afree(result->reflection.loaded_images);
	afree(result->reflection.wgsl_bindings);
	afree(result->reflection.wgsl_splits);
	sfree(result->preprocessed);
	sfree(result->glsl300);
	sfree(result->hlsl);
	sfree(result->msl);
	sfree(result->wgsl);
	memset(result, 0, sizeof(*result));
}

#endif // CUTE_SPIRV_IMPLEMENTATION_ONCE
#endif // CUTE_SPIRV_IMPLEMENTATION

/*
	------------------------------------------------------------------------------
	This software is available under 2 licenses - you may choose the one you like.
	------------------------------------------------------------------------------
	ALTERNATIVE A - zlib license
	Copyright (c) 2026 Randy Gaul https://randygaul.github.io/
	This software is provided 'as-is', without any express or implied warranty.
	In no event will the authors be held liable for any damages arising from
	the use of this software.
	Permission is granted to anyone to use this software for any purpose,
	including commercial applications, and to alter it and redistribute it
	freely, subject to the following restrictions:
	  1. The origin of this software must not be misrepresented; you must not
	     claim that you wrote the original software. If you use this software
	     in a product, an acknowledgment in the product documentation would be
	     appreciated but is not required.
	  2. Altered source versions must be plainly marked as such, and must not
	     be misrepresented as being the original software.
	  3. This notice may not be removed or altered from any source distribution.
	------------------------------------------------------------------------------
	ALTERNATIVE B - Public Domain (www.unlicense.org)
	This is free and unencumbered software released into the public domain.
	Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
	software, either in source code form or as a compiled binary, for any purpose,
	commercial or non-commercial, and by any means.
	In jurisdictions that recognize copyright laws, the author or authors of this
	software dedicate any and all copyright interest in the software to the public
	domain. We make this dedication for the benefit of the public at large and to
	the detriment of our heirs and successors. We intend this dedication to be an
	overt act of relinquishment in perpetuity of all present and future rights to
	this software under copyright law.
	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
	AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
	ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
	WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
	------------------------------------------------------------------------------
*/
