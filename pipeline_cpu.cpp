#include "pipeline_cpu.h"
#include "control.h"
#include "alu.h"

void pipeline_cpu(word_t inst_mem[1500], word_t data_mem[1024], word_t num_of_iterations){
	static word_t pc = 0;
	static word_t reg_file[32] = {0};
	static IF_Buffer if_buf = {0};
	static IF_ID_reg if_id = {0};
	static ID_EX_reg id_ex = {0};
	static MEM_Buffer mem_buf = {0};
	static EX_MEM_reg ex_mem = {0};
	static MEM_WB_reg mem_wb = {0};

	word_t cnt = num_of_iterations;

//	PIPELINE_LOOP:while(1){
	PIPELINE_LOOP:for(int i = 0; i < cnt; i++){

		// Forwarding Unit
		ForwardingSignals forwarding_ctrl = {0};
		word_t memr_forwarding_data = 0;
		word_t mem_forwarding_data = 0;
		word_t wb_forwarding_data = 0;
		word_t mem_forwarding_data_sw = 0;
		word_t if_j_addr_ext = 0;
		ap_uint<1> id_branch_taken = 0;
		word_t id_branch_addr = 0;
		forwarding_unit(
				if_id.inst.r_type.rs,
				if_id.inst.r_type.rt,
				id_ex.rs,
				id_ex.i_type_dest,
				ex_mem.reg_dest,
				mem_buf.reg_dest,
				mem_wb.reg_dest,
				ex_mem.alu_result,
				mem_buf.alu_result,
				ex_mem.wb_ctrl.reg_write,
				mem_buf.wb_ctrl.reg_write,
				mem_wb.wb_ctrl.reg_write,
				ex_mem.mem_ctrl.mem_read,
				mem_buf.mem_ctrl.mem_write,
				forwarding_ctrl
		);

		// Hazard Detection Unit
		HazardDetectionSignals hazard_detection_ctrl = {0};
		hazard_detection_unit(
			if_buf.inst.r_type.op,
			if_id.inst.r_type.op,
			if_id.inst.r_type.rs,
			if_id.inst.r_type.rt,
			id_ex.i_type_dest,
			id_ex.r_type_dest,
			ex_mem.reg_dest,
			id_ex.wb_ctrl.reg_write,
			id_ex.ex_ctrl.reg_dst,
			id_ex.mem_ctrl.mem_read,
			ex_mem.mem_ctrl.mem_read,
			hazard_detection_ctrl
		);

		#ifndef __SYNTHESIS__
		printf("\n==================== Cycle %02d | PC: 0x%08x ====================\n", i, (unsigned int)pc);
		if (hazard_detection_ctrl.id_ex_stall) printf("[!] STALL DETECTED - Inserting Bubble\n");
		printf("[FWD] rs(%2d): MUX_A=%d | rt(%2d): MUX_B=%d | forward_c=%d | forward_d=%d\n",
				(int)id_ex.rs, (int)forwarding_ctrl.forward_a, (int)id_ex.i_type_dest, (int)forwarding_ctrl.forward_b, (int)forwarding_ctrl.forward_c, (int)forwarding_ctrl.forward_d);
		#endif

		// WB Stage
		pipeline_write_back_stage(mem_wb, wb_forwarding_data, reg_file);

		// MEM Stage
		pipeline_memory_access_stage(mem_buf, mem_wb, mem_forwarding_data, mem_forwarding_data_sw, data_mem, pc);

		// MEMR Stage
		pipeline_memory_access_read_stage(ex_mem, mem_buf, forwarding_ctrl, mem_forwarding_data_sw, memr_forwarding_data, data_mem);

		// EX Stage
		pipeline_execute_stage(id_ex, ex_mem, forwarding_ctrl, memr_forwarding_data, mem_forwarding_data, wb_forwarding_data, data_mem);

		// ID Stage
		pipeline_instruction_decode_stage(if_id, id_ex, forwarding_ctrl, memr_forwarding_data, mem_forwarding_data, id_branch_taken, id_branch_addr, hazard_detection_ctrl, reg_file);

		//IF Stage
		pipeline_instruction_fetch_stage(if_buf, if_id, hazard_detection_ctrl, id_branch_taken, if_j_addr_ext, pc);

		//IFR Stage
		pipeline_instruction_fetch_read_stage(if_buf, hazard_detection_ctrl, if_j_addr_ext, id_branch_taken, id_branch_addr, inst_mem, pc);
	}
}

