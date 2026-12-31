#include "sno_compiler.h"

//#define DEBUG_PRINT_PARSER

DEFINE_GENERIC_DYN_ARRAY(SourceCodePos, SourceCodePos, pos);
DEFINE_GENERIC_DYN_ARRAY(PC, PC, pc);
DEFINE_GENERIC_DYN_ARRAY(Bytecode*, Bytecode, bytecode);
DEFINE_GENERIC_DYN_ARRAY(LocalVar, LocalVar, local_var);



static sno_no_return void syntax_error_at_cur_token(
	Tokenizer* ts,
	const char* const format,
	...
) {
	sno_assert_ptr(ts);
	sno_assert_ptr(format);
	va_list args;
	va_start(args, format);
	vsyntax_error(ts, ts->token.pos, format, args);
}

static void unexpected_token(
	Tokenizer* ts
) {
	syntax_error_at_cur_token(
		ts,
		"Unexpected token"
	);
}

static void expect_token(
	Tokenizer* ts,
	sno_TokenType type,
	const char* const msg
) {
	if (ts->token.type != type) {
		syntax_error_at_cur_token(
			ts,
			msg
		);
	}
}

static void expect_token_and_skip(
	Tokenizer* ts,
	sno_TokenType type,
	const char* const msg
) {
	if (ts->token.type != type) {
		syntax_error_at_cur_token(
			ts,
			msg
		);
	}
	read_next_token(ts);
}

static void optional_terminator(Tokenizer* ts) {
	sno_assert_ptr(ts);
	if (ts->token.type == TK_TERMINATOR) {
		read_next_token(ts);
	}
}





static Bytecode* create_bytecode(sno_State* state) {
	Bytecode* bytecode = state_alloc(state, sizeof(Bytecode));
	memset(bytecode, 0, sizeof(Bytecode));
	return bytecode;
}

static void init_function_compiler(
	Tokenizer* ts,
	Compiler* cs,
	IString* name,
	sno_Bool repl
) {
	sno_assert(ts);
	//sno_State* state = ts->parent_state;
	byte_dyn_array_init(&cs->instructions);
	pos_dyn_array_init(&cs->instruction_pos);
	number_dyn_array_init(&cs->number_constants);
	istring_dyn_array_init(&cs->string_constants);
	bytecode_dyn_array_init(&cs->bytecode_constants);
	local_var_dyn_array_init(&cs->local_vars);

	cs->num_active_local_slots = 1;
	cs->max_active_local_slots = 1;
	cs->current_stack_idx = 0;
	cs->max_stack_idx = 0;
	cs->is_repl = repl;
	cs->num_statements = 0;

	cs->parent_function = ts->cs;
	ts->cs = cs;
	cs->ts = ts;
	cs->name = name;
}

static Bytecode* free_function_compiler(Tokenizer* ts, Compiler* cs) {
	sno_State* state = ts->main_state;

	Bytecode* bytecode = create_bytecode(ts->main_state);
	bytecode->name = cs->name;
	bytecode->source_code_name = ts->source_code_name;
	bytecode->source_code = ts->source_code;
	bytecode->num_local_slots = cs->max_active_local_slots;
	bytecode->stack_capacity_needed =
		cs->max_stack_idx + cs->max_active_local_slots;
	bytecode->is_file_scope = cs->parent_function == NULL;
	bytecode->is_repl = cs->is_repl;
	if (bytecode->is_repl) {
		sno_assert(bytecode->is_file_scope);
	}
	//sno_assert(ts->cs->current_stack_idx == 0); // This is tricky uhhh function params uhhhh????

	sno_assert(cs->instructions.count < MAX_BYTECODE_INSTRUCTIONS);
	sno_assert(cs->instruction_pos.count <= cs->instructions.count);
	bytecode->instructions = state_alloc(
		state,
		cs->instructions.count * sizeof(uint8_t)
	);
	bytecode->instructions_size = (PC)cs->instructions.count;
	memcpy(
		bytecode->instructions,
		cs->instructions.buffer,
		cs->instructions.count * sizeof(uint8_t)
	);
	byte_dyn_array_clear(ts->main_state, &cs->instructions);

	bytecode->instruction_positions = state_alloc(
		state,
		cs->instruction_pos.count * sizeof(SourceCodePos)
	);
	bytecode->num_instruction_positions = (PC)cs->instruction_pos.count;
	memcpy(
		bytecode->instruction_positions,
		cs->instruction_pos.buffer,
		cs->instruction_pos.count * sizeof(SourceCodePos)
	);
	pos_dyn_array_clear(ts->main_state, &cs->instruction_pos);
	
	sno_assert(cs->number_constants.count < MAX_NUMBER_CONSTANTS);
	bytecode->number_constants = state_alloc(
		state,
		cs->number_constants.count * sizeof(sno_Number)
	);
	bytecode->num_number_constants = (ConstID)cs->number_constants.count;
	memcpy(
		bytecode->number_constants,
		cs->number_constants.buffer,
		cs->number_constants.count * sizeof(sno_Number)
	);
	number_dyn_array_clear(ts->main_state, &cs->number_constants);

	sno_assert(cs->string_constants.count < MAX_STRING_CONSTANTS);
	bytecode->string_constants = state_alloc(
		state,
		cs->string_constants.count * sizeof(sno_Number)
	);
	bytecode->num_string_constants = (ConstID)cs->string_constants.count;
	memcpy(
		bytecode->string_constants,
		cs->string_constants.buffer,
		cs->string_constants.count * sizeof(sno_Number)
	);
	istring_dyn_array_clear(ts->main_state, &cs->string_constants);

	sno_assert(cs->bytecode_constants.count < MAX_BYTECODE_CONSTANTS);
	bytecode->bytecode_constants = state_alloc(
		state,
		cs->bytecode_constants.count * sizeof(Bytecode*)
	);
	bytecode->num_bytecode_constants = (ConstID)cs->bytecode_constants.count;
	memcpy(
		bytecode->bytecode_constants,
		cs->bytecode_constants.buffer,
		cs->bytecode_constants.count * sizeof(Bytecode*)
	);
	bytecode_dyn_array_clear(ts->main_state, &cs->bytecode_constants);

	ts->cs = cs->parent_function;
	return bytecode;
}



static void expression(Tokenizer* ts);
static void expression_with_default_constness(Tokenizer* ts, sno_Bool is_const);
static int closed_expression_list(
	Tokenizer* ts,
	sno_TokenType closing_token,
	int max_exprs
);
static sno_Bool block(Tokenizer* ts, sno_Bool is_loop, sno_Bool is_global);
static sno_Bool brace_block(Tokenizer* ts, sno_Bool is_loop);



static ConstID add_number_constant(Compiler* cs, sno_Number number) {
	sno_assert_ptr(cs);
	sno_State* state = cs->ts->main_state;
	if (cs->number_constants.count > MAX_NUMBER_CONSTANTS) {
		syntax_error_at_cur_token(
			cs->ts,
			"There are too many numbers in this function"
		);
	}
	for (size_t i = 0; i < cs->number_constants.count; i++) {
		if (number == cs->number_constants.buffer[i]) {
			return (ConstID)i;
		}
	}
	// Add new number constant
	number_dyn_array_push(state, &cs->number_constants, &number);
	return (ConstID)(cs->number_constants.count - 1);
}

static ConstID add_string_constant(Compiler* cs, const IString* string) {
	sno_assert_ptr(cs);
	sno_assert_ptr(string);
	sno_State* state = cs->ts->main_state;
	if (cs->string_constants.count > MAX_STRING_CONSTANTS) {
		syntax_error_at_cur_token(
			cs->ts,
			"There are too many strings in this function"
		);
	}
	for (size_t i = 0; i < cs->string_constants.count; i++) {
		if (string == cs->string_constants.buffer[i]) {
			return (ConstID)i;
		}
	}
	// Add new number constant
	istring_dyn_array_push(state, &cs->string_constants, &string);
	return (ConstID)(cs->string_constants.count - 1);
}



static void check_instruction_limit(Compiler* cs) {
	if (cs->instructions.count > MAX_BYTECODE_INSTRUCTIONS) {
		syntax_error_at_cur_token(
			cs->ts,
			"Compiler generated too many bytecode instructions"
		);
	}
}

