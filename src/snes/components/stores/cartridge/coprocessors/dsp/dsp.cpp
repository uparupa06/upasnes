#include "dsp.hpp"
#include "ricoh_5a22.hpp"

u32 DSP::access_program_rom(u32 idx) {
	return program_rom[idx & (program_rom.size() - 1)];
}

u16 DSP::access_data_rom(u32 idx) {
	return data_rom[idx & (data_rom.size() - 1)];
}

u16 DSP::access_data_ram(u32 idx) {
	return data_ram[idx & (data_ram.size() - 1)];
}

void DSP::set_data_ram(u32 idx, u16 value) {
	data_ram[idx & (data_ram.size() - 1)] = value;
}

void DSP::cpu_tick() {
	jumped = false;
	u32 instruction = access_program_rom(PC);
	if (!get_bit(instruction, 23)) {
		do_alu(instruction);
	} else {
		if (!get_bit(instruction, 22)) {
			do_jmp(instruction);
		} else {
			do_ld(instruction);
		}
	}

	kl2 = static_cast<i32>(static_cast<i16>(K) * static_cast<i16>(L));

	if (!jumped) {
		PC = (PC + 1) & pc_mask;
	}
}

u32 DSP::get_SRC(u8 value, bool is_flag_a) {
	switch (value) {
		case 0x00: return TRB;
		case 0x01: return acc_a;
		case 0x02: return acc_b;
		case 0x03: return TR;
		case 0x04: return DP;
		case 0x05: return RP;
		case 0x06: return access_data_rom(RP);
		case 0x07: return 0x8000 - (flag_a.S1 ? 1 : 0);
		case 0x08: return internal_get_DR();
		case 0x09: return internal_get_DR(true);
		case 0x0A: return get_SR();
		case 0x0B:
		case 0x0C:
			return SI;
		case 0x0D: return K;
		case 0x0E: return L;
		case 0x0F: return access_data_ram(DP);
		default: return 0x00;
	}
}

void DSP::copy_to_DST(u32 SRC, u8 DST) {
	switch (DST) {
		case 0x01: acc_a = SRC; break;
		case 0x02: acc_b = SRC; break;
		case 0x03: TR = SRC; break;
		case 0x04: DP = SRC & dp_mask; break;
		case 0x05: RP = SRC & rp_mask; break;
		case 0x06: internal_set_DR(SRC); break;
		case 0x07: set_SR(SRC); break;
		case 0x08:
		case 0x09:
			SO = SRC;
			break;
		case 0x0A: K = SRC; break;
		case 0x0B: K = SRC; L = access_data_rom(RP); break;
		case 0x0C: L = SRC; K = access_data_ram((DP | 0x40) & dp_mask); break;
		case 0x0D: L = SRC; break;
		case 0x0E: TRB = SRC; break;
		case 0x0F: set_data_ram(DP, SRC); break;
		default: break;
	}
}

void DSP::do_alu(u32 instruction) {
	bool RT = get_bit(instruction, 22);
	u8 op   = extract_bits(instruction, 16, 19);
	bool A  = get_bit(instruction, 15);
	u8 DPL  = extract_bits(instruction, 13, 14);
	u8 DPH  = extract_bits(instruction, 9, 12);
	u32 SRC = get_SRC(extract_bits(instruction, 4, 7), !A);
	u8 DST  = extract_bits(instruction, 0, 3);

	u16 P = 0;
	switch(extract_bits(instruction, 20, 21)) {
		case 0:
			P = access_data_ram(DP);
			break;
		case 1:
			P = SRC;
			break;
		case 2:
			P = static_cast<u16>(kl2 >> 15);
			break;
		case 3:
			P = static_cast<u16>(static_cast<u32>(kl2) << 1);
			break;
	}

	u16* acc = nullptr;
	DSPFlag* flag = nullptr;
	DSPFlag* other_flag = nullptr;
	
	if (A) {
		acc        = &acc_b;
		flag       = &flag_b;
		other_flag = &flag_a;
	} else {
		acc        = &acc_a;
		flag       = &flag_a;
		other_flag = &flag_b;
	}
	
	switch (op) {

		case 0x00:
			// NOP
			break;

		case 0x01:
		case 0x02:
		case 0x03:
		case 0x0A:
		case 0x0B:
		case 0x0C:
		case 0x0D:
		case 0x0E:
		case 0x0F: {
			if (op == 0x01) { // OR
				*acc |= P;
			} else if (op == 0x02) { // AND
				*acc &= P;
			} else if (op == 0x03) { // XOR
				*acc ^= P;
			} else if (op == 0x0A) { // NOT
				*acc ^= 0xFFFF;
			} else if (op == 0x0B) { // SAR1
				flag->C = (*acc & 0x0001) != 0;
				i16 result = static_cast<i16>(*acc) >> 1;
				*acc = static_cast<u16>(result);
			} else if (op == 0x0C) { // RCL1
				flag->C = (*acc & 0x8000) != 0;
				i16 result = static_cast<i16>(*acc) << 1;
				*acc = static_cast<u16>(result) | other_flag->C;
			} else if (op == 0x0D) { // SLL2
				*acc = (*acc * 4) + 3;
			} else if (op == 0x0E) { // SLL4
				*acc = (*acc * 16) + 15;
			} else if (op == 0x0F) { // XCHG
				*acc = (*acc << 8) | (*acc >> 8);
			}
			flag->S0  = (*acc >> 15) & 1;
			flag->S1  = flag->S0; // CHECK
			flag->Z   = (*acc == 0);
			flag->OV1 = false;
			flag->OV0 = false;

			if (op != 0x0B && op != 0x0C) {
				flag->C = false;
			}

			break;
		}

		case 0x04:   // SUB
		case 0x05:   // ADD
		case 0x06:   // SBB
		case 0x07:   // ADC
		case 0x08:   // DEC
		case 0x09: { // INC
			bool is_add = op & 1;
			u32 p = (op == 0x08 || op == 0x09) ? 1 : P;
			u32 c = (op == 0x06 || op == 0x07) ? other_flag->C : 0;
			u32 a = *acc;

			u16 result;
			if (is_add) {
			    u32 sum = a + p + c;
			    result  = sum;
			    flag->C   = sum > 0xFFFF;
			    flag->OV0 = (~(a ^ p) & (a ^ result) & 0x8000) != 0;
			} else {
			    result  = a - p - c;
			    flag->C   = a < (p + c);
			    flag->OV0 = ((a ^ p) & (a ^ result) & 0x8000) != 0;
			}

			*acc = result;
			flag->S0 = (*acc >> 15) & 1;
			flag->Z  = (*acc == 0);
			if (flag->OV0) {
			    flag->S1  = flag->S0;
			    flag->OV1 ^= 1;
			}
			break;
		}
	}

	copy_to_DST(SRC, DST);
	
	if (DST != 4) {
		switch (DPL) {
			case 1: DP = (DP & ~0xF) | ((DP + 1) & 0xF); break;
			case 2: DP = (DP & ~0xF) | ((DP - 1) & 0xF); break;
			case 3: DP &= ~0xF; break;
			default: break;
		}

		DP ^= (DPH << 4);
		DP &= dp_mask;
	}

	if (DST != 5 && get_bit(instruction, 8)) {
		RP = (RP - 1) & rp_mask;
	}

	if (RT) {
		do_return();
	}
}