void pipeline_instruction_fetch_read_stage(
		IF_Buffer &if_buf,
		HazardDetectionSignals hazard_detection_ctrl,
		word_t if_j_addr_ext,
		ap_uint<1> id_branch_taken,
		word_t id_branch_addr,
		word_t inst_mem[1024],
		word_t &pc
){
	#ifndef __SYNTHESIS__
	// 預先計算下一拍的 PC 預測值，方便 Debug 觀察
	unsigned int next_pc_val = (unsigned int)pc;
	const char* stage_status = "";

	if (id_branch_taken) {
		next_pc_val = (unsigned int)id_branch_addr;
		stage_status = "[BRANCH TAKEN]";
	} else if (hazard_detection_ctrl.if_is_jump) {
		next_pc_val = (unsigned int)if_j_addr_ext;
		stage_status = "[JUMP]";
	} else if (hazard_detection_ctrl.pc_hold) {
		next_pc_val = (unsigned int)pc;
		stage_status = "[PC HOLD]";
	} else {
		next_pc_val = (unsigned int)pc + 4;
	}

	// 保持原風格，但加入 Instruction 與更詳細的狀態指示
	printf("[IFR] PC: 0x%08x | Inst: 0x%08x | Next_PC: 0x%08x %s%s\n",
			(unsigned int)pc,
			(unsigned int)inst_mem[pc >> 2],
			next_pc_val,
			stage_status,
			hazard_detection_ctrl.if_buf_flush ? " (FLUSH)" : "");
	#endif

	if(hazard_detection_ctrl.if_buf_flush){
		if_buf.inst.binary = 0;
		if_buf.pc_next = 0;
	}
	else if(!hazard_detection_ctrl.if_buf_hold){
		if_buf.inst.binary = inst_mem[pc >> 2];
		if_buf.pc_next = pc + 4;
	}

	if(id_branch_taken){
			pc = id_branch_addr;
			// flush if_buf
			if_buf.inst.binary = 0;
			if_buf.pc_next = 0;
	}
	else if(hazard_detection_ctrl.if_is_jump){
		pc = if_j_addr_ext;
	}
	else if(!hazard_detection_ctrl.pc_hold){
		pc = pc + 4;
	}
}

void pipeline_instruction_fetch_stage(
		IF_Buffer if_buf,
		IF_ID_reg &if_id,
		HazardDetectionSignals hazard_detection_ctrl,
		word_t id_branch_taken,
		word_t &if_j_addr_ext,
		word_t &pc
){
	if(id_branch_taken){
		if_id.inst.binary = 0;
		if_id.pc_next = 0;
	}
	else if(!hazard_detection_ctrl.if_id_hold){
		if_id.inst.binary = if_buf.inst.binary;
		if_id.pc_next = if_buf.pc_next;
	}

	// Jump Addr
	ap_uint<26> j_addr = if_buf.inst.j_type.addr;
	if_j_addr_ext(31, 28) = if_buf.pc_next(31, 28);
	if_j_addr_ext(27, 2)  = j_addr;
	if_j_addr_ext(1, 0) = 0;

	#ifndef __SYNTHESIS__
	// 判斷當前 if_id 暫存器的動作狀態
	const char* action = "";
	if (id_branch_taken) {
		action = "[FLUSH]";
	} else if (hazard_detection_ctrl.if_id_hold) {
		action = "[HOLD]";
	} else {
		action = "[UPDATE]";
	}

	// 保持 [IF ] 風格，並加入 J_Addr 以便追蹤 Jump 邏輯是否正確
	printf("[IF ] %-8s | Inst: 0x%08x | PC_Next: 0x%08x | J_Addr: 0x%08x\n",
			action,
			(unsigned int)if_id.inst.binary,
			(unsigned int)if_id.pc_next,
			(unsigned int)if_j_addr_ext);
	#endif
}