static void push_instruction_and_pos(
	Tokenizer* ts,
	SourceCodePos pos,
	OpCode opcode
) {
	sno_assert_ptr(ts);
	if (pos != NO_POS) {
		sno_assert(pos < ts->source_code->length);
	}
	sno_Bool has_pos = opcode_info[opcode].has_pos;
	if (has_pos) {
		sno_assert(pos != NO_POS);
		pos_dyn_array_push(
			ts->main_state,
			&ts->cs->instruction_pos,
			&pos
		);
	}
}

static sno_Bool is_lvalue(OpCode opcode) {
	return
		opcode == OP_GET_LOCAL ||
		opcode == OP_GET_GLOBAL ||
		opcode == OP_GET_FIELD ||
		opcode == OP_GET_INDEX;
}

// Track the index of the stack pointer
static void shift_sp(Compiler* cs, int shift) {
	sno_assert_ptr(cs);
	sno_assert((long long int)cs->current_stack_idx + shift >= 0);
	cs->current_stack_idx += shift;
	if (cs->current_stack_idx > cs->max_stack_idx) {
		sno_assert(shift > 0);
		cs->max_stack_idx = cs->current_stack_idx;
	}
}

static void emit_variable_length(
	Tokenizer* ts,
	SourceCodePos pos,
	uint8_t* data,
	size_t length
) {
	sno_assert_ptr(ts);
	sno_assert_ptr(data);
	PC pc = (PC)ts->cs->instructions.count;
	ts->cs->last_instruction_pc = pc;
	byte_dyn_array_push_n(
		ts->main_state,
		&ts->cs->instructions,
		data,
		length
	);
	check_instruction_limit(ts->cs);
	push_instruction_and_pos(ts, pos, data[0]);
}

static PC emit_0(
	Tokenizer* ts,
	SourceCodePos pos,
	OpCode opcode
) {
	sno_assert_ptr(ts);
	PC pc = (PC)ts->cs->instructions.count;
	ts->cs->last_instruction_pc = pc;
	byte_dyn_array_push(
		ts->main_state,
		&ts->cs->instructions,
		&opcode
	);
	check_instruction_limit(ts->cs);
	push_instruction_and_pos(ts, pos, opcode);
	return pc;
}

static PC emit_1(
	Tokenizer* ts,
	SourceCodePos pos,
	OpCode opcode,
	uint8_t arg
) {
	sno_assert_ptr(ts);
	PC pc = (PC)ts->cs->instructions.count;
	ts->cs->last_instruction_pc = pc;
	uint8_t ordered[2];
	ordered[0] = opcode;
	ordered[1] = arg;
	byte_dyn_array_push_n(
		ts->main_state,
		&ts->cs->instructions,
		ordered,
		2
	);
	check_instruction_limit(ts->cs);
	push_instruction_and_pos(ts, pos, opcode);
	return pc;
}

static PC emit_2(
	Tokenizer* ts,
	SourceCodePos pos,
	OpCode opcode,
	uint16_t arg
) {
	sno_assert_ptr(ts);
	PC pc = (PC)ts->cs->instructions.count;
	ts->cs->last_instruction_pc = pc;
	uint8_t ordered[3];
	ordered[0] = opcode;
	ordered[1] = arg & 0xFF;
	ordered[2] = arg >> 8;
	byte_dyn_array_push_n(
		ts->main_state,
		&ts->cs->instructions,
		ordered,
		3
	);
	check_instruction_limit(ts->cs);
	push_instruction_and_pos(ts, pos, opcode);
	return pc;
}

static PC emit_number(
	Tokenizer* ts,
	sno_Number number
) {
	sno_assert_ptr(ts);
	shift_sp(ts->cs, 1);
	if (sno_number_is_valid_i8(number)) {
		int8_t i8 = (int8_t)number;
		return emit_1(ts, NO_POS, OP_NUMBER_I8, i8);
	}
	return emit_2(ts, NO_POS, OP_NUMBER, add_number_constant(ts->cs, number));
}

static PC emit_string(
	Tokenizer* ts,
	IString* string
) {
	sno_assert_ptr(ts);
	shift_sp(ts->cs, 1);
	return emit_2(ts, NO_POS, OP_STRING, add_string_constant(ts->cs, string));
}

//static void insert_copy(Tokenizer* ts, uint8_t back, OpCode copy_opcode) {
//	sno_assert(back < ts->cs->instructions.count);
//	uint8_t temp = 0;
//	byte_dyn_array_push(ts->main_state, &ts->cs->instructions, &temp);
//	PC pc = (PC)(ts->cs->instructions.count - 1 - back);
//	memmove(
//		&ts->cs->instructions.buffer[pc + 1],
//		&ts->cs->instructions.buffer[pc],
//		back
//	);
//	ts->cs->instructions.buffer[pc] = copy_opcode;
//}
//
//static uint8_t remove_op(Tokenizer* ts, PC pc) {
//	sno_assert(pc < ts->cs->instructions.count);
//	sno_assert(pc != ts->cs->last_instruction_pc); // Don't use it for this
//	OpCode opcode = ts->cs->instructions.buffer[pc];
//	sno_assert(opcode < NUM_OPCODES);
//	const OpCodeInfo* info = &opcode_info[opcode];
//	memmove(
//		&ts->cs->instructions.buffer[pc],
//		&ts->cs->instructions.buffer[pc + info->length],
//		ts->cs->instructions.count - pc + info->length
//	);
//	ts->cs->instructions.count -= info->length;
//	return info->length;
//}
//
//static PC emit_copy_of_get_op_as_set(
//	Tokenizer* ts,
//	SourceCodePos pos,
//	PC get_pc
//) {
//	sno_assert(ts);
//	sno_assert(ts->cs);
//	sno_assert(ts->cs->instructions.count > 0);
//	OpCode* get = &ts->cs->instructions.buffer[get_pc];
//	sno_assert(is_lvalue(*get));
//	OpCode set = *get + 1;
//	if (*get == OP_GET_GLOBAL || *get == OP_GET_FIELD) {
//		// copy 2 bytes arg
//		uint16_t arg = get[1] | (get[2] << 8);
//		return emit_2(ts, pos, set, arg);
//	} else if (*get == OP_GET_LOCAL) {
//		sno_assert(*get + 1 == OP_SET_LOCAL);
//		return emit_1(ts, pos, set, get[1]);
//	} else {
//		sno_assert(*get == OP_GET_INDEX);
//		return emit_0(ts, pos, set);
//	}
//}





static LocalSlot register_local_variable(
	Tokenizer* ts, IString* name, sno_Bool is_const
) {
	LocalVar local;
	local.name = name;
	local.slot = ts->cs->num_active_local_slots;
	local.is_const = is_const;
	local.start_pc = (PC)ts->cs->instructions.count;
	local.end_pc = 0;
	local_var_dyn_array_push(ts->main_state, &ts->cs->local_vars, &local);
	sno_assert(ts->cs->local_vars.count < MAX_ACTIVE_LOCAL_VARS);
	return (LocalSlot)(ts->cs->local_vars.count - 1);
}

static LocalSlot try_declare_local_variable(
	Tokenizer* ts, Token token, sno_Bool is_const
) {
	IString* name = token.info.string;
	for (LocalSlot i = 1; i < ts->cs->num_active_local_slots; i++) {
		LocalID local_id = ts->cs->active_local_vars[i];
		const LocalVar* local = &ts->cs->local_vars.buffer[local_id];
		if (local->name == name) {
			syntax_error(
				ts,
				token.pos,
				"A local variable called '%.*s' already exists",
				(unsigned int)name->length,
				istring_chars(name)
			);
		}
	}
	if (ts->cs->num_active_local_slots > MAX_ACTIVE_LOCAL_VARS) {
		syntax_error(
			ts,
			token.pos,
			"This function has too many local variables."
		);
	}
	LocalID local_id = register_local_variable(ts, name, is_const);
	ts->cs->active_local_vars[ts->cs->num_active_local_slots] = local_id;
	ts->cs->num_active_local_slots++;
	if (ts->cs->num_active_local_slots > ts->cs->max_active_local_slots) {
		ts->cs->max_active_local_slots = ts->cs->num_active_local_slots;
	}
	return ts->cs->num_active_local_slots - 1;
}

