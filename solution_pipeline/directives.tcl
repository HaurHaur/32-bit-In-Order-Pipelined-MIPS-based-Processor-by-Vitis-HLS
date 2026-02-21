############################################################
## This file is generated automatically by Vitis HLS.
## Please DO NOT edit it.
## Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
## Copyright 2022-2023 Advanced Micro Devices, Inc. All Rights Reserved.
############################################################
set_directive_interface -mode ap_ctrl_none "cpu"
set_directive_pipeline -II 3 "cpu/LOOP"
set_directive_top -name pipeline_cpu "pipeline_cpu"
set_directive_dependence -dependent false -type inter -variable reg_file "pipeline_cpu/PIPELINE_LOOP"
set_directive_dependence -dependent false -type inter -variable pc "pipeline_cpu/PIPELINE_LOOP"
set_directive_dependence -dependent false -type inter -variable inst_mem "pipeline_cpu/PIPELINE_LOOP"
set_directive_array_partition -type complete -dim 1 "pipeline_cpu" reg_file
set_directive_pipeline -II 1 "pipeline_cpu/PIPELINE_LOOP"
set_directive_interface -mode bram -latency 1 -storage_type ram_1p "pipeline_cpu" inst_mem
set_directive_interface -mode bram -latency 1 -storage_type ram_t2p "pipeline_cpu" data_mem
set_directive_dependence -dependent false -type intra -variable inst_mem "pipeline_cpu/PIPELINE_LOOP"
set_directive_dependence -dependent false -type intra -variable data_mem "pipeline_cpu/PIPELINE_LOOP"
set_directive_dependence -dependent false -type inter -variable data_mem "pipeline_cpu/PIPELINE_LOOP"
set_directive_latency -max 2 -min 1 "pipeline_cpu/PIPELINE_LOOP"
set_directive_interface -mode s_axilite -bundle cpu_ctrl "pipeline_cpu"
set_directive_interface -mode s_axilite -bundle cpu_ctrl "pipeline_cpu" num_of_iterations