void pipeline_instruction_decode_stage(
		IF_ID_reg if_id,
		ID_EX_reg &id_ex,
		ForwardingSignals forwarding_ctrl,
		word_t memr_forwarding_data,
		word_t mem_forwarding_data,
		ap_uint<1> &id_branch_taken,
		word_t &id_branch_addr,
		HazardDetectionSignals hazard_detection_ctrl,
		word_t reg_file[32]
){
	// Instruction Split
	op_t op = if_id.inst.r_type.op;
	reg_addr_t rs = if_id.inst.r_type.rs;
	reg_addr_t rt = if_id.inst.r_type.rt;
	ap_uint<16> imm = if_id.inst.i_type.imm;
	ap_uint<26> j_addr = if_id.inst.j_type.addr;

	// Decode
	ControlSignals ctrl;
	main_controller(op, ctrl);

	// Register Fetch
	word_t rs_data, rt_data;
	switch(forwarding_ctrl.forward_c){
	case 0b01: rs_data = memr_forwarding_data; break;
	case 0b10: rs_data = mem_forwarding_data; break;
	default: rs_data = reg_file[rs];
	}

	switch(forwarding_ctrl.forward_d){
	case 0b01: rt_data = memr_forwarding_data; break;
	case 0b10: rt_data = mem_forwarding_data; break;
	default: rt_data = reg_file[rt];
	}

	id_ex.rs_data = rs_data;
	id_ex.rt_data = rt_data;

	if(ctrl.branch && (rs_data == rt_data) && !hazard_detection_ctrl.id_branch_stall)
		id_branch_taken = 1;
	else
		id_branch_taken = 0;

	// Sign Extend
	word_t imm_ext;
	imm_ext = (ap_int<16>) imm;
	id_ex.imm_ext = imm_ext;
	id_branch_addr = if_id.pc_next + (imm_ext << 2);

	id_ex.rs = if_id.inst.r_type.rs;
	id_ex.r_type_dest = if_id.inst.r_type.rd;
	id_ex.i_type_dest = if_id.inst.i_type.rt;
	id_ex.funct = if_id.inst.r_type.funct;
	id_ex.shamt = if_id.inst.r_type.shamt;

	if(!hazard_detection_ctrl.id_ex_stall){
		id_ex.ex_ctrl.alu_op = ctrl.alu_op;
		id_ex.ex_ctrl.alu_src = ctrl.alu_src;
		id_ex.ex_ctrl.reg_dst = ctrl.reg_dst;
		id_ex.mem_ctrl.mem_read = ctrl.mem_read;
		id_ex.mem_ctrl.mem_write = ctrl.mem_write;
		id_ex.mem_ctrl.mem_to_reg = ctrl.mem_to_reg;
		id_ex.mem_ctrl.branch = ctrl.branch;
		id_ex.mem_ctrl.jump = ctrl.jump;
		id_ex.wb_ctrl.reg_write = ctrl.reg_write;
	}

	else{
		id_ex.ex_ctrl = {0};
		id_ex.mem_ctrl = {0};
		id_ex.wb_ctrl = {0};
	}


	#ifndef __SYNTHESIS__
	// 判斷資料來源（用於 Debug 轉發邏輯）
	const char* rs_src = (forwarding_ctrl.forward_c == 0b01) ? "MEM_FWD" : (forwarding_ctrl.forward_c == 0b10 ? "WB_FWD " : "REGFILE");
	const char* rt_src = (forwarding_ctrl.forward_d == 0b01) ? "MEM_FWD" : (forwarding_ctrl.forward_d == 0b10 ? "WB_FWD " : "REGFILE");

	// 1. 第一行：顯示暫存器地址、值以及資料來源
	printf("[ID ] RS[%2d]: 0x%08x (%7s) | RT[%2d]: 0x%08x (%7s)\n",
			(int)rs, (unsigned int)rs_data, rs_src,
			(int)rt, (unsigned int)rt_data, rt_src);

	// 2. 第二行：顯示分支狀態與目標位址 (如果是分支指令)
	if (ctrl.branch) {
		printf("[ID ] BRANCH: %s | Target: 0x%08x | ImmExt: 0x%08x %s\n",
				id_branch_taken ? "TAKEN" : "NOT TAKEN",
				(unsigned int)id_branch_addr,
				(unsigned int)imm_ext,
				hazard_detection_ctrl.id_branch_stall ? "(STALL)" : "");
	}

	// 3. 第三行：顯示控制訊號與 Stall 狀態
	if (hazard_detection_ctrl.id_ex_stall) {
		printf("[ID ] STATUS: [ BUBBLE/STALL INJECTED ]\n");
	} else {
		printf("[ID ] CTRL: RegW:%d, MemR:%d, MemW:%d, ALUOp:%d, ALUSrc:%d\n",
				(int)id_ex.wb_ctrl.reg_write,
				(int)id_ex.mem_ctrl.mem_read,
				(int)id_ex.mem_ctrl.mem_write,
				(int)id_ex.ex_ctrl.alu_op,
				(int)id_ex.ex_ctrl.alu_src);
	}
	#endif
}