static void deactivate_local_variables(Compiler* cs, LocalSlot to_id) {
	sno_assert(to_id >= 0 && to_id <= MAX_ACTIVE_LOCAL_VARS);
	for (int i = cs->num_active_local_slots - 1; i >= (int)to_id; i--) {
		cs->local_vars.buffer[i].end_pc = (PC)cs->instructions.count;
	}
	cs->num_active_local_slots = to_id;
}

static int search_local_variable_in_function(
	Compiler* cs, IString* name, sno_Bool set
) {
	sno_assert(cs->num_active_local_slots < MAX_ACTIVE_LOCAL_VARS);
	for (int i = cs->num_active_local_slots - 1; i >= 1; i--) {
		LocalVar* local = &cs->local_vars.buffer[cs->active_local_vars[i]];
		if (local->name == name) {
			if (set && local->is_const) {
				syntax_error_at_cur_token(
					cs->ts, "This variable was declared constant"
				);
			}
			return i;
		}
	}
	return -1;
}

static sno_Bool recursive_search_local_variable(
	Compiler* cs, Token name, sno_Bool set
) {
	if (cs->current_block->is_global) {
		// If you've reached the global scope then stop searching
		return sno_FALSE;
	}
	int id = search_local_variable_in_function(cs, name.info.string, set);
	if (id >= 0) {
		// Id 0 should always be the 'self' argument
		sno_assert(id >= 1 && id < MAX_ACTIVE_LOCAL_VARS);
		shift_sp(cs, set ? -1 : 1);
		emit_1(cs->ts, name.pos, OP_GET_LOCAL + set, (LocalSlot)id);
		return sno_TRUE;
	} else {
		if (
			!cs->parent_function ||
			!recursive_search_local_variable(cs->parent_function, name, set)
		) {
			return sno_FALSE;
		} else {
			// Upval found
			sno_not_implemented;
		}
	}
#ifdef sno_DEBUG
	sno_unreachable;
	return sno_FALSE;
#endif
}

static void identifier(Tokenizer* ts, Token name, sno_Bool set) {
	if (!recursive_search_local_variable(ts->cs, name, set)) {
		// Nothing found so treat it like a global
		shift_sp(ts->cs, set ? -1 : 1);
		emit_2(
			ts,
			name.pos,
			OP_GET_GLOBAL + set,
			add_string_constant(ts->cs, name.info.string)
		);
	}
}



static void enter_block(
	Compiler* cs,
	Block* block,
	sno_Bool is_loop,
	sno_Bool is_global
) {
	sno_assert(!(is_loop && is_global));
	cs->current_block_depth++;
	if (cs->current_block_depth > MAX_BLOCK_DEPTH) {
		syntax_error_at_cur_token(
			cs->ts,
			"Syntax is too deeply nested"
		);
	}
	block->is_loop = is_loop;
	block->is_global = is_global;
	block->start_pc = (PC)cs->instructions.count;
	block->base_stack_used = cs->current_stack_idx;
	block->num_active_local_vars = cs->num_active_local_slots;
	block->prev = cs->current_block;
	pc_dyn_array_init(&block->breaks_and_continues);
	cs->current_block = block;
}

static void exit_block(Compiler* cs) {
	Block* block = cs->current_block; // The block to exit out of
	if (block->is_loop) {
		for (size_t i = 0; i < block->breaks_and_continues.count; i++) {
			PC jump_pc = block->breaks_and_continues.buffer[i];
			uint8_t* jump = &cs->instructions.buffer[jump_pc];
			sno_assert(*jump == OP_JMP || *jump == OP_JMP_BACK);
			uint16_t offset = 0;
			if (*jump == OP_JMP) {
				offset = (uint16_t)(cs->instructions.count - jump_pc);
			} else {
				jump[0] = OP_JMP;
				offset = (uint16_t)(cs->instructions.count - 3 - jump_pc);
			}
			jump[1] = (uint8_t)(offset & 0xFF);
			jump[2] = (uint8_t)(offset >> 8);
		}
	} else {
		sno_assert(block->breaks_and_continues.count == 0);
	}
	cs->current_block = block->prev;
	cs->current_block_depth--;
	deactivate_local_variables(cs, block->num_active_local_vars);
}



static void parse_interpolated_string(Tokenizer* ts) {
	emit_string(ts, ts->token.info.string);
	SourceCodePos pos = ts->token.pos;
	read_next_token(ts);
	uint8_t num_concats = 1;
	while (1) {
		num_concats += 2;
		expression(ts);
		if (ts->token.type != TK_RPAREN) {
			syntax_error_at_cur_token(
				ts,
				"Invalid string interpolation expression"
			);
		}
		ts->cur_char = istring_chars(ts->source_code) + ts->token.pos;
		continue_interpolated_string(ts);
		sno_assert(
			ts->token.type == TK_STRING ||
			ts->token.type == TK_INTERPOLATED_STRING
		);
		if (ts->token.info.string->length > 0) {
			emit_string(ts, ts->token.info.string);
		} else {
			num_concats--; // No need to concat empty strings
		}
		if (ts->token.type == TK_STRING) {
			read_next_token(ts);
			break;
		}
		read_next_token(ts);
	}
	shift_sp(ts->cs, 1 - (int)num_concats);
	emit_1(ts, pos, OP_INTERPOLATE_STRING, num_concats);
}

static void function_parameters(Tokenizer* ts) {
	expect_token_and_skip(ts, TK_LPAREN, "Expected function parameters");
	int num_parameters = 1;
	sno_Bool is_const = sno_FALSE;
	if (ts->token.type == TK_RPAREN) {
		read_next_token(ts);
		return;
	}
	if (ts->token.type == TK_COMMA) {
		syntax_error_at_cur_token(ts, "Expected a parameter");
	}
	if (ts->token.type == TK_CONST) {
		is_const = sno_TRUE;
		read_next_token(ts);
	}
	if (ts->token.type == TK_SELF) {
		ts->cs->has_self_parameter = sno_TRUE;
		ts->cs->self_parameter_is_const = is_const;
		read_next_token(ts);
	}
	while (1) {
		if (ts->token.type == TK_COMMA) {
			read_next_token(ts);
		}
		if (ts->token.type == TK_RPAREN) {
			break;
		}
		if (ts->token.type == TK_CONST) {
			is_const = sno_TRUE;
			read_next_token(ts);
		}
		expect_token(ts, TK_IDENTIFIER, "Expected a parameter");
		try_declare_local_variable(ts, ts->token, is_const);
		read_next_token(ts);
		is_const = sno_FALSE;
		num_parameters++;
	}
	sno_assert(ts->token.type == TK_RPAREN);
	read_next_token(ts);
}

static void function(Tokenizer* ts, IString* name) {
	Compiler cs = { 0 };
	init_function_compiler(ts, &cs, name, sno_FALSE);
	function_parameters(ts);
	sno_Bool last_stmt_is_return = brace_block(ts, sno_FALSE);
	// There was a bug here!!!
	// It checks if the last instruction of the function was a return op
	// If it is, then there's no need to insert one, right?
	// WRONG. It could be a return op from inside an if-block
	// If the function doesn't run that block, then it will jump out
	// and past the end of the instructions array
	if (!last_stmt_is_return) {
		emit_1(ts, NO_POS, OP_RETURN, 0);
	}
	Bytecode* bytecode = free_function_compiler(ts, &cs);

#ifdef DEBUG_PRINT_PARSER
	print_bytecode(bytecode);
#endif

	ConstID bytecode_const_id = (ConstID)ts->cs->bytecode_constants.count;
	bytecode_dyn_array_push(
		ts->main_state,
		&ts->cs->bytecode_constants,
		(const Bytecode**)(&bytecode)
	);
	shift_sp(ts->cs, 1);
	emit_2(ts, NO_POS, OP_BYTECODE, bytecode_const_id);
}

