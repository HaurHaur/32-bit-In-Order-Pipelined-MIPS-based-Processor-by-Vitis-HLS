#include <iostream>
#include <iomanip>
#include "cpu.h"
#include "pipeline_cpu.h"

// --- MIPS 指令編碼巨集 (Helper Macros) ---
#define R_TYPE(rs, rt, rd, shamt, funct) \
    (((word_t)0 << 26) | ((word_t)(rs) << 21) | ((word_t)(rt) << 16) | ((word_t)(rd) << 11) | ((word_t)(shamt) << 6) | (word_t)(funct))

#define I_TYPE(op, rs, rt, imm) \
    (((word_t)(op) << 26) | ((word_t)(rs) << 21) | ((word_t)(rt) << 16) | ((word_t)(imm) & 0xFFFF))

// --- MIPS 常數定義 (需對照你的 control.h) ---
#define R_TYPE_OP 0x00
#define ADDI_OP   0x08
#define LW_OP     0x23
#define SW_OP     0x2B
#define BEQ_OP    0x04
#define JUMP_OP   0x02

#define ADD_FUNCT 0x20
#define SUB_FUNCT 0x22
#define AND_FUNCT 0x24
#define OR_FUNCT  0x25
#define SLT_FUNCT 0x2A
#define SLL_FUNCT 0x00

#define TEST5

#ifdef TEST1
int main() {
    // 1. 初始化記憶體資源
    word_t inst_mem[1024] = {0};
    word_t data_mem[1024] = {0};

    // 2. 載入測試程式 (機器碼)
    // 注意：這裡的機器碼需對應您的 Union 定義位元順序
    inst_mem[0] = 0x2008000A; // addi $t0, $zero, 10
    inst_mem[1] = 0x20090014; // addi $t1, $zero, 20
    inst_mem[2] = 0x01095020; // add  $t2, $t0, $t1  ($t2 是 reg 10)
    inst_mem[3] = 0xAC0A0000; // sw   $t2, 0($zero)  (將 reg 10 存入 mem[0])
    inst_mem[4] = 0x2002000A; // addi $v0, $zero, 10 (System Exit Code)
    inst_mem[5] = 0x0000000C; // syscall

    std::cout << "--- Starting MIPS CPU Simulation ---" << std::endl;

    // 3. 執行 CPU
    // 由於您的 cpu 內部有 while(1)，它會一直執行直到遇到 syscall 的 break
//    cpu(inst_mem, data_mem);
    pipeline_cpu(inst_mem, data_mem);

    std::cout << "--- Simulation Finished ---" << std::endl;

    // 4. 驗證結果
    // 預期結果：data_mem[0] 應該要是 30 (0x1E)
    word_t result = data_mem[0];
    std::cout << "Data Memory at [0]: " << std::dec << (int)result << " (Hex: 0x" << std::hex << (int)result << ")" << std::endl;

    if (result == 30) {
        std::cout << ">> TEST PASSED! <<" << std::endl;
        return 0;
    } else {
        std::cout << ">> TEST FAILED! <<" << std::endl;
        return 1;
    }
}
#endif

#ifdef TEST2
#include <iostream>
#include <iomanip>
#include "cpu.h" // 確保包含您的頂層函數定義

