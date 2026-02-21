#ifndef TYPES_H_
#define TYPES_H_

#include "ap_int.h"
#include "mips_instructions.h"

typedef ap_uint<32> word_t;
typedef ap_uint<5> reg_addr_t;
typedef ap_uint<6> op_t;

struct ControlSignals{
    ap_uint<1> reg_write;
    ap_uint<1> reg_dst;
    ap_uint<1> alu_src;
    ap_uint<1> mem_read;
    ap_uint<1> mem_write;
    ap_uint<1> mem_to_reg;
    ap_uint<1> branch;
    ap_uint<1> jump;
    ap_uint<2> alu_op;
};

struct ALUControlSignals{
	ap_uint<4> alu_op_control;
    ap_uint<1> is_shift;
};

struct ForwardingSignals{
	ap_uint<2> forward_a;
	ap_uint<2> forward_b;
	ap_uint<1> forward_sw_lw;
	ap_uint<2> forward_c;
	ap_uint<2> forward_d;
};

struct HazardDetectionSignals{
	ap_uint<1> pc_hold;
	ap_uint<1> if_buf_hold;
	ap_uint<1> if_id_hold;
	ap_uint<1> if_buf_flush;
	ap_uint<1> if_id_flush;
	ap_uint<1> if_is_jump;
	ap_uint<1> id_branch_stall;
//	ap_uint<1> id_ex_hold;
//	ap_uint<1> ex_mem_hold;
//	ap_uint<1> mem_buf_hold;
//	ap_uint<1> mem_wb_hold;
	ap_uint<1> id_ex_stall;
};

#endif
