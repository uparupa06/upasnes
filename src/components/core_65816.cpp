#include "core_65816.hpp"
#include "options.hpp"
#include "ricoh_5a22_native_optable.hpp"
#include "ricoh_5a22_emulation_optable.hpp"
#include "opcode_engine.hpp"

void Core65816::run_half_cycle() {
	if (regs.emulation_mode) { apply_invariants(); }
	//log();
	on_half_cycle();
	if (instruction_cycle == 0 && BufferOpCode != 0x100 && BufferOpCode != 0x101) {
		poll_interrupts();
	}
	prev_PC = regs.PC;
	prev_PB = regs.PB;
	Opcode op = get_opcode(regs.emulation_mode ? emulation_optable : native_optable, BufferOpCode, instruction_cycle, *this);
	op.function(*this, op.skipped);
	if (regs.PC != prev_PC && regs.PB != prev_PB) {
		new_operand = true;
	}
}

void Core65816::tick_cpu() {
	tick++;
	if constexpr (HALF_CYCLES) {
		run_half_cycle();
		this->add_cycles(half_cycle_length);
	} else {
		run_half_cycle();
		run_half_cycle();
		this->add_cycles(half_cycle_length * 2);
	}
}

void Core65816::add_cycles(i64 cycles) {
	this->cycle += cycles;
}

i64 Core65816::get_cycle() {
	return this->cycle;
}

i64 Core65816::get_tick() {
	return this->tick;
}

void Core65816::apply_invariants() {
	if (regs.emulation_mode) {
		regs.X = regs.X & 0x00FF;
		regs.Y = regs.Y & 0x00FF;
		regs.S = (regs.S & 0x00FF) | 0x0100;
	}
}

void Core65816::poll_interrupts() {
	if (nmi_line) {
		was_interrupt = false;
		waiting = false;
		nmi_line = false;
		BufferOpCode = OPCODE_NMI;
		instruction_cycle = 0;
		was_interrupt = true;
		interrupt_type = false;
	} else if (irq_asserted() && !get_flag_I()) {
		BufferOpCode = OPCODE_IRQ;
		instruction_cycle = 0;
		was_interrupt = true;
		waiting = false;
		interrupt_type = true;
	} else if (waiting && irq_asserted()) {
		waiting = false;
		BufferOpCode = read((static_cast<u32>(regs.PB) << 16) | regs.PC);
		instruction_cycle = 0;
	}
}