int main() {
    word_t inst_mem[1024] = {0};
    word_t data_mem[1024] = {0};

    // --- 機器碼序列 ---
    // Index 0: addi $t0, $0, 10      -> $t0 = 10
    inst_mem[0] = 0x2008000A;
    // Index 1: addi $t1, $0, 20      -> $t1 = 20
    inst_mem[1] = 0x20090014;
    // Index 2: add  $t2, $t0, $t1    -> $t2 = 30
    inst_mem[2] = 0x01095020;
    // Index 3: sub  $t3, $t1, $t0    -> $t3 = 10
    inst_mem[3] = 0x01285822;
    // Index 4: and  $s0, $t0, $t1    -> $s0 = 10 & 20 = 0
    inst_mem[4] = 0x01098024;
    // Index 5: or   $s1, $t0, $t1    -> $s1 = 10 | 20 = 30 (0x1E)
    inst_mem[5] = 0x01098825;
    // Index 6: slt  $s2, $t0, $t1    -> $s2 = (10 < 20) ? 1 : 0 = 1
    inst_mem[6] = 0x0109902A;
    // Index 7: sw   $t2, 0($0)       -> data_mem[0] = 30
    inst_mem[7] = 0xAC0A0000;
    // Index 8: lw   $s3, 0($0)       -> $s3 = 30
    inst_mem[8] = 0x8C130000;
    // Index 9: beq  $t2, $s3, 1      -> 若 30==30, PC = PC+4 + (1<<2) 跳到 Index 11
    inst_mem[9] = 0x11530001;
    // Index 10: addi $s4, $0, 0xBAD  -> 應該被跳過
    inst_mem[10] = 0x20140BAD;
    // Index 11: j    13              -> 直接跳到 Index 13 (SYSCALL 準備)
    inst_mem[11] = 0x0800000D;
    // Index 12: addi $s4, $0, 0xE77  -> 應該被跳過
    inst_mem[12] = 0x20140E77;
    // Index 13: addi $v0, $0, 10     -> Syscall 10 (Exit)
    inst_mem[13] = 0x2002000A;
    // Index 14: syscall
    inst_mem[14] = 0x0000000C;

    std::cout << "--- Starting MIPS CPU Simulation ---" << std::endl;

    // 執行 CPU
    cpu(inst_mem, data_mem);
//    pipeline_cpu(inst_mem, data_mem);

    // --- 驗證結果 ---
    bool pass = true;
    std::cout << "\n--- Simulation Results ---" << std::endl;
    std::cout << "Data_Mem[0] (should be 30): " << std::dec << data_mem[0] << std::endl;

    if (data_mem[0] != 30) pass = false;

    if (pass) {
        std::cout << ">> TEST PASSED!" << std::endl;
    } else {
        std::cout << ">> TEST FAILED!" << std::endl;
    }

    return 0;
}
#endif

#ifdef TEST3
int main() {
    // 1. 初始化記憶體資源
    word_t inst_mem[1024] = {0};
    word_t data_mem[1024] = {0};

    // 2. 載入測試程式 (機器碼)
    // 流程：$t0=10 -> $t1=20 -> (等待) -> $t2=$t0+$t1 -> (等待) -> mem[0]=$t2

    inst_mem[0] = 0x2008000A; // addi $t0, $zero, 10
    inst_mem[1] = 0x20090014; // addi $t1, $zero, 20

    // 插入 3 個 NOP 確保 $t0, $t1 寫回 RegFile
    inst_mem[2] = 0x00000000; // nop
    inst_mem[3] = 0x00000000; // nop
    inst_mem[4] = 0x00000000; // nop

    inst_mem[5] = 0x01095020; // add  $t2, $t0, $t1 ($t2 是 reg 10)

    // 插入 3 個 NOP 確保 $t2 寫回 RegFile，以便 SW 讀取
    inst_mem[6] = 0x00000000; // nop
    inst_mem[7] = 0x00000000; // nop
    inst_mem[8] = 0x00000000; // nop

    inst_mem[9] = 0xAC0A0000; // sw   $t2, 0($zero)  (將 reg 10 存入 mem[0])

    // 結束標誌
    inst_mem[10] = 0x2002000A; // addi $v0, $zero, 10 (Exit Code)
    inst_mem[11] = 0x0000000C; // syscall

    std::cout << "--- Starting MIPS CPU Simulation (Hazard-Free Mode) ---" << std::endl;

    // 3. 執行 CPU
    // 這裡呼叫你實作好的五級流水線核心
    pipeline_cpu(inst_mem, data_mem);

    std::cout << "--- Simulation Finished ---" << std::endl;

    // 4. 驗證結果
    // 預期結果：10 + 20 = 30
    word_t result = data_mem[0];
    std::cout << "Data Memory at [0]: " << std::dec << (int)result
              << " (Hex: 0x" << std::hex << (int)result << ")" << std::endl;

    if (result == 30) {
        std::cout << ">> TEST PASSED! <<" << std::endl;
        return 0;
    } else {
        std::cout << ">> TEST FAILED! <<" << std::endl;
        std::cout << "Reason: Memory value is " << (int)result << " instead of 30." << std::endl;
        return 1;
    }
}
#endif

