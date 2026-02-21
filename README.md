# 32-bit In-Order Pipelined MIPS-based Processor by Vitis HLS

## About This Project
This project implements a 32-bit in-order pipelined MIPS processor using **Vitis HLS**. It utilizes C/C++ for hardware description and High-Level Synthesis (HLS) to convert the processor architecture into synthesizable hardware circuits.

## Project Structure
This repository contains the implementation and testbench files for the core components of the MIPS processor:

* **ALU Unit**: `alu.cpp`, `alu.h`
* **Control Unit**: `control.cpp`, `control.h`
* **Processor Core**:
  * `cpu.cpp`, `cpu.h` (Single-cycle CPU implementation)
  * `pipeline_cpu.cpp`, `pipeline_cpu.h` (Pipelined CPU implementation)
* **Pipeline Registers**: `pipeline_register.h`
* **Instructions & Types Definition**: `mips_instructions.h`, `types.h`
* **Test Environment**: `tb.cpp` (Testbench for verifying the correctness of CPU execution)
* **Vitis HLS Solutions/Configurations**: `solution1/`, `solution_pipeline/`

## How to Test and Run
1. Create a new project in the Xilinx Vitis HLS environment.
2. Add all `.cpp` and `.h` files to the **Source** section (excluding `tb.cpp`).
3. Add `tb.cpp` to the **TestBench** section.
4. Set `pipeline_cpu` (or your desired implementation) as the **Top-Level Function**.
5. Run **C Simulation**, **C Synthesis**, and **Co-Simulation** sequentially to verify the functionality and generate the RTL design.
