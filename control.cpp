#include "control.h"

#define R_TYPE_OP 0x00
#define LW_OP 	  0x23
#define SW_OP	  0x2B
#define BEQ_OP    0x04
#define ADDI_OP   0x08
#define JUMP_OP   0x02
#define ADD_FUNCT 0x20
#define SUB_FUNCT 0x22
#define AND_FUNCT 0x24
#define OR_FUNCT  0x25
#define SLT_FUNCT 0x2A
#define SLL_FUNCT 0x00

void main_controller(op_t op, ControlSignals &ctrl){
	ctrl.reg_dst    = 0;
	ctrl.reg_write  = 0;
	ctrl.alu_src    = 0;
	ctrl.mem_read   = 0;
	ctrl.mem_write  = 0;
	ctrl.mem_to_reg = 0;
	ctrl.branch     = 0;
	ctrl.jump		= 0;
	ctrl.alu_op     = 0;
	switch(op){
	case R_TYPE_OP:
		ctrl.reg_dst   = 1;
		ctrl.reg_write = 1;
		ctrl.alu_op    = 2;
		break;

	case LW_OP:
		ctrl.alu_src    = 1;
		ctrl.mem_to_reg = 1;
		ctrl.reg_write  = 1;
		ctrl.mem_read   = 1;
		ctrl.alu_op     = 0;
		break;

	case SW_OP:
		ctrl.alu_src    = 1;
		ctrl.mem_write  = 1;
		ctrl.alu_op     = 0;
		break;

	case BEQ_OP:
		ctrl.branch     = 1;
		ctrl.alu_op     = 1;
		break;

	case ADDI_OP:
		ctrl.alu_src    = 1;
		ctrl.reg_write  = 1;
		ctrl.alu_op     = 0;
		break;

	case JUMP_OP:
		ctrl.jump		= 1;
		break;
	}
}

void alu_controller(ap_uint<6> funct, ap_uint<2> alu_op, ALUControlSignals &alu_ctrl){
	alu_ctrl.is_shift = 0;
	switch(alu_op){
	case 0x0:
		alu_ctrl.alu_op_control = 0b0010;
		break;
	case 0x1:
		alu_ctrl.alu_op_control = 0b0110;
		break;
	case 0x2:
		switch(funct){
		case ADD_FUNCT: alu_ctrl.alu_op_control = 0b0010; break;
		case SUB_FUNCT: alu_ctrl.alu_op_control = 0b0110; break;
		case AND_FUNCT: alu_ctrl.alu_op_control = 0b0000; break;
		case OR_FUNCT : alu_ctrl.alu_op_control = 0b0001; break;
		case SLT_FUNCT: alu_ctrl.alu_op_control = 0b0111; break;
		case SLL_FUNCT: alu_ctrl.alu_op_control = 0b1000; alu_ctrl.is_shift = 1; break;
		default:        alu_ctrl.alu_op_control = 0b0010; break;
		}
		break;
	default:
		alu_ctrl.alu_op_control = 0b0010;
		break;
	}
}

