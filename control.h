#ifndef CONTROL_H_
#define CONTROL_H_

#include "types.h"

void main_controller(op_t op, ControlSignals &ctrl);
void alu_controller(ap_uint<6> funct, ap_uint<2> alu_op, ALUControlSignals &alu_ctrl);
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
);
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
);
#endif
