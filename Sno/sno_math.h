#ifndef sno_MATH_H
#define sno_MATH_H

#include "sno.h"
#define _USE_MATH_DEFINES
#include <math.h>

sno_Number lerp(sno_Number a, sno_Number b, sno_Number t);
uint32_t random_u32(sno_State* state);
sno_Number random_number(sno_State* state);

void matrix_mul(
	sno_Number* sno_restrict result,
	sno_Number* lhs,
	sno_Number* rhs,
	size_t lhs_rows,
	size_t lhs_columns,
	size_t rhs_rows,
	size_t rhs_columns
);

#endif