static void linalg_constructor(Tokenizer* ts) {
	SourceCodePos pos = ts->token.pos;
	sno_TokenType type = ts->token.type - TK_VEC2;
	read_next_token(ts);
	expect_token_and_skip(ts, TK_LPAREN, "Expected an opening parenthesis '('");
	int num_values = closed_expression_list(ts, TK_RPAREN, 16);
	shift_sp(ts->cs, 1 - num_values);
	emit_1(ts, pos, OP_NEW_LINALG, (uint8_t)((type << 5) | num_values));
}

static void array_constructor(Tokenizer* ts, sno_Bool is_const) {
	sno_assert_ptr(ts);
	sno_assert(ts->token.type == TK_LBRACKET);
	shift_sp(ts->cs, 1);
	emit_0(ts, ts->token.pos, is_const ? OP_NEW_CONST_ARRAY : OP_NEW_ARRAY);
	read_next_token(ts);
	if (ts->token.type == TK_RBRACKET) {
		read_next_token(ts);
		return;
	}
	int num_expressions = 0;
	while (1) {
		expression_with_default_constness(ts, is_const);
		num_expressions++;
		sno_assert(num_expressions <= MAX_ARRAY_CONCATS);
		if (num_expressions == MAX_ARRAY_CONCATS) {
			shift_sp(ts->cs, -num_expressions);
			emit_1(
				ts,
				ts->token.pos,
				OP_CONCAT_ARRAY,
				(uint8_t)num_expressions
			);
			num_expressions = 0;
		}
		if (ts->token.type == TK_COMMA || ts->token.type == TK_TERMINATOR) {
			read_next_token(ts);
			if (ts->token.type == TK_RBRACKET) {
				break;
			}
			continue;
		} else if (ts->token.type == TK_RBRACKET) {
			break;
		} else {
			unexpected_token(ts);
		}
	}
	sno_assert(ts->token.type == TK_RBRACKET);
	if (num_expressions > 0) {
		shift_sp(ts->cs, -num_expressions);
		emit_1(ts, ts->token.pos, OP_CONCAT_ARRAY, (uint8_t)num_expressions);
	}
	read_next_token(ts);
}

static void table_constructor_item(Tokenizer* ts, sno_Bool is_const) {
	sno_assert_ptr(ts);
	if (ts->token.type == TK_FUNCTION) {
		read_next_token(ts);
		expect_token(ts, TK_IDENTIFIER, "Expected a function name");
		IString* name = ts->token.info.string;
		emit_string(ts, name);
		read_next_token(ts);
		function(ts, name);
	} else if (ts->token.type == TK_IDENTIFIER) {
		Token name_token = ts->token;
		emit_string(ts, name_token.info.string);
		read_next_token(ts);
		if (ts->token.type == TK_COMMA || ts->token.type == TK_TERMINATOR) {
			identifier(ts, name_token, sno_FALSE);
		} else {
			expect_token_and_skip(ts, TK_COLON, "Expected a colon ':'");
			expression_with_default_constness(ts, is_const);
		}
	} else {
		expression_with_default_constness(ts, is_const);
		expect_token_and_skip(ts, TK_COLON, "Expected a colon ':'");
		expression_with_default_constness(ts, is_const);
	}
}

static void table_constructor(Tokenizer* ts, sno_Bool is_const) {
	sno_assert_ptr(ts);
	sno_assert(ts->token.type == TK_LBRACE);
	shift_sp(ts->cs, 1);
	emit_0(ts, ts->token.pos, is_const ? OP_NEW_CONST_TABLE : OP_NEW_TABLE);
	read_next_token(ts);
	if (ts->token.type == TK_RBRACE) {
		read_next_token(ts);
		return;
	}
	int num_items = 0;
	while (1) {
		table_constructor_item(ts, is_const);
		num_items++;
		sno_assert(num_items <= MAX_TABLE_CONCATS);
		if (num_items == MAX_TABLE_CONCATS) {
			shift_sp(ts->cs, -num_items * 2);
			emit_1(ts, ts->token.pos, OP_CONCAT_TABLE, (uint8_t)num_items);
			num_items = 0;
		}
		if (ts->token.type == TK_COMMA || ts->token.type == TK_TERMINATOR) {
			read_next_token(ts);
			if (ts->token.type == TK_RBRACE) {
				break;
			}
			continue;
		} else if (ts->token.type == TK_RBRACE) {
			break;
		} else {
			unexpected_token(ts);
		}
	}
	sno_assert(ts->token.type == TK_RBRACE);
	if (num_items > 0) {
		shift_sp(ts->cs, -num_items * 2);
		emit_1(ts, ts->token.pos, OP_CONCAT_TABLE, (uint8_t)num_items);
	}
	read_next_token(ts);
}

static void operand_primary(Tokenizer* ts, sno_Bool is_const) {
	switch (ts->token.type) {
	case TK_NONE: {
		shift_sp(ts->cs, 1);
		emit_0(ts, NO_POS, OP_NONE);
	} break;
	case TK_TRUE: {
		shift_sp(ts->cs, 1);
		emit_0(ts, NO_POS, OP_TRUE);
	} break;
	case TK_FALSE: {
		shift_sp(ts->cs, 1);
		emit_0(ts, NO_POS, OP_FALSE);
	} break;
	case TK_NUMBER: {
		emit_number(ts, ts->token.info.number);
	} break;
	case TK_STRING: {
		emit_string(ts, ts->token.info.string);
	} break;
	case TK_INTERPOLATED_STRING: {
		parse_interpolated_string(ts);
	} return;
	case TK_IDENTIFIER: {
		identifier(ts, ts->token, sno_FALSE);
	} break;
	case TK_SELF: {
		if (!ts->cs->has_self_parameter) {
			syntax_error_at_cur_token(ts, "No self parameter specified");
		}
		if (ts->cs->self_parameter_is_const) {
			syntax_error_at_cur_token(ts, "The self parameter is const");
		}
		shift_sp(ts->cs, 1);
		emit_1(ts, ts->token.pos, OP_GET_LOCAL, 0);
	} break;
	case TK_FUNCTION: {
		read_next_token(ts);
		function(
			ts,
			create_istring(
				ts->main_state,
				sno_string_comma_length("anonymous function")
			)
		);
		return;
	}
	case TK_VEC2:
	case TK_VEC3:
	case TK_VEC4:
	case TK_QUAT:
	case TK_MAT2:
	case TK_MAT3:
	case TK_MAT4: {
		linalg_constructor(ts);
		return;
	};
	case TK_LBRACKET: {
		array_constructor(ts, is_const);
		return;
	};
	case TK_LBRACE: {
		table_constructor(ts, is_const);
		return;
	};
	case TK_VAR:
	case TK_CONST: {
		is_const = ts->token.type == TK_CONST;
		read_next_token(ts);
		if (ts->token.type == TK_LBRACKET) {
			array_constructor(ts, is_const);
		} else if (ts->token.type == TK_LBRACKET) {
			table_constructor(ts, is_const);
		} else {
			syntax_error_at_cur_token(
				ts, "Expected an array or table constructor"
			);
		}
		return;
	}
	case TK_LPAREN: {
		SourceCodePos lparen_pos = ts->token.pos;
		read_next_token(ts);
		expression(ts);
		if (ts->token.type != TK_RPAREN) {
			syntax_error(ts, lparen_pos, "Missing closing parenthesis");
		}
		read_next_token(ts);
		return;
	}
	default:
		syntax_error_at_cur_token(ts, "Expected an operand");
		break;
	}
	read_next_token(ts);
}

static int arguments(Tokenizer* ts) {
	sno_assert_ptr(ts);
	sno_assert(ts->token.type == TK_LPAREN);
	read_next_token(ts);
	return closed_expression_list(ts, TK_RPAREN, MAX_EXPR_PER_STMT);
}

static void call(Tokenizer* ts, SourceCodePos pos) {
	sno_assert_ptr(ts);
	int num_args = arguments(ts);
	if (num_args > MAX_EXPR_PER_STMT) {
		syntax_error_at_cur_token(ts, "Too many arguments");
	}
	sno_assert(num_args >= 0 && num_args <= MAX_EXPR_PER_STMT);
	shift_sp(ts->cs, -2 - num_args + 1);
	emit_1(ts, pos, OP_CALL, (uint8_t)num_args | (1 << 4));
}

