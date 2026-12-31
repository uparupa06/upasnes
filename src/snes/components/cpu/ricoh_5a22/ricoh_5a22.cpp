#include <sstream>
#include <iomanip>
#include <cstdint>
#include <array>
#include <algorithm>
#include <cstdlib>
#include "ricoh_5a22.hpp"
#include "ricoh_5a22_opcode_info.hpp"
#include "bus.hpp"
#include "dma.hpp"
#include "logging_options.hpp"

constexpr int LOG_EMULATION_MODE = false;

namespace {
	std::string byte_hex(u8 b) {
		std::ostringstream s;
		s << std::uppercase << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(b);
		return s.str();
	}
	std::string word_hex(u16 w) {
		std::ostringstream s;
		s << std::uppercase << std::hex << std::setfill('0') << std::setw(4) << static_cast<int>(w);
		return s.str();
	}
	std::string long_hex(u32 a) {
		std::ostringstream s;
		s << std::uppercase << std::hex << std::setfill('0') << std::setw(6) << (a & 0xFFFFFF);
		return s.str();
	}
}

Ricoh5A22::Ricoh5A22(Bus* bus) : bus(bus) {
	ricoh_half_cycles = true;
}

void Ricoh5A22::tick_multiply_divisor() {
	if (multiplier.half_cycles_since_init || divisor.half_cycles_since_init) {
		if (multiplier.half_cycles_since_init > 0) {
			multiplier.half_cycles_since_init--;
		}
		if (divisor.half_cycles_since_init > 0) {
			divisor.half_cycles_since_init--;
		}
	}
}

void Ricoh5A22::log_ricoh() {
	if constexpr (LOG_EMULATION_MODE) {
		if (instruction_cycle == 0 && BufferOpCode < 256 && regs.emulation_mode) {
			if (std::find(emulation_mode_executed.begin(), emulation_mode_executed.end(), BufferOpCode) == emulation_mode_executed.end()) {
				emulation_mode_executed.push_back(BufferOpCode);
				std::cout << "EMULATION MODE " << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(BufferOpCode) << "\n";
			}
		}
	}
	if constexpr (SHOW_LOGS) {
		if (instruction_cycle == 0) {
			executed++;
		}
		if (instruction_cycle == 0 && BufferOpCode < 256) {
			if (executed >= 12) {
				executed = 0;
			}
			const OpCodeInfo& info = ricoh_5a22_opcode_info[BufferOpCode];
			std::cout << "[Ricoh5A22] ";
			std::cout <<
			 std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(regs.PB) << ":" <<
			 std::hex << std::uppercase << std::setw(4) << std::setfill('0') << static_cast<int>(regs.PC) << " ";
			std::cout << info.mnemonic;
			SizeType size_type = info.size_type;

			if (regs.PB == 0x00 && regs.PC == 0x000B) {
				std::abort();
			}

			bool flag = false;
			switch(size_type) {
			case SizeType::Fixed:      flag = false;        break;
			case SizeType::MDependent: flag = get_flag_M(); break;
			case SizeType::XDependent: flag = get_flag_X(); break;
			}

			int size = flag ? info.size_when_set : info.size_when_clear;

			u16 trace_pc = regs.PC;
			u8 trace_pb = regs.PB;

			for (int i = 0; i < size - 1; i++) {
				trace_pc++;
				u8 operand = read((trace_pb << 16) | trace_pc);
				std::cout << " " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(operand);
			}
			
			std::cout
			    << "  "
			    << "A:"  << std::setw(4) << std::setfill('0') << std::hex << std::uppercase << regs.A
			    << " "
			    << "X:"  << std::setw(4) << std::setfill('0') << regs.X
			    << " "
			    << "Y:"  << std::setw(4) << std::setfill('0') << regs.Y
			    << " "
			    << "S:"  << std::setw(4) << std::setfill('0') << regs.S
			    << " "
			    << "D:"  << std::setw(4) << std::setfill('0') << regs.D
			    << " "
			    << "DB:" << std::setw(2) << std::setfill('0') << static_cast<int>(regs.DB)
			    << " "
			    << "P:"  << std::setw(2) << std::setfill('0') << static_cast<int>(regs.P)
			    << " "
			    << "V:"  << std::dec << static_cast<int>(ppu->get_vcounter())
			    << " "
			    << "H:"  << std::dec << static_cast<int>(ppu->get_hcounter());

			std::cout << '\n';
		}
	}
}