void DSP::do_jmp(u32 instruction) {
	u16 BRC = extract_bits(instruction, 13, 21);
	u16 NA = extract_bits(instruction, 2, 12) | (extract_bits(instruction, 0, 1) << 11);
	u16 jp = (PC & 0x2000) | NA;
	u16 target = jp;

	jumped = false;

	switch (BRC) {
		case 0x000: jumped = true; target = SO; break;
		case 0x100: jumped = true; target = jp & ~0x2000; break;
		case 0x101: jumped = true; target = jp | 0x2000; break;
		case 0x140: jumped = true; target = jp & ~0x2000; break;
		case 0x141: jumped = true; target = jp | 0x2000; break;

		case 0x080: jumped = !flag_a.C; break;
		case 0x082: jumped =  flag_a.C; break;
		case 0x084: jumped = !flag_b.C; break;
		case 0x086: jumped =  flag_b.C; break;
		
		case 0x088: jumped = !flag_a.Z; break;
		case 0x08A: jumped =  flag_a.Z; break;
		case 0x08C: jumped = !flag_b.Z; break;
		case 0x08E: jumped =  flag_b.Z; break;
		
		case 0x090: jumped = !flag_a.OV0; break;
		case 0x092: jumped =  flag_a.OV0; break;
		case 0x094: jumped = !flag_b.OV0; break;
		case 0x096: jumped =  flag_b.OV0; break;
		
		case 0x098: jumped = !flag_a.OV1; break;
		case 0x09A: jumped =  flag_a.OV1; break;
		case 0x09C: jumped = !flag_b.OV1; break;
		case 0x09E: jumped =  flag_b.OV1; break;
		
		case 0x0A0: jumped = !flag_a.S0; break;
		case 0x0A2: jumped =  flag_a.S0; break;
		case 0x0A4: jumped = !flag_b.S0; break;
		case 0x0A6: jumped =  flag_b.S0; break;
		
		case 0x0A8: jumped = !flag_a.S1; break;
		case 0x0AA: jumped =  flag_a.S1; break;
		case 0x0AC: jumped = !flag_b.S1; break;
		case 0x0AE: jumped =  flag_b.S1; break;
		
		case 0xB0: jumped = ((DP & 0xF) == 0x00); break;
		case 0xB1: jumped = ((DP & 0xF) != 0x00); break;
		case 0xB2: jumped = ((DP & 0xF) == 0x0F); break;
		case 0xB3: jumped = ((DP & 0xF) != 0x0F); break;
		
		case 0xB4:
		case 0xB8:
			jumped = true; break;

		case 0xB6:
		case 0xBA:
			jumped = false;
			break;

		case 0xBC: jumped = !RQM; break;
		case 0xBE: jumped =  RQM; break;
	}

	if (jumped) {
		if (BRC == 0x140 || BRC == 0x141) {
			stack[sp] = PC;
			sp = (sp + 1) & 0xF;
		}

		PC = target & pc_mask;
	}
}

void DSP::do_ld(u32 instruction) {
	u16 imm = extract_bits(instruction, 6, 21);
	u8  DST = extract_bits(instruction, 0, 3);
	copy_to_DST(imm, DST);
}

void DSP::do_return() {
	sp = (sp - 1) & 0xF;
	PC = stack[sp];
}