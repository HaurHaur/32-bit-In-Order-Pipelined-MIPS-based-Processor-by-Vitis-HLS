#include "alu.h"

void alu(
		word_t src_1,
		word_t src_2,
		ap_uint<4> alu_op,
		word_t &alu_result,
		ap_uint<1> &Zero
){
	ap_int<32> tmp;
	switch(alu_op){
	case 0b0010:
		tmp = (ap_int<32>) src_1 + (ap_int<32>) src_2;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	case 0b0110:
		tmp = (ap_int<32>) src_1 - (ap_int<32>) src_2;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	case 0b0000:
		tmp = (ap_int<32>) src_1 & (ap_int<32>) src_2;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	case 0b0001:
		tmp = (ap_int<32>) src_1 | (ap_int<32>) src_2;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	case 0b0111:
		tmp = (ap_int<32>) src_1 < (ap_int<32>) src_2 ? 1 : 0;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	case 0b1000:
		tmp = (ap_int<32>) src_2 << (ap_int<32>) src_1;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	default:
		tmp = (ap_int<32>) src_1 + (ap_int<32>) src_2;
		alu_result = (word_t) tmp;
		Zero = tmp == 0 ? 1 : 0;
		break;
	}
}
