#include "cpu.h"
#include "control.h"
#include "alu.h"

void cpu(word_t inst_mem[1024], word_t data_mem[1024]){
	static word_t pc = 0;
	static word_t reg_file[32] = {0};

//	LOOP:while(1){
	LOOP:for(int i = 0; i < 1000; i++){
		#ifndef __SYNTHESIS__
			printf("==============\r\n");
			printf("New Iteration\r\n");
			printf("==============\r\n");
		#endif
		// IF Stage
		MIPS_Instruction inst;
		word_t pc_next;
		instruction_fetch_stage(inst_mem, pc, pc_next, inst);
		#ifndef __SYNTHESIS__
			printf("---------- instruction_fetch_stage done ----------\r\n");
			printf("pc = %d, pc_next = %d\r\n", pc, pc_next);
			printf("rtype format: op=0x%x, rs=%d, rt=%d, rd=%d, shamt=0x%x, func=0x%x\r\n",
					inst.r_type.op, inst.r_type.rs, inst.r_type.rt, inst.r_type.rd, inst.r_type.shamt, inst.r_type.funct);
			printf("itype format: op=0x%x, rs=%d, rt=%d, imm=0x%x\r\n",
					inst.r_type.op, inst.r_type.rs, inst.r_type.rt, inst.i_type.imm);
			printf("jtype format: op=0x%x, addr=0x%x\r\n",
					inst.r_type.op, inst.j_type.addr);
		#endif

		// ID Stage
		ControlSignals ctrl;
		word_t rs_data;
		word_t rt_data;
		word_t imm_ext;
		word_t j_addr_ext;

		instruction_decode_stage(
				reg_file,
				pc_next,
				inst,
				ctrl,
				rs_data,
				rt_data,
				imm_ext,
				j_addr_ext
		);
		#ifndef __SYNTHESIS__
			printf("---------- instruction_decode_stage done ----------\r\n");
			printf("rs_data = 0x%x, rt_data = 0x%x, imm_ext = 0x%x, j_addr_ext = 0x%x\r\n", (uint32_t) rs_data, (uint32_t) rt_data, (uint32_t) imm_ext, (uint32_t) j_addr_ext);
			printf("ctrl.reg_dst = 0x%x, "
					"ctrl.reg_write = 0x%x, "
					"ctrl.alu_src = 0x%x, "
					"ctrl.mem_read = 0x%x, "
					"ctrl.mem_write = 0x%x, "
					"ctrl.mem_to_reg = 0x%x, "
					"ctrl.branch = 0x%x, "
					"ctrl.alu_op = 0x%x\r\n",
					(uint32_t) ctrl.reg_dst,
					(uint32_t) ctrl.reg_write,
					(uint32_t) ctrl.alu_src,
					(uint32_t) ctrl.mem_read,
					(uint32_t) ctrl.mem_write,
					(uint32_t) ctrl.mem_to_reg,
					(uint32_t) ctrl.branch,
					(uint32_t) ctrl.alu_op
			);
		#endif

		// EX Stage
		word_t alu_result;
		ap_uint<1> Zero;
		word_t branch_addr;
		execute_stage(
				pc_next,
				inst.r_type.funct,
				inst.r_type.shamt,
				ctrl.alu_op,
				ctrl.alu_src,
				rs_data,
				rt_data,
				imm_ext,
				alu_result,
				Zero,
				branch_addr
		);
		#ifndef __SYNTHESIS__
			printf("---------- execute_stage done ----------\r\n");
			printf("alu_result = 0x%x, Zero = 0x%x, branch_addr = 0x%x\r\n", (uint32_t) alu_result, (uint32_t) Zero, (uint32_t) branch_addr);
		#endif

		// MEM Stage
		word_t mem_data;
		memory_access_stage(
				data_mem,
				alu_result,
				rt_data,
				pc_next,
				branch_addr,
				j_addr_ext,
				Zero,
				ctrl.mem_read,
				ctrl.mem_write,
				ctrl.branch,
				ctrl.jump,
				mem_data,
				pc
		);
		#ifndef __SYNTHESIS__
			printf("---------- memory_access_stage done ----------\r\n");
			printf("mem_data = 0x%x, pc = 0x%x\r\n", (uint32_t) mem_data, (uint32_t) pc);
		#endif

		// WB Stage
		write_back_stage(
				reg_file,
				alu_result,
				mem_data,
				inst.r_type.rd,
				inst.i_type.rt,
				ctrl.mem_to_reg,
				ctrl.reg_write,
				ctrl.reg_dst
		);
		#ifndef __SYNTHESIS__
			printf("---------- write_back_stage done ----------\r\n");
		#endif

		// FOR TB
//		if (inst.binary == 0x0000000C) {
//		    if (reg_file[2] == 10) {
//		        #ifndef __SYNTHESIS__
//		            printf("CPU Halted by Syscall 10 (Exit).\n");
//		        #endif
//		        break;
//		    }
//		}
	}
}

void instruction_fetch_stage(
		word_t inst_mem[1024],
		word_t pc,
		word_t &pc_next,
		MIPS_Instruction &inst
){
	inst.binary = inst_mem[pc >> 2];
	pc_next = pc + 4;
}

void instruction_decode_stage(
		word_t reg_file[32],
		word_t pc_next,
		MIPS_Instruction inst,
		ControlSignals &ctrl,
		word_t &rs_data,
		word_t &rt_data,
		word_t &imm_ext,
		word_t &j_addr_ext
){
	// Instruction Split
	op_t op = inst.r_type.op;
	reg_addr_t rs = inst.r_type.rs;
	reg_addr_t rt = inst.r_type.rt;
	ap_uint<16> imm = inst.i_type.imm;
	ap_uint<26> j_addr = inst.j_type.addr;

	// Decode
	main_controller(op, ctrl);

	// Register Fetch
	rs_data = reg_file[rs];
	rt_data = reg_file[rt];

	// Sign Extend
	imm_ext = (ap_int<16>) imm;

	// Jump Addr
//	j_addr_ext = ((ap_uint<28>)j_addr << 2) | (pc_next & 0xF0000000);
	j_addr_ext(31, 28) = pc_next(31, 28);
	j_addr_ext(27, 2)  = j_addr;
	j_addr_ext(1, 0) = 0;
}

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
){
	ALUControlSignals alu_ctrl;
	alu_controller(funct, alu_op, alu_ctrl);
	branch_addr = next_pc + (imm_ext << 2);
	word_t src_1 = alu_ctrl.is_shift ? (word_t) shamt : rs_data;
	word_t src_2 = alu_src ? imm_ext : rt_data;
	alu(src_1, src_2, alu_ctrl.alu_op_control, alu_result, Zero);
}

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
){
	pc = jump ? j_addr_ext :((Zero & branch) ? branch_addr : pc_next);
	mem_data = mem_read ? data_mem[addr >> 2] : (word_t) 0;
	if(mem_write){
		data_mem[addr >> 2] = write_data;
	}
}

void write_back_stage(
		word_t reg_file[32],
		word_t alu_result,
		word_t mem_data,
		reg_addr_t r_type_dest,
		reg_addr_t i_type_dest,
		ap_uint<1> mem_to_reg,
		ap_uint<1> reg_write,
		ap_uint<1> reg_dst
){
	word_t write_data = mem_to_reg ? mem_data : alu_result;
	reg_addr_t dest_reg = reg_dst ? r_type_dest : i_type_dest;
	if(reg_write && dest_reg != 0){
		reg_file[dest_reg] = write_data;
	}
}
