#ifndef PIPELINE_REGISTER_H_
#define PIPELINE_REGISTER_H_

#include "types.h"

struct EX_Ctrl{
	ap_uint<2> alu_op;
	ap_uint<1> alu_src;
	ap_uint<1> reg_dst;
};

struct MEM_Ctrl{
	ap_uint<1> mem_read;
	ap_uint<1> mem_write;
	ap_uint<1> mem_to_reg;
	ap_uint<1> branch;
	ap_uint<1> jump;
};

struct WB_Ctrl{
	ap_uint<1> reg_write;
};


// PIPELINE REGISTERS
struct IF_Buffer{
	MIPS_Instruction inst;
	word_t pc_next;
};

struct IF_ID_reg{
	word_t pc_next;
	MIPS_Instruction inst;
};

struct ID_EX_reg{
	ap_uint<6> funct;
	ap_uint<5> shamt;
	word_t rs_data;
	word_t rt_data;
	word_t imm_ext;
	reg_addr_t rs;
	reg_addr_t r_type_dest;
	reg_addr_t i_type_dest;

	EX_Ctrl ex_ctrl;
	MEM_Ctrl mem_ctrl;
	WB_Ctrl wb_ctrl;
};

struct EX_MEM_reg{
	word_t alu_result;
	word_t write_data;
	ap_uint<1> Zero;
	reg_addr_t reg_dest;

	MEM_Ctrl mem_ctrl;
	WB_Ctrl wb_ctrl;
};

struct MEM_Buffer{
	word_t alu_result;
	word_t mem_data;
	word_t write_data;
	ap_uint<1> Zero;
	reg_addr_t reg_dest;

	MEM_Ctrl mem_ctrl;
	WB_Ctrl wb_ctrl;
};

struct MEM_WB_reg{
	word_t reg_write_data;
	reg_addr_t reg_dest;
	WB_Ctrl wb_ctrl;
};

#endif