void pipeline_execute_stage(
		ID_EX_reg id_ex,
		EX_MEM_reg &ex_mem,
		ForwardingSignals forwarding_ctrl,
		word_t memr_forwarding_data,
		word_t mem_forwarding_data,
		word_t wb_forwarding_data,
		word_t data_mem[1024]
){
	ALUControlSignals alu_ctrl;
	alu_controller(id_ex.funct, id_ex.ex_ctrl.alu_op, alu_ctrl);

	// forwarding data selection
	word_t src_a = 0, src_b = 0;
	switch(forwarding_ctrl.forward_a){
	case 0b01:
		src_a = memr_forwarding_data;
		break;
	case 0b10:
		src_a = mem_forwarding_data;
		break;
	case 0b11:
		src_a = wb_forwarding_data;
		break;
	default:
		src_a = id_ex.rs_data;
		break;
	}

	switch(forwarding_ctrl.forward_b){
	case 0b01:
		src_b = memr_forwarding_data;
		break;
	case 0b10:
		src_b = mem_forwarding_data;
		break;
	case 0b11:
		src_b = wb_forwarding_data;
		break;
	default:
		src_b = id_ex.rt_data;
		break;
	}


	word_t src_1 = alu_ctrl.is_shift ? (word_t) id_ex.shamt : src_a;
	word_t src_2 = id_ex.ex_ctrl.alu_src ? id_ex.imm_ext : src_b;
	word_t alu_result = 0;
	ap_uint<1> Zero = 0;

	alu(src_1, src_2, alu_ctrl.alu_op_control, alu_result, Zero);

	reg_addr_t reg_dest = id_ex.ex_ctrl.reg_dst ? id_ex.r_type_dest : id_ex.i_type_dest;

	ex_mem.alu_result = alu_result;
	ex_mem.Zero = Zero;
	ex_mem.reg_dest = reg_dest;
	ex_mem.write_data = src_b;

	ex_mem.mem_ctrl = id_ex.mem_ctrl;
	ex_mem.wb_ctrl = id_ex.wb_ctrl;


	#ifndef __SYNTHESIS__
	// 定義轉發來源標籤
	const char* fwd_a_str[] = {"ID/EX", "MEMR ", "MEM  ", "WB   "};
	const char* fwd_b_str[] = {"ID/EX", "MEMR ", "MEM  ", "WB   "};

	// 第一行：顯示轉發後的原始數據來源 (src_a, src_b)
	printf("[EX ] FwdA:%s(0x%08x) | FwdB:%s(0x%08x)\n",
			fwd_a_str[forwarding_ctrl.forward_a], (unsigned int)src_a,
			fwd_b_str[forwarding_ctrl.forward_b], (unsigned int)src_b);

	// 第二行：顯示最終進入 ALU 的運算元與結果
	// 標註如果是 Shift (S) 或是 Immediate (I)
	printf("[EX ] ALU In1:0x%08x%s | In2:0x%08x%s -> Res:0x%08x | Zero:%d\n",
			(unsigned int)src_1, alu_ctrl.is_shift ? "[S]" : "   ",
			(unsigned int)src_2, id_ex.ex_ctrl.alu_src ? "[I]" : "   ",
			(unsigned int)alu_result, (int)Zero);

	// 第三行：顯示寫回目標
	if (id_ex.wb_ctrl.reg_write) {
		printf("[EX ] Dest Reg: $%d\n", (int)reg_dest);
	}
	#endif
}

