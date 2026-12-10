#ifndef sno_MATH_H
#define sno_MATH_H

#include "sno.h"
#define _USE_MATH_DEFINES
#include <math.h>

sno_Number lerp(sno_Number a, sno_Number b, sno_Number t);
uint32_t random_u32(sno_State* state);
sno_Number random_number(sno_State* state);

void vecn_add(
	sno_Number* sno_restrict result,
	sno_Number* sno_restrict lhs,
	sno_Number* sno_restrict rhs,
	int n
);
void vecn_mul(
	sno_Number* sno_restrict result,
	sno_Number* sno_restrict lhs,
	sno_Number* sno_restrict rhs,
	int n
);
void vecn_add_s(
	sno_Number* sno_restrict result,
	sno_Number* sno_restrict lhs,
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
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs
);

void matrix_mul(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs,
	size_t lhs_rows,
	size_t lhs_columns,
	size_t rhs_rows,
	size_t rhs_columns
);

void mat2_determinant(sno_Number* result, sno_Number* input);
void mat3_determinant(sno_Number* result, sno_Number* input);
void mat4_determinant(sno_Number* result, sno_Number* input);
void mat2_inverse(sno_Number* result, sno_Number* input);
void mat3_inverse(sno_Number* result, sno_Number* input);
void mat4_inverse(sno_Number* result, sno_Number* input);

void quat_mul_vec3(
	sno_Number* result_vec3,
	sno_Number* quat,
	sno_Number* vec3
);

#endif
