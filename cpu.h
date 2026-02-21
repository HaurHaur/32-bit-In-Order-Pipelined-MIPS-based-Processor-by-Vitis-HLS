#ifndef CPU_H_
#define CPU_H_

#include "types.h"

void cpu(word_t inst_mem[1024], word_t data_mem[1024]);
void instruction_fetch_stage(
		word_t inst_mem[1024],
		word_t pc,
		word_t &pc_next,
		MIPS_Instruction &inst
);
void instruction_decode_stage(
		word_t reg_file[32],
		word_t pc_next,
		MIPS_Instruction inst,
		ControlSignals &ctrl,
		word_t &rs_data,
		word_t &rt_data,
		word_t &imm_ext,
		word_t &j_addr_ext
);
void execute_stage(
		word_t next_pc,
		ap_uint<6> funct,
		ap_uint<5> shamt,
		ap_uint<2> alu_op,
		ap_uint<1> alu_src,
		word_t rs_data,
		word_t rt_data,
		word_t imm_ext,
		word_t &alu_result,
		ap_uint<1> &Zero,
		word_t &branch_addr
);
void memory_access_stage(
		word_t data_mem[1024],
		word_t addr,
		word_t write_data,
		word_t pc_next,
		word_t branch_addr,
		word_t j_addr_ext,
		ap_uint<1> Zero,
		ap_uint<1> mem_read,
		ap_uint<1> mem_write,
		ap_uint<1> branch,
		ap_uint<1> jump,
		word_t &mem_data,
		word_t &pc
);
void write_back_stage(
		word_t reg_file[32],
		word_t alu_result,
		word_t mem_data,
		reg_addr_t r_type_dest,
		reg_addr_t i_type_dest,
		ap_uint<1> mem_to_reg,
		ap_uint<1> reg_write,
		ap_uint<1> reg_dst
);

#endif

