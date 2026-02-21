#ifndef ALU_H_
#define ALU_H_

#include "types.h"

void alu(
		word_t src_1,
		word_t src_2,
		ap_uint<4> alu_op,
		word_t &alu_result,
		ap_uint<1> &Zero
);

#endif