static void operand_postfix(Tokenizer* ts) {
	sno_assert_ptr(ts);
	SourceCodePos pos = ts->token.pos;
	while (1) {
		switch (ts->token.type) {
		case TK_LBRACKET: { // Index
			read_next_token(ts);
			expression(ts);
			if (ts->token.type != TK_RBRACKET) {
				syntax_error(ts, pos, "Missing closing bracket ']'");
			}
			read_next_token(ts);
			shift_sp(ts->cs, -1);
			emit_0(ts, pos, OP_GET_INDEX);
		} break;
		case TK_DOT: { // Field or method call
			read_next_token(ts);
			if (ts->token.type != TK_IDENTIFIER) {
				syntax_error(ts, pos, "Expected a field");
			}
			ConstID name_const_id = add_string_constant(ts->cs, ts->token.info.string);
			read_next_token(ts);
			if (ts->token.type == TK_LPAREN) {
				shift_sp(ts->cs, 1);
				emit_2(ts, pos, OP_GET_METHOD, name_const_id);
				call(ts, ts->token.pos);
			} else {
				emit_2(ts, pos, OP_GET_FIELD, name_const_id);
			}
		} break;
		case TK_LPAREN: { // Function call
			shift_sp(ts->cs, 1);
			emit_0(ts, NO_POS, OP_NONE); // Self parameter = null
			call(ts, ts->token.pos);
		} break;
		default: {
			return;
		}
		}
	}
}

static void operand(Tokenizer* ts, sno_Bool is_const) {
	operand_primary(ts, is_const);
	operand_postfix(ts);
}



static UnOp get_unop(sno_TokenType tokentype) {
	switch (tokentype) {
	case TK_SUB: return UNOP_NEG;
	case TK_BITFLIP: return UNOP_BITFLIP;
	case TK_LNOT: return UNOP_LNOT;
	default: return NOT_UNOP;
	}
}

static BinOp get_binop(sno_TokenType tokentype) {
	switch (tokentype) {
	case TK_ADD: return BINOP_ADD;
	case TK_SUB: return BINOP_SUB;
	case TK_MUL: return BINOP_MUL;
	case TK_DIV: return BINOP_DIV;
	case TK_IDIV: return BINOP_IDIV;
	case TK_MOD: return BINOP_MOD;
	case TK_POW: return BINOP_POW;
	case TK_BAND: return BINOP_BAND;
	case TK_BOR: return BINOP_BOR;
	case TK_BXOR: return BINOP_BXOR;
	case TK_SHL: return BINOP_SHL;
	case TK_SHR: return BINOP_SHR;
	case TK_EQ: return BINOP_EQ;
	case TK_NEQ: return BINOP_NEQ;
	case TK_LT: return BINOP_LT;
	case TK_GT: return BINOP_GT;
	case TK_LE: return BINOP_LE;
	case TK_GE: return BINOP_GE;
	case TK_LAND: return BINOP_LAND;
	case TK_LOR: return BINOP_LOR;
	default: return NOT_BINOP;
	}
}

static const struct {
	uint8_t left;  // Left precedence for each binary operator
	uint8_t right; // Right precedence
} operator_precedence[] = {
	{6, 6}, {6, 6}, {7, 7}, {7, 7}, {7, 7}, {7, 7},  // '+' '-' '*' '/' '//' '%'
	{10, 9}, // '**' (right associative)
	{3, 3}, {3, 3}, {3, 3}, // '&' '|' '^'
	{5, 5}, {5, 5}, // '<<' '>>'
	{4, 4}, {4, 4}, // '==' '!='
	{4, 4}, {4, 4}, {4, 4}, {4, 4}, // '<' '>' '<=' '>='
	{2, 2}, {1, 1}, // '&&' '||'
};
#define UNOP_PRECEDENCE 8 // priority for unary operators

static BinOp subexpression(
	Tokenizer* ts, unsigned int precedence, sno_Bool is_const
) {
	UnOp unop = get_unop(ts->token.type);
	if (unop != NOT_UNOP) {
		// Unary op
		SourceCodePos unop_pos = ts->token.pos;
		read_next_token(ts);
		subexpression(ts, UNOP_PRECEDENCE, is_const);
		emit_0(ts, unop_pos, (OpCode)(OP_TO_BOOL_LNOT + unop - UNOP_LNOT));
	} else {
		operand(ts, is_const);
	}
	BinOp binop = get_binop(ts->token.type);
	while (binop != NOT_BINOP && operator_precedence[binop].left > precedence) {
		BinOp next_binop;
		SourceCodePos binop_pos = ts->token.pos;
		read_next_token(ts);
		if (binop == BINOP_LAND || binop == BINOP_LOR) {
			PC jump_from = emit_2(
				ts,
				binop_pos,
				binop == BINOP_LAND ? OP_AND : OP_OR,
				0
			);
			// The code generator assumes the jump is not taken
			// to keep track of the stack pointer
			shift_sp(ts->cs, -1);
			next_binop = subexpression(
				ts, operator_precedence[binop].right, is_const
			);
			PC jump_to = emit_0(ts, NO_POS, OP_TO_BOOL);
			if (jump_to - jump_from > UINT16_MAX) {
				syntax_error(ts, binop_pos, "Jumps too far");
			}
			uint16_t offset = (uint16_t)(jump_to - jump_from);
			ts->cs->instructions.buffer[jump_from + 1] = offset & 0xFF;
			ts->cs->instructions.buffer[jump_from + 2] = offset >> 8;
		} else {
			next_binop = subexpression(
				ts, operator_precedence[binop].right, is_const
			);
			shift_sp(ts->cs, -1);
			emit_0(
				ts,
				binop_pos,
				(OpCode)(OP_ADD + binop)
			);
		}
		binop = next_binop;
	}
	return binop;
}

static void expression(Tokenizer* ts) {
	sno_assert_ptr(ts);
	subexpression(ts, 0, sno_FALSE);
}

static void expression_with_default_constness(Tokenizer* ts, sno_Bool is_const) {
	sno_assert_ptr(ts);
	subexpression(ts, 0, is_const);
}

static int open_expression_list(Tokenizer* ts, sno_Bool is_const) {
	sno_assert_ptr(ts);
	int num_expressions = 1;
	while (1) {
		expression_with_default_constness(ts, is_const);
		if (ts->token.type == TK_TERMINATOR || ts->token.type == TK_RBRACE) {
			break;
		} else if (ts->token.type == TK_COMMA) {
			num_expressions++;
			read_next_token(ts);
			continue;
		} else {
			syntax_error_at_cur_token(
				ts,
				"Expected a comma ',' or statement end"
			);
		}
	}
	return num_expressions;
}

static int closed_expression_list(
	Tokenizer* ts,
	sno_TokenType closing_token, 
	int max_exprs
) {
	sno_assert_ptr(ts);
	if (ts->token.type == closing_token) {
		read_next_token(ts);
		return 0;
	}
	int num_exprs = 1;
	while (1) {
		expression(ts);
		if (ts->token.type == TK_COMMA) {
			if (num_exprs > max_exprs) {
				syntax_error_at_cur_token(
					ts,
					"Too many expressions"
				);
			}
			read_next_token(ts);
			if (ts->token.type == closing_token) {
				break;
			}
			// What a simple fix huh?
			num_exprs++;
			continue;
		} else if (ts->token.type == closing_token) {
			break;
		} else {
			syntax_error_at_cur_token(
				ts,
				"Expected a comma ',' or a closing parenthesis ')'"
			);
		}
	}
	sno_assert(ts->token.type == closing_token);
	read_next_token(ts); // Skip closing token
	return num_exprs;
}