#ifdef TEST4
int main() {
    // 1. 初始化資源
    word_t inst_mem[1024] = {0};
    word_t data_mem[1024] = {0};

    // --- [Part A: Data Forwarding] ---
    inst_mem[0] = 0x2008000A; // 00: addi $t0, $zero, 10      ($t0=10)
    inst_mem[1] = 0x20090014; // 04: addi $t1, $zero, 20      ($t1=20)
    inst_mem[2] = 0x01095020; // 08: add  $t2, $t0, $t1       ($t2=30)
    inst_mem[3] = 0xAC0A0000; // 0C: sw   $t2, 0($zero)       (mem[0]=30)

    // --- [Part B: Load-Use Stall] ---
    inst_mem[4] = 0x8C0B0000; // 10: lw   $t3, 0($zero)       ($t3=30)
    inst_mem[5] = 0x216C0005; // 14: addi $t4, $t3, 5         ($t4=35, Stall 1拍)
    inst_mem[6] = 0xAC0C0004; // 18: sw   $t4, 4($zero)       (mem[1]=35)

    // --- [Part C: Shift Logic] ---
    inst_mem[7] = 0x00086880; // 1C: sll  $t5, $t0, 2         ($t5=40)
    inst_mem[8] = 0xAC0D0008; // 20: sw   $t5, 8($zero)       (mem[2]=40)

    // --- [Part D: Advanced Hazard Patterns] ---
    inst_mem[9]  = 0x8C0E0000; // 24: lw   $t6, 0($zero)      ($t6=30)
    inst_mem[10] = 0xAC0E000C; // 28: sw   $t6, 12($zero)     (mem[3]=30)
    inst_mem[11] = 0x01097822; // 2C: sub  $t7, $t0, $t1      ($t7= -10)
    inst_mem[12] = 0xAC0F0010; // 30: sw   $t7, 16($zero)     (mem[4]= -10)
    inst_mem[13] = 0x20100007; // 34: addi $s0, $zero, 7      (舊)
    inst_mem[14] = 0x20100009; // 38: addi $s0, $zero, 9      (新)
    inst_mem[15] = 0x22110001; // 3C: addi $s1, $s0, 1        ($s1=10)
    inst_mem[16] = 0xAC110014; // 40: sw   $s1, 20($zero)     (mem[5]=10)

    // --- [Part E: Frequent Memory WAR & RAW Test] ---
    inst_mem[17] = 0x200E0064; // 44: addi $t6, $zero, 100    ($t6 = 100)
    inst_mem[18] = 0xAC0E0028; // 48: sw   $t6, 40($zero)     (mem[10] = 100)
    inst_mem[19] = 0x8C0F0028; // 4C: lw   $t7, 40($zero)     (預期 100)
    inst_mem[20] = 0x201800C8; // 50: addi $t8, $zero, 200    ($t8 = 200)
    inst_mem[21] = 0xAC180028; // 54: sw   $t8, 40($zero)     (改寫 mem[10] = 200)
    inst_mem[22] = 0x8C190028; // 58: lw   $t9, 40($zero)     (預期 200)
    inst_mem[23] = 0xAC0F0018; // 5C: sw   $t7, 24($zero)     (mem[6] = 100)
    inst_mem[24] = 0xAC19001C; // 60: sw   $t9, 28($zero)     (mem[7] = 200)

    // --- [Part F: Jump Control Hazard] ---
    // 目標：從 0x68 跳到 0x78，跳過中間兩條會修改 $s2 的「毒藥指令」
    inst_mem[25] = 0x20120032; // 64: addi $s2, $zero, 50     (s2 = 50)
    inst_mem[26] = 0x0800001E; // 68: j 0x1E (Jump to 0x78)

    // 【毒藥指令區】如果 Flush 失敗，這兩條會被執行
    inst_mem[27] = 0x22520064; // 6C: addi $s2, $s2, 100      (不應執行)
    inst_mem[28] = 0x22520064; // 70: addi $s2, $s2, 100      (不應執行)
    inst_mem[29] = 0x00000000; // 74: NOP

    // 【跳躍目標】
    inst_mem[30] = 0x22520001; // 78: addi $s2, $s2, 1        (s2 = 50 + 1 = 51)
    inst_mem[31] = 0xAC120020; // 7C: sw   $s2, 32($zero)     (mem[8] = 51)

    // --- [Part G: Branch Data Dependency (ID Stage Forwarding)] ---
	// 目的：測試 BEQ 能否從 EX 階段剛算完的 ALU 拿資料
	// 挑戰：addi 剛算完，$s3 尚未寫回，beq 就要在 ID 判斷。
	inst_mem[32] = 0x201301F4; // 80: addi $s3, $zero, 500    ($s3 = 500)
	inst_mem[33] = 0x12730002; // 84: beq  $s3, $s3, 2        (rs=19, rt=19, offset=2 -> 跳到 90)
	inst_mem[34] = 0x22730064; // 88: addi $s3, $s3, 100      (毒藥: 不應執行)
	inst_mem[35] = 0x22730064; // 8C: addi $s3, $s3, 100      (毒藥: 不應執行)
	inst_mem[36] = 0x201403E7; // 90: addi $s4, $zero, 999    (目標: $s4 = 999)
	inst_mem[37] = 0xAC140024; // 94: sw   $s4, 36($zero)     (data_mem[9] = 999)

	// --- [Part H: Load-Use for Branch (The 2-Cycle Stall Test)] ---
	// 目的：這是 7 級流水線中最難的 Stall：LW 剛發出，BEQ 就要用資料。
	// 邏輯：mem[0] 是 30。我們讀取它到 $s5，然後馬上跟 $t2 (也是 30) 比較。
	inst_mem[38] = 0x8C150000; // 98: lw   $s5, 0($zero)      ($s5 = 30)
	inst_mem[39] = 0x12AA0002; // 9C: beq  $s5, $t2, 2        (rs=21, rt=10, offset=2 -> 跳到 A8)
	inst_mem[40] = 0x22B50001; // A0: addi $s5, $s5, 1        (毒藥: 不應執行)
	inst_mem[41] = 0x22B50001; // A4: addi $s5, $s5, 1        (毒藥: 不應執行)
	inst_mem[42] = 0xAC150028; // A8: sw   $s5, 40($zero)     (data_mem[10] = 30)

	// --- [Part I: High-Frequency Loop Stress (綜合壓力測試)] ---
	// 目的：測試 SLT, BEQ, JUMP 以及頻繁的 Forwarding。
	// 邏輯：$s6 = 3; while($s6 > 0) { $s7 += $s6; $s6--; }
	// 預期結果：3+2+1 = 6。存入 data_mem[11]。
	inst_mem[43] = 0x20160003; // AC: addi $s6, $zero, 3      (counter = 3)
	inst_mem[44] = 0x20170000; // B0: addi $s7, $zero, 0      (sum = 0)

	// <LOOP_START> 位址: B4 (Word 45)
	inst_mem[45] = 0x0016082A; // B4: slt  $at, $zero, $s6    (if 0 < i, $at = 1)
	inst_mem[46] = 0x10200004; // B8: beq  $at, $zero, 4      (if $at == 0, 跳到 EXIT: CC)
	inst_mem[47] = 0x02F6B820; // BC: add  $s7, $s7, $s6      (sum += i)
	inst_mem[48] = 0x22D6FFFF; // C0: addi $s6, $s6, -1       (i--)
	inst_mem[49] = 0x0800002D; // C4: j    0x2D               (Jump to 0xB4: 0x2D * 4 = 0xB4)
	inst_mem[50] = 0x02F6B820; // C8: add  $s7, $s7, $s6	  (毒藥: 不應執行)

	// <EXIT> 位址: CC (Word 51)
	inst_mem[51] = 0xAC17002C; // CC: sw   $s7, 44($zero)     (data_mem[11] = 6)

	std::cout << "--- Starting MIPS 7-Stage Pipeline Full-Hazard Simulation ---" << std::endl;

	// 執行 CPU (120 拍確保迴圈與流水線排空)
	cpu(inst_mem, data_mem);

	std::cout << "--- Simulation Finished ---\n" << std::endl;

	// 4. 驗證結果清單 (包含 A 到 I 所有關鍵測試)
	struct {
		const char* name;
		int index;
		int expected;
		const char* desc;
	} tests[] = {
		// --- 基本與資料轉發測試 ---
		{"[A] FWD ADD",      0,   30, "Basic R-type Forwarding (EX->EX)"},
		{"[B] Load-Use",     1,   35, "Standard 1-cycle Load-Use Stall"},
		{"[C] Shift Logic",  2,   40, "SLL Instruction & Shamt Parsing"},
		{"[D1] LW->SW FWD",  3,   30, "Memory-to-Memory Forwarding (MEM->MEM)"},
		{"[D2] SUB Result",  4,  -10, "SUB Instruction & Negative Handling"},
		{"[D3] FWD Priority", 5,   10, "Priority: Use newest value from EX over MEM"},

		// --- 記憶體與時序穩定性 ---
		{"[E1] Mem WAR",     6,  100, "Write After Read Stability"},
		{"[E2] Mem RAW",     7,  200, "Read After Write Stability (BRAM RAW)"},

		// --- 控制衝突與分支預測 ---
		{"[F] Jump Flush",   8,   51, "Jump Instruction & Pipeline Flush"},
		{"[G] Branch FWD",   9,  999, "Forwarding to ID stage for Branch (Distance 1)"},
		{"[H] Br Load-Use", 10,   30, "Complex 2-cycle Stall: LW followed by BEQ"},
		{"[I] Loop Stress", 11,    6, "Comprehensive: Loops, SLT, & Recursive Hazards"}
	};

	std::cout << "==================================================================" << std::endl;
	std::cout << std::left << std::setw(18) << "TEST CASE"
			  << std::setw(12) << "EXPECTED"
			  << std::setw(12) << "ACTUAL"
			  << std::setw(10) << "STATUS"
			  << "DESCRIPTION" << std::endl;
	std::cout << "------------------------------------------------------------------" << std::endl;

	bool all_pass = true;
	for (auto& t : tests) {
		int actual = (int)data_mem[t.index];
		bool pass = (actual == t.expected);

		std::cout << std::left << std::setw(18) << t.name
				  << std::dec << std::setw(12) << t.expected
				  << std::setw(12) << actual
				  << std::setw(10) << (pass ? "[ PASS ]" : "[ FAIL ]")
				  << t.desc << std::endl;

		if (!pass) all_pass = false;
	}
	std::cout << "==================================================================" << std::endl;

	if (all_pass) {
		std::cout << "恭喜！你的 MIPS 7-Stage Pipeline 通過了所有硬核測試！" << std::endl;
	} else {
		std::cout << "偵測到錯誤，請檢查上方標記為 [ FAIL ] 的測項。" << std::endl;
	}

	return all_pass ? 0 : 1;
}
#endif

