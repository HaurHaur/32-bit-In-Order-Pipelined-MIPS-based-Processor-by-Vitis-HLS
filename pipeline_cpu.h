#ifndef PIPELINE_CPU_H_
#define PIPELINE_CPU_H_

#include "types.h"
#include "pipeline_register.h"

void pipeline_cpu(word_t inst_mem[1500], word_t data_mem[1024], word_t num_of_iterations);
void pipeline_instruction_fetch_read_stage(
		IF_Buffer &if_buf,
		HazardDetectionSignals hazard_detection_ctrl,
		word_t if_j_addr_ext,
		ap_uint<1> id_branch_taken,
		word_t id_branch_addr,
		word_t inst_mem[1024],
		word_t &pc
);

void pipeline_instruction_fetch_stage(
		IF_Buffer if_buf,
		IF_ID_reg &if_id,
		HazardDetectionSignals hazard_detection_ctrl,
		word_t id_branch_taken,
		word_t &if_j_addr_ext,
		word_t &pc
);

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
);

void pipeline_execute_stage(
		ID_EX_reg id_ex,
		EX_MEM_reg &ex_mem,
		ForwardingSignals forwarding_ctrl,
		word_t memr_forwarding_data,
		word_t mem_forwarding_data,
		word_t wb_forwarding_data,
		word_t data_mem[1024]
);

void pipeline_memory_access_read_stage(
		EX_MEM_reg ex_mem,
		MEM_Buffer &mem_buf,
		ForwardingSignals forwarding_ctrl,
		word_t mem_forwarding_data_sw,
		word_t &memr_forwarding_data,
		word_t data_mem[1024]
);

void pipeline_memory_access_stage(
		MEM_Buffer mem_buf,
		MEM_WB_reg &mem_wb,
		word_t &mem_forwarding_data,
		word_t &mem_forwarding_data_sw,
		word_t data_mem[1024],
		word_t &pc
);

void pipeline_write_back_stage(
		MEM_WB_reg mem_wb,
		word_t &wb_forwarding_data,
		word_t reg_file[32]
);

#endif