static void if_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	read_next_token(ts);
	optional_terminator(ts);
	expression(ts); // Condition
	shift_sp(ts->cs, -1);
	PC jump_from = emit_2(ts, NO_POS, OP_JMP_IF_FALSE, 0);
	optional_terminator(ts);
	SourceCodePos lbrace_pos = ts->token.pos;
	brace_block(ts, sno_FALSE);
	PC jump_to = (PC)(ts->cs->instructions.count);
	if (ts->token.type == TK_ELSE) {
		SourceCodePos else_pos = ts->token.pos;
		jump_to += 3;
		read_next_token(ts);
		PC else_jump_from = emit_2(ts, NO_POS, OP_JMP, 0);
		if (ts->token.type == TK_IF) {
			if_statement(ts);
		} else {
			brace_block(ts, sno_FALSE);
		}
		PC else_jump_to = (PC)ts->cs->instructions.count;
		if (else_jump_to - else_jump_from > UINT16_MAX) {
			syntax_error(ts, else_pos, "Jumps too far");
		}
		uint16_t else_jump_offset = (uint16_t)(else_jump_to - else_jump_from - 1);
		ts->cs->instructions.buffer[else_jump_from + 1] = else_jump_offset & 0xFF;
		ts->cs->instructions.buffer[else_jump_from + 2] = else_jump_offset >> 8;
	}
	if (jump_to - jump_from > UINT16_MAX) {
		syntax_error(ts, lbrace_pos, "Jumps too far");
	}
	uint16_t jump_offset = (uint16_t)(jump_to - jump_from - 3);
	ts->cs->instructions.buffer[jump_from + 1] = jump_offset & 0xFF;
	ts->cs->instructions.buffer[jump_from + 2] = jump_offset >> 8;
}

static void while_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	read_next_token(ts);
	PC back_to = (PC)(ts->cs->instructions.count);
	expression(ts); // Condition
	shift_sp(ts->cs, -1);
	PC out_from = emit_2(ts, NO_POS, OP_JMP_IF_FALSE, 0);
	brace_block(ts, sno_TRUE);
	PC back_from = emit_2(ts, NO_POS, OP_JMP_BACK, 0);
	PC out_to = back_from;

	uint16_t back_offset = (uint16_t)(back_from - back_to + 1);
	uint16_t out_offset = (uint16_t)(out_to - out_from);
	ts->cs->instructions.buffer[back_from + 1] = back_offset & 0xFF;
	ts->cs->instructions.buffer[back_from + 2] = back_offset >> 8;
	ts->cs->instructions.buffer[out_from + 1] = out_offset & 0xFF;
	ts->cs->instructions.buffer[out_from + 2] = out_offset >> 8;
}



static void for_statement(Tokenizer* ts) {
	sno_Bool is_numeric_for_loop = sno_TRUE;
	SourceCodePos for_pos = ts->token.pos;
	read_next_token(ts); // Skip 'for'
	sno_Bool iter1_is_const = sno_FALSE;
	if (ts->token.type == TK_CONST) {
		iter1_is_const = sno_TRUE;
		read_next_token(ts);
	}
	expect_token(ts, TK_IDENTIFIER, "Expected for loop variable");
	Token iter1 = ts->token;
	read_next_token(ts);
	Token iter2 = { 0 };
	sno_Bool iter2_is_const = sno_FALSE;
	if (ts->token.type == TK_COMMA) {
		read_next_token(ts); // Skip ','
		if (ts->token.type == TK_CONST) {
			iter2_is_const = sno_TRUE;
			read_next_token(ts);
		}
		expect_token(ts, TK_IDENTIFIER, "Expected for loop variable");
		iter2 = ts->token;
		read_next_token(ts);
		is_numeric_for_loop = sno_FALSE;
	}
	// iter variables done
	sno_Bool inclusive = sno_FALSE;
	if (ts->token.type == TK_ASSIGN) {
		// Numeric for loop
		if (iter2.type == TK_IDENTIFIER) {
			syntax_error(
				ts,
				iter2.pos,
				"Cannot use two iterator variables in a numeric for loop"
			);
		}
		sno_assert(is_numeric_for_loop);
		read_next_token(ts);
		expression(ts); // Start
		expect_token(ts, TK_COMMA, "Expected a comma ','");
		read_next_token(ts);
		if (ts->token.type == TK_ASSIGN) {
			read_next_token(ts);
			inclusive = sno_TRUE;
		}
		expression(ts); // Stop
		if (ts->token.type == TK_COMMA) {
			read_next_token(ts);
			expression(ts); // Step
		} else {
			emit_number(ts, 1); // Step is 1 by default
		}
	} else if (ts->token.type == TK_IN) {
		// Container for loop
		if (iter2.type != TK_IDENTIFIER) {

		}
		is_numeric_for_loop = sno_FALSE;
		read_next_token(ts);
		expression(ts); // Thing to iterate
	} else {
		syntax_error_at_cur_token(
			ts, "Expected either an '=' or 'in' here"
		);
	}

	LocalSlot iter_local_id = try_declare_local_variable(
		ts, iter1, iter1_is_const
	);
	if (iter2.type != 0) {
		try_declare_local_variable(ts, iter2, iter2_is_const);
	}

	shift_sp(ts->cs, is_numeric_for_loop ? 1 : 3);
	PC start = emit_2(
		ts,
		for_pos,
		is_numeric_for_loop ?
			OP_START_NUMERIC_FOR_LOOP :
			OP_START_CONTAINER_FOR_LOOP,
		0
	);
	if (is_numeric_for_loop) {
		shift_sp(ts->cs, -1);
		emit_1(ts, iter1.pos, OP_SET_LOCAL, iter_local_id);
	} else {
		if (iter2.type != 0) {
			shift_sp(ts->cs, -2);
			emit_1(ts, iter2.pos, OP_SET_LOCAL, iter_local_id);
			emit_1(ts, iter1.pos, OP_SET_LOCAL, iter_local_id + 1);
		} else {
			shift_sp(ts->cs, -2);
			emit_0(ts, NO_POS, OP_POP);
			emit_1(ts, iter1.pos, OP_SET_LOCAL, iter_local_id);
		}
	}
	brace_block(ts, sno_TRUE);
	shift_sp(ts->cs, is_numeric_for_loop ? -3 : -2);
	PC end = emit_2(
		ts,
		NO_POS,
		is_numeric_for_loop ?
			OP_END_NUMERIC_FOR_LOOP :
			OP_END_CONTAINER_FOR_LOOP,
		0
	);


	uint16_t offset_out = (uint16_t)(end - start);
	uint16_t offset_back = (uint16_t)(end - start);
	if (is_numeric_for_loop) {
		offset_back++;
	}
	ts->cs->instructions.buffer[start + 1] = offset_out & 0xFF;
	ts->cs->instructions.buffer[start + 2] = offset_out >> 8;
	ts->cs->instructions.buffer[end + 1] = offset_back & 0xFF;
	ts->cs->instructions.buffer[end + 2] = offset_back >> 8;
	//set_jump_dst(ts, start, end + 1);
	//set_jump_dst(ts, end, start + (is_numeric_for_loop ? 0 : 1));

	deactivate_local_variables(ts->cs, iter_local_id);
}

static void break_statement(Tokenizer* ts) {
	read_next_token(ts);
	PC jump = emit_2(ts, NO_POS, OP_JMP, 0);
	pc_dyn_array_push(
		ts->main_state,
		&ts->cs->current_block->breaks_and_continues,
		&jump
	);
}

static void continue_statement(Tokenizer* ts) {
	read_next_token(ts);
	PC jump = emit_2(ts, NO_POS, OP_JMP_BACK, 0);
	pc_dyn_array_push(
		ts->main_state,
		&ts->cs->current_block->breaks_and_continues,
		&jump
	);
}

