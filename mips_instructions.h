#ifndef MIPS_INSTRUCTIONS_H_
#define MIPS_INSTRUCTIONS_H_

#include "ap_int.h"
#include <stdint.h>

union MIPS_Instruction{
	uint32_t binary;

	struct{
		uint32_t funct : 6;
		uint32_t shamt : 5;
		uint32_t rd    : 5;
		uint32_t rt    : 5;
		uint32_t rs    : 5;
		uint32_t op    : 6;
	} r_type;

	struct{
		uint32_t imm   : 16;
		uint32_t rt    : 5;
		uint32_t rs    : 5;
		uint32_t op    : 6;
	} i_type;

	struct{
		uint32_t addr  : 26;
		uint32_t op    : 6;
	} j_type;
};


#endif
