#pragma once
#include "cpu.hpp"
#include "utility.hpp"

#define OPCODE_NMI 0x100
#define OPCODE_IRQ 0x101

class Core65816 : public CPU {

public:

	Core65816() {};

	bool ricoh_half_cycles = HALF_CYCLES;

	void run_half_cycle();
	void tick_cpu();

	void add_cycles(i64 cycles) override;
	i64 get_cycle() override;
	i64 get_tick() override;

	bool interrupt_pending() {
		return nmi_line || (irq_asserted() && !get_flag_I());
	}

	virtual bool irq_asserted() = 0;
	virtual u8 read_vector(u16 addr) {
		return read(addr);
	}

	virtual void on_instruction_start() {}
	virtual void on_half_cycle() {}

	i64 cycle = 0;
	i64 half_cycle_length = 3;

	void apply_invariants() override;
	void poll_interrupts() override;

	bool get_flag_N() { return (regs.P >> 7) & 0b1; }
	bool get_flag_V() { return (regs.P >> 6) & 0b1; }
	bool get_flag_M() { return regs.emulation_mode ? 0b1 : (regs.P >> 5) & 0b1; }
 	bool get_flag_X() { return regs.emulation_mode ? 0b1 : (regs.P >> 4) & 0b1; }
	bool get_flag_D() { return (regs.P >> 3) & 0b1; }
	bool get_flag_I() { return (regs.P >> 2) & 0b1; } 
	bool get_flag_Z() { return (regs.P >> 1) & 0b1;  }
	bool get_flag_C() { return  regs.P       & 0b1;  }

	void set_flag_N(u8 value) {
		condition = ( ( (value >> 7) & 0b1 ) == 1);
		regs.P = condition ? set_bit(regs.P, 7) : clear_bit(regs.P, 7); 
	}

	void set_flag_V(u8 value) { return; }
	void set_flag_M(u8 value) { return; }
	void set_flag_X(u8 value) { return; }
	void set_flag_D(u8 value) { return; }
	void set_flag_I(u8 value) { return; }

	void set_flag_Z(u16 value) {
		condition = (value == 0);
		regs.P = condition ? set_bit(regs.P, 1) : clear_bit(regs.P, 1); 
	}

	void set_flag_C(u8 value) { return; }

	void set_flag_N() { regs.P = set_bit(regs.P, 7); }
	void set_flag_V() { regs.P = set_bit(regs.P, 6); }
	void set_flag_M() { regs.P = set_bit(regs.P, 5); }
	void set_flag_X() { regs.P = set_bit(regs.P, 4); }
	void set_flag_D() { regs.P = set_bit(regs.P, 3); }
	void set_flag_I() { regs.P = set_bit(regs.P, 2); }
	void set_flag_Z() { regs.P = set_bit(regs.P, 1); }
	void set_flag_C() { regs.P = set_bit(regs.P, 0); }

	void clear_flag_N() { regs.P = clear_bit(regs.P, 7); }
 	void clear_flag_V() { regs.P = clear_bit(regs.P, 6); }
	void clear_flag_M() { regs.P = clear_bit(regs.P, 5); }
	void clear_flag_X() { regs.P = clear_bit(regs.P, 4); }
	void clear_flag_D() { regs.P = clear_bit(regs.P, 3); }
	void clear_flag_I() { regs.P = clear_bit(regs.P, 2); }
	void clear_flag_Z() { regs.P = clear_bit(regs.P, 1); }
	void clear_flag_C() { regs.P = clear_bit(regs.P, 0); }

	// Unused flags (SPC700 only)
	bool get_flag_P() { return false; }
	bool get_flag_H() { return false; }
	bool get_flag_B() { return false; }

	void set_flag_P(u8 value) { return; }
	void set_flag_H(u8 value) { return; }
	void set_flag_B(u8 value) { return; }

	void set_flag_P() { return; }
	void set_flag_H() { return; }
	void set_flag_B() { return; }

	void clear_flag_P() { return; }
	void clear_flag_H() { return; }
	void clear_flag_B() { return; }

	u16 get_nmi_vector(bool is_native = true) override {
		return is_native ? 0xFFEA : 0xFFFA;
	}

	u16 get_irq_vector(bool is_native = true) override {
		return is_native ? 0xFFEE : 0xFFFE;
	}

protected:
	i64 tick = 0;
	i64 instruction_cycle = 0;
	bool nmi_line = false;
	bool was_interrupt = false;
	bool interrupt_type = false;
	bool new_operand = false;
	u16 prev_PC = 0;
	u8 prev_PB = 0;
};