// declaration_stmt ::= declarator identifier
//                      { ',' [declarator] identifier }
//                      ( ( '=' expr_list_open ) | ';' )
static void declaration_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	sno_Bool is_const = ts->token.type == TK_CONST;
	read_next_token(ts);
	sno_Bool no_assignment = sno_FALSE;
	Token name_tokens[MAX_EXPR_PER_STMT];
	sno_Bool is_consts[MAX_EXPR_PER_STMT];
	size_t num_declarations = 0;
	SourceCodePos assign_pos = ts->token.pos;
	while (1) {
		if (ts->token.type != TK_IDENTIFIER) {
			syntax_error_at_cur_token(
				ts,
				"Expected a variable name"
			);
		}
		is_consts[num_declarations] = is_const;
		name_tokens[num_declarations] = ts->token;
		num_declarations++;
		if (num_declarations > MAX_EXPR_PER_STMT) {
			syntax_error_at_cur_token(
				ts,
				"Too many declarations"
			);
		}
		read_next_token(ts);
		if (ts->token.type == TK_TERMINATOR || ts->token.type == TK_RBRACE) {
			// Don't skip this token
			no_assignment = sno_TRUE;
			break;
		}
		if (ts->token.type == TK_ASSIGN) {
			assign_pos = ts->token.pos;
			read_next_token(ts);
			no_assignment = sno_FALSE;
			break;
		}
		if (ts->token.type != TK_COMMA) {
			syntax_error_at_cur_token(
				ts,
				"The only valid tokens here are ',' '=' or a line end"
			);
		}
		// It's a comma
		read_next_token(ts);
		if (ts->token.type == TK_VAR) {
			is_const = sno_FALSE;
			read_next_token(ts);
		} else if (ts->token.type == TK_CONST) {
			is_const = sno_TRUE;
			read_next_token(ts);
		}
	}

	if (no_assignment) {
		shift_sp(ts->cs, (int)num_declarations);
		for (size_t i = 0; i < num_declarations; i++) {
			emit_0(ts, NO_POS, OP_NONE);
		}
	} else {
		sno_assert(assign_pos != NO_POS);
		sno_assert(
			num_declarations >= 1 &&
			num_declarations <= MAX_EXPR_PER_STMT
		);
		sno_assert(ts->prev_token.type == TK_ASSIGN);
		int num_expressions = open_expression_list(ts, is_const);
		if (num_expressions > (int)num_declarations) {
			syntax_error(
				ts,
				assign_pos,
				"There %s %i item%s on the left but %i items on the right",
				num_declarations == 1 ? "is" : "are",
				(int)num_declarations,
				num_declarations == 1 ? "" : "s",
				num_expressions
			);
		}
		OpCode* last_op = &ts->cs->instructions.buffer[
			ts->cs->last_instruction_pc
		];
		if (*last_op == OP_CALL) {
			uint8_t retc = (uint8_t)(num_declarations - num_expressions + 1);
			sno_assert(retc >= 0 && retc <= MAX_EXPR_PER_STMT);
			shift_sp(ts->cs, retc);
			last_op[1] &= ~0b11110000;
			last_op[1] |= retc << 4;
		} else if (num_expressions != (int)num_declarations) {
			syntax_error(
				ts,
				assign_pos,
				"There are more expressions on the left than on the right"
			);
		}
	}
	sno_assert(num_declarations >= 1 && num_declarations <= MAX_EXPR_PER_STMT);
	shift_sp(ts->cs, -(int)num_declarations);
	for (int i = (int)num_declarations - 1; i >= 0; i--) {
		Token name_token = name_tokens[i];
		if (ts->cs->current_block->is_global) {
			emit_2(
				ts,
				name_token.pos,
				is_consts[i] ? OP_SET_NEW_CONST_GLOBAL : OP_SET_NEW_GLOBAL,
				add_string_constant(ts->cs, name_token.info.string)
			);
		} else {
			LocalSlot local_slot = try_declare_local_variable(
				ts, name_token, is_consts[i]
			);
			emit_1(ts, name_token.pos, OP_SET_LOCAL, local_slot);
		}
	}
}

static void function_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	sno_assert(ts->token.type == TK_FUNCTION);
	read_next_token(ts);
	expect_token(ts, TK_IDENTIFIER, "Expected a function name");
	Token name_token = ts->token;
	read_next_token(ts);
	function(ts, name_token.info.string);
	shift_sp(ts->cs, -1);
	emit_2(
		ts,
		name_token.pos,
		OP_SET_NEW_CONST_GLOBAL,
		add_string_constant(ts->cs, name_token.info.string)
	);
}

static void multiple_assignment_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	SourceCodePos assign_pos;
	Token identifer_tokens[MAX_EXPR_PER_STMT];
	int num_identifiers = 0;
	while (1) {
		sno_assert(ts->token.type == TK_IDENTIFIER);
		identifer_tokens[num_identifiers++] = ts->token;
		read_next_token(ts);
		if (ts->token.type == TK_COMMA) {
			read_next_token(ts);
			expect_token(
				ts,
				TK_IDENTIFIER,
				"Expected another variable name after the comma ','"
			);
			continue;
		} else if (ts->token.type == TK_ASSIGN) {
			assign_pos = ts->token.pos;
			break;
		} else if (token_is_assignment(ts->token.type)) {
			syntax_error_at_cur_token(
				ts,
				"Assign ops are not allowed with multiple expressions"
			);
		} else {
			syntax_error_at_cur_token(
				ts,
				"Expected either a comma ',' or assignment '='"
			);
		}
	}
	sno_assert(ts->token.type == TK_ASSIGN);
	read_next_token(ts);
	int num_expressions = open_expression_list(ts, sno_FALSE);
	if (num_expressions > num_identifiers) {
		syntax_error(
			ts,
			assign_pos,
			"There are more expressions on the right than on the left"
		);
	}
	OpCode* last_op = &ts->cs->instructions.buffer[ts->cs->last_instruction_pc];
	if (*last_op == OP_CALL) {
		last_op[1] &= ~0b11110000;
		last_op[1] |= (num_identifiers - num_expressions + 1) << 4;
		shift_sp(ts->cs, num_identifiers - num_expressions + 1);
	} else if (num_expressions != num_identifiers) {
		syntax_error(
			ts,
			assign_pos,
			"There are more expressions on the left than on the right"
		);
	}
	for (int i = num_identifiers - 1; i >= 0; i--) {
		identifier(ts, identifer_tokens[i], sno_TRUE);
	}
}

// In REPL mode, this may return true if the expression statement is the first
// and only statement in the global scope, and it's an expression without any
// assignment, or a simple call
// Basically, if this returns true, then this is a REPL expression
// Then it must be the only statement in the source code
static void expression_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	if (ts->next_token_is_comma) {
		// Multiple assignments
		multiple_assignment_statement(ts);
		return;
	}
	// Read the lhs
	//SourceCodePos pos = ts->token.pos;
	expression(ts);
	OpCode last_op = ts->cs->instructions.buffer[ts->cs->last_instruction_pc];
	if (last_op == OP_CALL) {
		if (ts->token.type != TK_TERMINATOR && ts->token.type != TK_RBRACE) {
			// This isn't necessary right?
			// If a statement is just a call then that should be solved by the lhs check later?
			syntax_error(
				ts,
				ts->prev_token.pos,
				"Expected the call to be the last thing in this statement"
			);
		}
		ts->cs->instructions.buffer[ts->cs->last_instruction_pc + 1] &=
			0b00001111; // Set retc to 0
		shift_sp(ts->cs, -1); // Remove the return value
		return;
	}
	if (ts->token.type == TK_COMMA) {
		syntax_error_at_cur_token(
			ts,
			"Multiple assignments only work on simple identifiers"
		);
	}

	if (!token_is_assignment(ts->token.type)) {
		if (ts->cs->is_repl) {
			emit_0(ts, NO_POS, OP_POP);
			shift_sp(ts->cs, -1);
			return;
		} else {
			syntax_error_at_cur_token(
				ts,
				"Expected an assignment"
			);
		}
	}
	SourceCodePos assign_pos = ts->token.pos;
	BinOp assign_op = ts->token.type - TK_ASSIGN - 1;
	read_next_token(ts);
	if (!is_lvalue(last_op)) {
		syntax_error(
			ts,
			assign_pos,
			"Left expression is not assignable"
		);
	}

	// Copy the last instruction for later
	uint8_t last_instruction[3];
	const OpCodeInfo* last_op_info = &opcode_info[last_op];
	SourceCodePos get_pos = NO_POS;
	if (last_op_info->has_pos) {
		get_pos = ts->cs->instruction_pos.buffer[
			ts->cs->instruction_pos.count - 1
		];
		sno_assert(get_pos != NO_POS);
		ts->cs->instruction_pos.count--;
	}
	memcpy(
		last_instruction,
		&ts->cs->instructions.buffer[ts->cs->last_instruction_pc],
		last_op_info->length
	);
	ts->cs->instructions.count -= last_op_info->length; // Remove get
	shift_sp(ts->cs, -last_op_info->sp_shift);
	
	if (assign_op == NOT_BINOP) {
		expression(ts);
	} else {
		if (last_op == OP_GET_FIELD) {
			shift_sp(ts->cs, 1);
			emit_0(ts, NO_POS, OP_COPY_1);
		} else if (last_op == OP_GET_INDEX) {
			shift_sp(ts->cs, 2);
			emit_0(ts, NO_POS, OP_COPY_2);
		}
		shift_sp(ts->cs, last_op_info->sp_shift);
		emit_variable_length(
			ts, get_pos, last_instruction, last_op_info->length
		);
		expression(ts);
		shift_sp(ts->cs, -1);
		emit_0(ts, assign_pos, OP_ADD + (OpCode)assign_op);
	}
	// Put the last instruction back as a SET instruction
	// Careful so as to not set a constant local variable
	if (last_instruction[0] == OP_GET_LOCAL) {
		LocalID id = ts->cs->active_local_vars[last_instruction[1]];
		LocalVar* local_var = &ts->cs->local_vars.buffer[id];
		if (local_var->is_const) {
			syntax_error(ts, get_pos, "This variable was declared constant");
		}
	}
	last_instruction[0]++;
	const OpCodeInfo* set_op_info = &opcode_info[last_instruction[0]];
	shift_sp(ts->cs, set_op_info->sp_shift);
	emit_variable_length(
		ts,
		set_op_info->has_pos ? get_pos : NO_POS,
		last_instruction,
		set_op_info->length
	);
}