#ifdef TEST5
int main() {
    word_t inst_mem[1024] = {0};
    word_t data_mem[1024] = {0};

    // --- 初始化待排序資料 (存放在 0x100 / Word 64) ---
    data_mem[64] = 50;
    data_mem[65] = 20;
    data_mem[66] = 40;
    data_mem[67] = 10;
    data_mem[68] = 30;

    // --- MIPS Bubble Sort 機器碼 ---
    // $s0: Base addr (256), $s1: n (5), $s2: i, $s3: j, $s4: n-i-1
    inst_mem[0]  = 0x20100100; // 00: addi $s0, $zero, 256  (Base = 256)
    inst_mem[1]  = 0x20110005; // 04: addi $s1, $zero, 5    (n = 5)
    inst_mem[2]  = 0x20120000; // 08: addi $s2, $zero, 0    (i = 0)

    // <OUTER_LOOP> (Addr: 0x0C / Word 3)
    inst_mem[3]  = 0x222CFFFF; // 0C: addi $t4, $s1, -1     (t4 = n-1)
    inst_mem[4]  = 0x024C082A; // 10: slt  $at, $s2, $t4    (at = i < n-1)
    inst_mem[5]  = 0x10200012; // 14: beq  $at, $zero, 18   (If !(i < n-1) goto END)
    inst_mem[6]  = 0x20130000; // 18: addi $s3, $zero, 0    (j = 0)

    // <INNER_LOOP> (Addr: 0x1C / Word 7)
    inst_mem[7]  = 0x0192A022; // 1C: sub  $s4, $t4, $s2    (s4 = n-1-i)
    inst_mem[8]  = 0x0274082A; // 20: slt  $at, $s3, $s4    (at = j < n-i-1)
    inst_mem[9]  = 0x1020000B; // 24: beq  $at, $zero, 11   (If !(j < n-i-1) goto NEXT_I)

    // <CORE_LOGIC>
    inst_mem[10] = 0x00136880; // 28: sll  $t5, $s3, 2      (t5 = j * 4)
    inst_mem[11] = 0x020D5020; // 2C: add  $t2, $s0, $t5    (t2 = &arr[j])
    inst_mem[12] = 0x8D480000; // 30: lw   $t0, 0($t2)      (t0 = arr[j])
    inst_mem[13] = 0x8D490004; // 34: lw   $t1, 4($t2)      (t1 = arr[j+1])
    inst_mem[14] = 0x0128082A; // 38: slt  $at, $t1, $t0    (at = arr[j+1] < arr[j])
    inst_mem[15] = 0x10200002; // 3C: beq  $at, $zero, 2    (If t1 >= t0, skip swap)

    // <SWAP>
    inst_mem[16] = 0xAD490000; // 40: sw   $t1, 0($t2)
    inst_mem[17] = 0xAD480004; // 44: sw   $t0, 4($t2)

    // <INNER_MAINTENANCE>
    inst_mem[18] = 0x22730001; // 48: addi $s3, $s3, 1      (j++)
    inst_mem[19] = 0x08000007; // 4C: j    7                (Goto INNER)
    inst_mem[20] = 0x00000000; // 50: NOP

    // <OUTER_MAINTENANCE> (Addr: 0x54 / Word 21)
    inst_mem[21] = 0x22520001; // 54: addi $s2, $s2, 1      (i++)
    inst_mem[22] = 0x08000003; // 58: j    3                (Goto OUTER)
    inst_mem[23] = 0x00000000; // 5C: NOP

    // <END> (Addr: 0x60 / Word 24)
    inst_mem[24] = 0xAC000000; // 60: sw   $zero, 0($zero)  (Dummy end)

    std::cout << "--- Starting Bubble Sort Simulation (7-Stage Pipeline) ---" << std::endl;

    // Bubble Sort 需要較多拍數，設定 1500 拍確保完成
    pipeline_cpu(inst_mem, data_mem, 1000);

    std::cout << "--- Sorting Finished ---\n" << std::endl;

    // 驗證結果
    int expected[] = {10, 20, 30, 40, 50};
    bool pass = true;
    for (int i = 0; i < 5; i++) {
        int actual = (int)data_mem[64 + i];
        printf("Index %d | Expected: %d | Actual: %d\n", i, expected[i], actual);
        if (actual != expected[i]) pass = false;
    }

    std::cout << "Final Result: " << (pass ? "[ SUCCESS ]" : "[ FAILURE ]") << std::endl;
    return pass ? 0 : 1;
}
#endif