void pipeline_memory_access_read_stage(
		EX_MEM_reg ex_mem,
		MEM_Buffer &mem_buf,
		ForwardingSignals forwarding_ctrl,
		word_t mem_forwarding_data_sw,
		word_t &memr_forwarding_data,
		word_t data_mem[1024]
){
	word_t alu_result = ex_mem.alu_result;
	memr_forwarding_data = alu_result;

	if(ex_mem.mem_ctrl.mem_read){
		switch(forwarding_ctrl.forward_sw_lw){
		case 1: mem_buf.mem_data = mem_forwarding_data_sw; break;
		default: mem_buf.mem_data = data_mem[alu_result >> 2]; break;
		}
		#ifndef __SYNTHESIS__
		printf("[MR ] Memory Read: Addr 0x%08x = 0x%08x\n", (unsigned int)alu_result >> 2, (unsigned int)mem_buf.mem_data);
		#endif
	}
	else{
		mem_buf.mem_data = 0;
		if(ex_mem.mem_ctrl.mem_write){
			data_mem[alu_result >> 2] = ex_mem.write_data;
			#ifndef __SYNTHESIS__
			printf("[MR ] Memory Write: Addr 0x%08x = 0x%08x\n", (unsigned int)alu_result >> 2, (unsigned int)ex_mem.write_data);
			#endif
		}
	}

	mem_buf.alu_result = ex_mem.alu_result;
	mem_buf.write_data = ex_mem.write_data;
	mem_buf.Zero = ex_mem.Zero;
	mem_buf.reg_dest = ex_mem.reg_dest;
	mem_buf.mem_ctrl = ex_mem.mem_ctrl;
	mem_buf.wb_ctrl = ex_mem.wb_ctrl;

}

void pipeline_memory_access_stage(
		MEM_Buffer mem_buf,
		MEM_WB_reg &mem_wb,
		word_t &mem_forwarding_data,
		word_t &mem_forwarding_data_sw,
		word_t data_mem[1024],
		word_t &pc
){
	mem_forwarding_data_sw = mem_buf.write_data;
	word_t reg_write_data = mem_buf.mem_ctrl.mem_to_reg ? mem_buf.mem_data : mem_buf.alu_result;
	mem_forwarding_data = reg_write_data;

	mem_wb.wb_ctrl = mem_buf.wb_ctrl;
	mem_wb.reg_write_data = reg_write_data;
	mem_wb.reg_dest = mem_buf.reg_dest;

	#ifndef __SYNTHESIS__
	printf("[MEM] ToReg_Val: 0x%08x | Load_Data: 0x%08x, ALU_Res: 0x%08x\n",
			(unsigned int)reg_write_data, (unsigned int)mem_buf.mem_data, (unsigned int)mem_buf.alu_result);
	#endif
}

void pipeline_write_back_stage(
		MEM_WB_reg mem_wb,
		word_t &wb_forwarding_data,
		word_t reg_file[32]
){
	word_t write_data = mem_wb.reg_write_data;
	wb_forwarding_data = write_data;

	if(mem_wb.wb_ctrl.reg_write && mem_wb.reg_dest != 0){
		reg_file[mem_wb.reg_dest] = write_data;
		#ifndef __SYNTHESIS__
		printf("[WB ] COMMIT: Reg $%d = 0x%08x\n", (int)mem_wb.reg_dest, (unsigned int)write_data);
		#endif
	}
	#ifndef __SYNTHESIS__
	else{
		printf("[WB ] No COMMIT Take Effect\n");
	}
	#endif
}