void forwarding_unit(
	reg_addr_t if_id_rs,
	reg_addr_t if_id_rt,
	reg_addr_t id_ex_rs,
	reg_addr_t id_ex_rt,
	reg_addr_t ex_mem_rd,
	reg_addr_t mem_buf_rd,
	reg_addr_t mem_wb_rd,
	word_t ex_mem_alu_result,
	word_t mem_buf_alu_result,
	ap_uint<1> ex_mem_ctrl_reg_write,
	ap_uint<1> mem_buf_ctrl_reg_write,
	ap_uint<1> mem_wb_ctrl_reg_write,
	ap_uint<1> ex_mem_ctrl_mem_read,
	ap_uint<1> mem_buf_ctrl_mem_write,
	ForwardingSignals &forwarding_ctrl
){
	forwarding_ctrl = {0};
	if(ex_mem_ctrl_reg_write && ex_mem_rd != 0 && id_ex_rs == ex_mem_rd)
		forwarding_ctrl.forward_a = 0b01;
	else if(mem_buf_ctrl_reg_write && mem_buf_rd != 0 && id_ex_rs == mem_buf_rd)
		forwarding_ctrl.forward_a = 0b10;
	else if(mem_wb_ctrl_reg_write && mem_wb_rd != 0 && id_ex_rs == mem_wb_rd)
		forwarding_ctrl.forward_a = 0b11;
	else
		forwarding_ctrl.forward_a = 0b00;

	if(ex_mem_ctrl_reg_write && ex_mem_rd != 0 && id_ex_rt == ex_mem_rd)
		forwarding_ctrl.forward_b = 0b01;
	else if(mem_buf_ctrl_reg_write && mem_buf_rd != 0 && id_ex_rt == mem_buf_rd)
		forwarding_ctrl.forward_b = 0b10;
	else if(mem_wb_ctrl_reg_write && mem_wb_rd != 0 && id_ex_rt == mem_wb_rd)
		forwarding_ctrl.forward_b = 0b11;
	else
		forwarding_ctrl.forward_b = 0b00;

	if((ex_mem_ctrl_mem_read && mem_buf_ctrl_mem_write) && (ex_mem_alu_result == mem_buf_alu_result))
		forwarding_ctrl.forward_sw_lw = 0b1;
	else
		forwarding_ctrl.forward_sw_lw = 0b0;

	if(ex_mem_ctrl_reg_write && ex_mem_rd != 0 && if_id_rs == ex_mem_rd)
		forwarding_ctrl.forward_c = 0b01;
	else if(mem_buf_ctrl_reg_write && mem_buf_rd != 0 && if_id_rs == mem_buf_rd)
		forwarding_ctrl.forward_c = 0b10;
	else
		forwarding_ctrl.forward_c = 0b00;

	if(ex_mem_ctrl_reg_write && ex_mem_rd != 0 && if_id_rt == ex_mem_rd)
		forwarding_ctrl.forward_d = 0b01;
	else if(mem_buf_ctrl_reg_write && mem_buf_rd != 0 && if_id_rt == mem_buf_rd)
		forwarding_ctrl.forward_d = 0b10;
	else
		forwarding_ctrl.forward_d = 0b00;
}

void hazard_detection_unit(
	op_t if_buf_op,
	op_t if_id_op,
	reg_addr_t if_id_rs,
	reg_addr_t if_id_rt,
	reg_addr_t id_ex_i_type_dest,
	reg_addr_t id_ex_r_type_dest,
	reg_addr_t ex_mem_reg_dest,
	ap_uint<1> id_ex_ctrl_reg_write,
	ap_uint<1> id_ex_ctrl_reg_dst,
	ap_uint<1> id_ex_ctrl_mem_read,
	ap_uint<1> ex_mem_ctrl_mem_read,
	HazardDetectionSignals &hazard_detection_ctrl
){
	reg_addr_t dest = id_ex_ctrl_reg_dst ? id_ex_r_type_dest : id_ex_i_type_dest;
	hazard_detection_ctrl = {0};
	if(id_ex_ctrl_mem_read && ((id_ex_i_type_dest == if_id_rs) || (id_ex_i_type_dest == if_id_rt))){
		hazard_detection_ctrl.id_ex_stall = 1;
		hazard_detection_ctrl.pc_hold = 1;
		hazard_detection_ctrl.if_buf_hold = 1;
		hazard_detection_ctrl.if_id_hold = 1;
	}

	if(if_id_op == BEQ_OP && (id_ex_ctrl_reg_write || ex_mem_ctrl_mem_read)){
		if((id_ex_ctrl_reg_write && dest != 0 && ((dest == if_id_rs) || (dest == if_id_rt))) ||
				(ex_mem_ctrl_mem_read && ex_mem_reg_dest != 0 && ((ex_mem_reg_dest == if_id_rs) || (ex_mem_reg_dest == if_id_rt)))){
			hazard_detection_ctrl.if_buf_hold = 1;
			hazard_detection_ctrl.if_id_hold = 1;
			hazard_detection_ctrl.id_ex_stall = 1;
			hazard_detection_ctrl.pc_hold = 1;
			hazard_detection_ctrl.id_branch_stall = 1;
		}
	}

	if(if_buf_op == JUMP_OP){
		hazard_detection_ctrl.if_buf_flush = 1;
		hazard_detection_ctrl.if_is_jump = 1;
	}
}
