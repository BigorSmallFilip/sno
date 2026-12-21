#ifndef sno_MATH_H
#define sno_MATH_H

#include "sno.h"
#define _USE_MATH_DEFINES
#include <math.h>

#ifdef sno_LINALG_QUAT_XYZW
#define QUAT_X (0)
#define QUAT_Y (1)
#define QUAT_Z (2)
#define QUAT_W (3)
#else
#define QUAT_W (0)
#define QUAT_X (1)
#define QUAT_Y (2)
#define QUAT_Z (3)
#endif

sno_Number lerp(sno_Number a, sno_Number b, sno_Number t);
uint32_t random_u32(sno_State* state);
sno_Number random_number(sno_State* state);

void vecn_add(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs,
	int n
);
void vecn_mul(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs,
	int n
);
void vecn_add_s(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number rhs,
	int n
);
void vecn_mul_s(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number rhs,
	int n
);

sno_Number dot_prod_n(
	sno_Number* lhs,
	sno_Number* rhs,
	int n
);

sno_Number vec2_length(const sno_Number* v);
sno_Number vec3_length(const sno_Number* v);
sno_Number vec4_length(const sno_Number* v);

sno_Number vecn_distance(const sno_Number* a, const sno_Number* b, int n);

void vec3_cross(
	sno_Number* sno_restrict result,
	const sno_Number* lhs,
	const sno_Number* rhs
);

void matrix_mul(
	sno_Number* sno_restrict result,
	const sno_Number* lhs,
	const sno_Number* rhs,
	size_t lhs_rows,
	size_t lhs_columns,
	size_t rhs_rows,
	size_t rhs_columns
);

sno_Number mat2_determinant(const sno_Number* m);
sno_Number mat3_determinant(const sno_Number* m);
sno_Number mat4_determinant(const sno_Number* m);
void mat2_inverse(sno_Number* sno_restrict result, const sno_Number* m);
void mat3_inverse(sno_Number* sno_restrict result, const sno_Number* m);
void mat4_inverse(sno_Number* sno_restrict result, const sno_Number* m);
void mat2_transpose(sno_Number* sno_restrict result, const sno_Number* m);
void mat3_transpose(sno_Number* sno_restrict result, const sno_Number* m);
void mat4_transpose(sno_Number* sno_restrict result, const sno_Number* m);

void quat_mul_quat(
	sno_Number* sno_restrict result_quat,
	sno_Number* lhs_quat,
	sno_Number* rhs_quat
);

void quat_mul_vec3(
	sno_Number* sno_restrict result_vec3,
	sno_Number* quat,
	sno_Number* vec3
);

#endif