void Ricoh5A22::tick_component() { // when the component is ticked, it does a half tick in actuality
	// HDMA will suspend both of these through use of a cycle-penalty mechanism (HDMA is not cycle-stepped, unlike GPDMA)
	if (first_tick) {
		log_ricoh();
		first_tick = false;
	}	
	if (dma->gpdma_active) {
		dma->tick_gpdma();
		this->add_cycles(1);
		return;
	}
	if (dma->gpdma_pending) {
		tick_cpu();
		i64 alignment = (8 - (this->cycle & 7)) & 7;
		this->add_cycles(alignment);
		dma->gpdma_init();
		return;
	}
	tick_cpu();
}

void Ricoh5A22::reset() {
	return;
}

void Ricoh5A22::connect_dma(DMA* dma) {
	this->dma = dma;
	(this->dma)->connect_bus(bus);
	(this->dma)->connect_cpu_cycle_counter(&this->cycle);
}

void Ricoh5A22::initialise() {
	u8 lo = read(0x00FFFC);
	u8 hi = read(0x00FFFD);

	std::cout << std::hex << "RESET LO: " << (int)lo << std::endl;
	std::cout << std::hex << "RESET HI: " << (int)hi << std::endl;

	regs.PB = 0;
	regs.PC = (hi << 8) | lo;

	regs.P = 0x34;
	regs.S = 0x01FF;
	regs.emulation_mode = true;
	BufferOpCode = read(regs.PC);

	cycle = 0;
	
	mregs.RDNMI = mregs.RDNMI & 0x7F;
	mregs.TIMEUP = mregs.TIMEUP & 0x7F;
	mregs.VTIMEL = 0xFF;
	mregs.VTIMEH = 0x01;
	mregs.HTIMEL = 0xFF;
	mregs.HTIMEH = 0x01;
	mregs.NMITIMEN = 0x00;
	mregs.WRIO = 0xFF;

	cycle = 0;
	return;
}

void Ricoh5A22::log() {
	std::cout << "PC:PB: " << std::hex << std::setw(2) << std::setfill('0') << (int)regs.PB << ":"
	                       << std::hex << std::setw(4) << std::setfill('0') << (int)regs.PC << " "
	          << "OP: "    << std::hex << std::setw(2) << std::setfill('0') << (int)BufferOpCode << " "
	          << "CYC: "   << std::dec << (int)instruction_cycle
	          << "\n";
}

u8 Ricoh5A22::read(u32 addr) {
	return bus->read(addr);
}

void Ricoh5A22::write(u32 addr, u8 value) {
	bus->write(addr, value);
}

void Ricoh5A22::enable_test_mode() {
	bus->enable_test_mode();
}

void Ricoh5A22::disable_test_mode() {
	bus->disable_test_mode();
}

void Ricoh5A22::reset_test_memory() {
	bus->reset_test_memory();
}

u8 Ricoh5A22::test_peek(u32 addr) {
	return bus->test_peek(addr);
}

void Ricoh5A22::test_poke(u32 addr, u8 value) {
	bus->test_poke(addr, value);
}

void Ricoh5A22::set_fastrom_from_bus(bool fastrom_enabled) {
	bus->set_fastrom(fastrom_enabled);
}

u8 Ricoh5A22::get_open_bus() {
	return open_bus;
}

u16 Ricoh5A22::get_nmi_vector(bool is_native) {
	return is_native ? 0xFFEA : 0xFFFA;
}

u16 Ricoh5A22::get_irq_vector(bool is_native) {
	return is_native ? 0xFFEE : 0xFFFE;
}

u8 Ricoh5A22::read_vector(u16 address) {
	u8 vector;
	if (bus->has_sa1() && bus->snes_vector_override(address, vector)) {
		return vector;
	}
	return read(address);
}

void Ricoh5A22::turn_subcycle_accuracy_off() {
	ricoh_half_cycles = false;
	bus->turn_spc_700_subcycle_accuracy_off();
}

void Ricoh5A22::set_is_mario_paint(bool is_mario_paint) {
	dma->set_is_mario_paint(is_mario_paint);
}