// return_stmt ::= 'return' expr_list_open
static void return_statement(Tokenizer* ts) {
	sno_assert_ptr(ts);
	sno_assert(ts->token.type == TK_RETURN);
	read_next_token(ts);
	int num_returns;
	if (ts->token.type == TK_TERMINATOR || ts->token.type == TK_RBRACE) {
		// No returns
		num_returns = 0;
	} else {
		num_returns = open_expression_list(ts, sno_FALSE);
	}
	sno_assert(num_returns >= 0 && num_returns <= MAX_EXPR_PER_STMT);
	shift_sp(ts->cs, -num_returns);
	emit_1(ts, NO_POS, OP_RETURN, (uint8_t)num_returns);
}

// Returns true if it's a break, continue or return statement
// These make all following statements unreachable
static sno_Bool statement(Tokenizer* ts) {
	sno_assert_ptr(ts);

	ts->cs->num_statements++;
	switch (ts->token.type) {
	case TK_IF:
		if_statement(ts);
		return sno_FALSE;
	case TK_WHILE:
		while_statement(ts);
		return sno_FALSE;
	case TK_FOR:
		for_statement(ts);
		return sno_FALSE;
	case TK_BREAK:
		break_statement(ts);
		return sno_TRUE;
	case TK_CONTINUE:
		continue_statement(ts);
		return sno_TRUE;
	case TK_RETURN:
		return_statement(ts);
		return sno_TRUE;
	case TK_VAR:
	case TK_CONST:
		declaration_statement(ts);
		return sno_FALSE;
	case TK_FUNCTION:
		function_statement(ts);
		return sno_FALSE;
	default:
		expression_statement(ts);
		return sno_FALSE;
	/*default:
		syntax_error_at_cur_token(
			ts,
			"Unexpected token at the start of a statement"
		);
		break;*/
	}
}



// Returns weather the last statement of the block was a return statement
static sno_Bool block(Tokenizer* ts, sno_Bool is_loop, sno_Bool is_global) {
	sno_assert_ptr(ts);
	sno_assert(!(is_loop && is_global));
	Block block;
	enter_block(ts->cs, &block, is_loop, is_global);
	sno_Bool must_be_final = sno_FALSE;
	sno_Bool last_stmt_is_return = sno_FALSE;
	SourceCodePos prev_stmt_pos = NO_POS;
	while (1) {
		if (ts->token.type == TK_EOF || ts->token.type == TK_RBRACE) {
			break;
		}
		if (must_be_final) {
			sno_assert_msg(
				prev_stmt_pos != NO_POS,
				"The previous statement should obviously have a pos"
			);
			syntax_error(
				ts, prev_stmt_pos, "There is unreachable code after this statement"
			);
		}
		prev_stmt_pos = ts->token.pos;
		last_stmt_is_return = ts->token.type == TK_RETURN;
		must_be_final = statement(ts);
		if (ts->token.type != TK_TERMINATOR) {
			if (ts->token.type == TK_RBRACE) {
				break;
			}
			syntax_error_at_cur_token(ts, "Statement didn't end properly lol");
		}
		read_next_token(ts);
	}
	exit_block(ts->cs);
	return last_stmt_is_return;
}

// Returns weather the last statement of the block was a return statement
static sno_Bool brace_block(Tokenizer* ts, sno_Bool is_loop) {
	sno_assert_ptr(ts);
	SourceCodePos opening_brace_pos = ts->token.pos;
	if (ts->token.type != TK_LBRACE) {
		syntax_error(
			ts,
			ts->prev_token.pos,
			"Expected the opening brace '{' of a block here"
		);
	}
	read_next_token(ts); // Skip '{'
	sno_Bool last_stmt_is_return = block(ts, is_loop, sno_FALSE);
	if (ts->token.type != TK_RBRACE) {
		syntax_error(
			ts,
			opening_brace_pos,
			"This block is missing its closing brace '}'"
		);
	}
	read_next_token(ts);
	return last_stmt_is_return;
}



static Bytecode* parse_global_scope(Tokenizer* ts, sno_Bool repl) {
	sno_assert_ptr(ts);
	read_first_token(ts);

	Compiler cs = { 0 };
	init_function_compiler(ts, &cs, ts->source_code_name, repl);
	
	sno_Bool last_stmt_is_return = block(ts, sno_FALSE, sno_TRUE);
	if (ts->token.type != TK_EOF) {
		//sno_unreachable;
		syntax_error(
			ts,
			(uint32_t)(ts->source_code->length - 1),
			"Global scope ended early here"
		);
	}
	if (!last_stmt_is_return && repl && cs.num_statements == 1) {
		// This could be a REPL print statement
		OpCode* last_op =
			&ts->cs->instructions.buffer[ts->cs->last_instruction_pc];
		if (*last_op == OP_CALL) {
			*last_op = OP_REPL_CALL;
			shift_sp(ts->cs, 16);
		} else if (*last_op == OP_POP) {
			*last_op = OP_REPL_HALT;
		} else {
			emit_1(ts, NO_POS, OP_RETURN, 0);
		}
	} else if (!last_stmt_is_return) {
		emit_1(ts, NO_POS, OP_RETURN, 0);
	}

	Bytecode* bytecode = free_function_compiler(ts, &cs);

	return bytecode;
}

Bytecode* compile_source_code(
	sno_State* state,
	IString* source_code_name,
	IString* source_code,
	sno_Bool repl
) {
	sno_assert_ptr(state);
	sno_assert_ptr(source_code_name);
	sno_assert_ptr(source_code);

	sno_Bool success = sno_TRUE;
	Bytecode* bytecode = NULL;
	ExceptionJump exception_jump;
	exception_jump.prev = state->exception_jump;
	state->exception_jump = &exception_jump;
	if (setjmp(exception_jump.buf) == 0) {
		Tokenizer ts = { 0 };
		ts.main_state = state;
		ts.source_code_name = source_code_name;
		ts.source_code = source_code;
		ts.source_code_end = istring_chars(source_code) + source_code->length;
		ts.cur_char = istring_chars(source_code);
		ts.token_start = istring_chars(source_code);
		ts.cs = NULL;

		bytecode = parse_global_scope(&ts, repl);
	} else {
		success = sno_FALSE;
	}
	state->exception_jump = state->exception_jump->prev;

#ifdef DEBUG_PRINT_PARSER
	print_bytecode(bytecode);
#endif

	return bytecode;
}
