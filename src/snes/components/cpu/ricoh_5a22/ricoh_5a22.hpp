#pragma once
#include <string>
#include <iostream>
#include <array>
#include "cpu.hpp"
#include "ricoh_5a22_native_optable.hpp"
#include "ricoh_5a22_emulation_optable.hpp"
#include "renderer.hpp"
#include "ppu.hpp"
#include "ricoh_5a22_opcode_info.hpp"
#include "core_65816.hpp"

// Multiplier addresses
#define WRMPYA_ADDRESS 0x4202
#define WRMPYB_ADDRESS 0x4203
#define RDMPYL_ADDRESS 0x4216
#define RDMPYH_ADDRESS 0x4217
#define MULTIPLIER_HALF_CYCLES 16
#define JOYSER0_ADDRESS 0x4016
#define JOYSER1_ADDRESS 0x4017

// Division addresses
#define WRDIVL_ADDRESS 0x4204
#define WRDIVH_ADDRESS 0x4205
#define WRDIVB_ADDRESS 0x4206
#define RDDIVL_ADDRESS 0x4214
#define RDDIVH_ADDRESS 0x4215

#define DIVISOR_HALF_CYCLES 32

// CPU register addresses
#define HVBJOY_ADDRESS 0x4212
#define JOY1L_ADDRESS 0x4218
#define JOY1H_ADDRESS 0x4219
#define JOY2L_ADDRESS 0x421A
#define JOY2H_ADDRESS 0x421B
#define WRIO_ADDRESS 0x4201
#define RDIO_ADDRESS 0x4213

// Interrupts
#define NMITIMEN_ADDRESS 0x4200
#define HTIMEL_ADDRESS 0x4207
#define HTIMEH_ADDRESS 0x4208
#define VTIMEL_ADDRESS 0x4209
#define VTIMEH_ADDRESS 0x420A
#define MEMSEL_ADDRESS 0x420D
#define RDNMI_ADDRESS 0x4210
#define TIMEUP_ADDRESS 0x4211

class Bus;
class DMA;

// The Multiplier's RDMPYH and RDMPYL also store the remainder of division by the divisor
// Multiplication takes 16 half-cycles of the CPU (not master clock)
struct Multiplier {
	u8 WRMPYA, WRMPYB; // first and second number to multiply, writing to WRDMPYB starts multiplication
	u8 RDMPYH, RDMPYL; // read result of multiplication
	i64 half_cycles_since_init = 0; // Only when this is 0 can 
	bool completed = true;
};

// Division takes 32 half-cycles of the CPU (not master clock)
struct Divisor {
	u8 WRDIVH, WRDIVL; // dividend
	u8 WRDIVB; // divisor (starts division)
	u8 RDDIVH, RDDIVL; // read result of division
	i64 half_cycles_since_init = 0;
	bool completed = true;
};

// Adding interrupt registers
struct CPURegisters {
	u8 HVBJOY;
	u8 NMITIMEN;
	u8 HTIMEL, HTIMEH;
	u8 VTIMEL, VTIMEH;
	u8 RDNMI, TIMEUP;
	u8 WRIO = 0xFF;
};

struct Port {
	u32 shift = 0xFFFF;
	u8 length = 16;
	u8 bits_read = 16;
};

struct Serial {
	bool strobe = false;
	Port port1;
	Port port2;
};

class Ricoh5A22 final : public Core65816 {
public:
	explicit Ricoh5A22(Bus* bus);

	void tick_component() override;
	
	void reset() override;
	void initialise() override;

	u8 read(u32 addr) override;

	void write(u32 addr, u8 value) override;

	// Handles CPU ports!
	u8 communication_read(SNESAddress addr) override {
		// Multiplier
		if (addr.offset == RDMPYL_ADDRESS) { return multiplier.RDMPYL; }
		if (addr.offset == RDMPYH_ADDRESS) { return multiplier.RDMPYH; }
		
		// Divisor
		if (addr.offset == RDDIVL_ADDRESS) { return divisor.RDDIVL; }
		if (addr.offset == RDDIVH_ADDRESS) { return divisor.RDDIVH; }

		// Interrupt handling
		if (addr.offset == RDNMI_ADDRESS) {
			u8 value = (mregs.RDNMI & 0x80) | (get_open_bus() & 0x70) | 0x02;
			mregs.RDNMI = mregs.RDNMI & 0x7F;
			nmi_line = false;
			return value;
		}
		if (addr.offset == TIMEUP_ADDRESS) {
			u8 value = (mregs.TIMEUP & 0x80) | (get_open_bus() & 0x7F);
			mregs.TIMEUP = mregs.TIMEUP & 0x7F;
			hv_irq_pending = false;
			return value;
		}


		if (addr.offset == HVBJOY_ADDRESS) {
			//std::cout << "READING HVBJOY AS " << std::hex << mregs.HVBJOY << "\n" ;
			if (ppu->get_auto_joypad_busy()) {
				mregs.HVBJOY = mregs.HVBJOY | 1;
			} else {
				mregs.HVBJOY = mregs.HVBJOY & ~1;
			}
			return (mregs.HVBJOY & 0xC1) | (get_open_bus() & 0x3E);
		}
		
		if (addr.offset == JOY1L_ADDRESS || addr.offset == JOY1H_ADDRESS || addr.offset == JOY2L_ADDRESS || addr.offset == JOY2H_ADDRESS ) {
			return renderer->get_joypad(addr.offset);
		}

		if (addr.offset == RDIO_ADDRESS) {
			return mregs.WRIO;
		}

		// Miscellaneous
		if (addr.offset == JOYSER0_ADDRESS) {
			update_joyser_for_mouse();
			u8 data1;
			if (joyser.strobe) {
				data1 = renderer->has_mouse() ? 0 : ((get_controller_word(1) >> 15) & 1);
			} else if (joyser.port1.bits_read < joyser.port1.length) {
				data1 = (joyser.port1.shift >> (joyser.port1.length - 1 - joyser.port1.bits_read)) & 1;
				joyser.port1.bits_read++;
			} else {
				data1 = 1;
			}
			return (get_open_bus() & 0xFC) | data1;
		}
		if (addr.offset == JOYSER1_ADDRESS) {
			update_joyser_for_mouse();
			u8 data1;
			if (joyser.strobe) {
				data1 = (get_controller_word(2) >> 15 & 1);
			} else if (joyser.port2.bits_read < joyser.port2.length) {
				data1 = (joyser.port2.shift >> (joyser.port2.length - 1 - joyser.port2.bits_read)) & 1;
				joyser.port2.bits_read++;
			} else {
				data1 = 1;
			}
			return (get_open_bus() & 0xE0) | 0x1C | data1;
		}

		return get_open_bus();
	}

	void set_fastrom_from_bus(bool fastrom_enabled);

	void communication_write(SNESAddress addr, u8 value) override {
		if (addr.offset == MEMSEL_ADDRESS) {
			fastrom_enabled = value & 1;
			set_fastrom_from_bus(fastrom_enabled);
		}

		if (addr.offset == WRIO_ADDRESS) {
			bool old_bit7 = mregs.WRIO & 0x80;
			bool new_bit7 = value & 0x80;
			if (old_bit7 && !new_bit7 && ppu) {
				ppu->latch_hv_counters();
			}
			mregs.WRIO = value;
		}

		// Multiplier
		if (addr.offset == WRMPYA_ADDRESS) { multiplier.WRMPYA = value; }
		if (addr.offset == WRMPYB_ADDRESS) { multiplier.WRMPYB = value; }
			
		if (addr.offset == WRMPYB_ADDRESS) {
			u16 result = multiplier.WRMPYA * multiplier.WRMPYB;
			multiplier.RDMPYL = get_lo(result);
			multiplier.RDMPYH = get_hi(result);
			divisor.RDDIVL = value;
			divisor.RDDIVH = 0;
			multiplier.half_cycles_since_init = MULTIPLIER_HALF_CYCLES;
			multiplier.completed = true;
		}

		// Divisor
		if (addr.offset == WRDIVH_ADDRESS) { divisor.WRDIVH = value; }
		if (addr.offset == WRDIVL_ADDRESS) { divisor.WRDIVL = value; }
		if (addr.offset == WRDIVB_ADDRESS) { divisor.WRDIVB = value; }

		if (addr.offset == WRDIVB_ADDRESS) {
			u16 dividend_value = (divisor.WRDIVH << 8) | divisor.WRDIVL;
			u8 divisor_value = divisor.WRDIVB;
			u16 result = 0xFFFF;
			u16 remainder = dividend_value;
			if (divisor_value != 0) {
				result = (unsigned int)(dividend_value) / (unsigned int)(divisor_value);
				remainder = dividend_value % divisor_value;
			}

			divisor.RDDIVL = get_lo(result);
			divisor.RDDIVH = get_hi(result);
			multiplier.RDMPYL = get_lo(remainder);
			multiplier.RDMPYH = get_hi(remainder);

			divisor.half_cycles_since_init = DIVISOR_HALF_CYCLES;
			divisor.completed = true;
		}

		// Interrupts
		if (addr.offset == NMITIMEN_ADDRESS) {
			if ((mregs.NMITIMEN & 0x30) != (value & 0x30)) {
				ppu->irq_condition_met = false;
			}
			u8 irq_bits_before = mregs.NMITIMEN & 0x30;
			bool nmi_was_enabled = nmi_enabled;
			nmi_enabled = (((value >> 7) & 0b1) == 1);
			auto_read_enabled = ((value & 0b1) == 1);
			if (auto_read_enabled) {
				ppu->enable_auto_joypad_read();
			} else {
				ppu->disable_auto_joypad_read();
			}
			this->irq_mode = (value >> 4) & 3;
			ppu->irq_mode = this->irq_mode;
			mregs.NMITIMEN = value;

			if (!nmi_was_enabled && nmi_enabled && (mregs.RDNMI & 0x80)) {
				nmi_line = true;
			}
			
			if (irq_bits_before != 0 && (value & 0x30) == 0) {
				mregs.TIMEUP = mregs.TIMEUP & ~0x80;
				hv_irq_pending = false;
			}
		}
		if (addr.offset == HTIMEL_ADDRESS) {
			mregs.HTIMEL = value;
			ppu->h_time_target = ((mregs.HTIMEH & 1) << 8) | mregs.HTIMEL;
		}
		if (addr.offset == HTIMEH_ADDRESS) {
			mregs.HTIMEH = value;
			ppu->h_time_target = ((mregs.HTIMEH & 1) << 8) | mregs.HTIMEL;
		}
		if (addr.offset == VTIMEL_ADDRESS) {
			mregs.VTIMEL = value;
			ppu->v_time_target = (mregs.VTIMEH << 8) | mregs.VTIMEL;
		}
		if (addr.offset == VTIMEH_ADDRESS) {
			mregs.VTIMEH = value & 1;
			ppu->v_time_target = (mregs.VTIMEH << 8) | mregs.VTIMEL;
		}

		if (addr.offset == JOYSER0_ADDRESS) {
			update_joyser_for_mouse();
			bool new_strobe = value & 1;
			if (new_strobe) {
				if (!renderer->has_mouse()) {
					joyser.port1.shift = get_controller_word(1);
				}
				joyser.port2.shift = get_controller_word(2);
			}
			if (joyser.strobe && !new_strobe) {
				if (renderer->has_mouse()) {
					joyser.port1.shift = renderer->latch_mouse_report();
				}
				joyser.port1.bits_read = 0;
				joyser.port2.bits_read = 0;
			}
			joyser.strobe = new_strobe;
		}
	}

	void auto_joypad_read() {
		update_joyser_for_mouse();
		joyser.port1.shift = renderer->has_mouse() ? renderer->peek_mouse_report() : get_controller_word(1);
	    joyser.port1.bits_read = 16;
	    joyser.port2.shift = get_controller_word(2);
	    joyser.port2.bits_read = 16;
	}

	void signal_nmi_start() {
		mregs.RDNMI = mregs.RDNMI | 0x80;
		if (nmi_enabled) {
			nmi_line = true;
		}
	}

	void signal_nmi_end() {
		mregs.RDNMI = 0x00;
	}

	void signal_irq() {
		mregs.TIMEUP = mregs.TIMEUP | 0x80;
		hv_irq_pending = true;
	}

	void signal_superfx_irq() {
		superfx_irq_pending = true;
	}

	void unsignal_superfx_irq() {
		superfx_irq_pending = false;
	}

	void signal_sa1_irq() {
		sa1_irq_pending = true;
	}

	void unsignal_sa1_irq() {
		sa1_irq_pending = false;
	}

	void set_hvbjoy_flag(u8 bit_mask, bool set) {
		if (set) {
			mregs.HVBJOY = mregs.HVBJOY | bit_mask;
		} else {
			mregs.HVBJOY = mregs.HVBJOY & ~bit_mask;
		}
	}

	void tick_multiply_divisor();

	void enable_test_mode();
	void disable_test_mode();
	void reset_test_memory();
	u8 test_peek(u32 addr);
	void test_poke(u32 addr, u8 value);

	void connect_renderer(Renderer* renderer) {
		this->renderer = renderer;
	}
	void connect_ppu(PPU* ppu) {
		this->ppu = ppu;
	}

	void connect_dma(DMA* dma);

	void log();

	void log_ricoh();

	u8 get_open_bus();

	u16 get_controller_word(int port) {
		update_joyser_for_mouse();
		if (!renderer) {
			return 0xFFFF;
		}
		if (port == 1) {
			if (renderer->has_mouse()) {
				return renderer->get_mouse_msb();
			}
			return ((u16)(renderer->get_joypad(JOY1H_ADDRESS)) << 8) | renderer->get_joypad(JOY1L_ADDRESS);
		}
		if (port == 2) {
			return ((u16)(renderer->get_joypad(JOY2H_ADDRESS)) << 8) | renderer->get_joypad(JOY2L_ADDRESS);
		}
		return 0x0000;
	}

	bool irq_asserted() override {
		return hv_irq_pending || superfx_irq_pending || sa1_irq_pending;
	}

	void on_half_cycle() override {
		tick_multiply_divisor();
	}

	void on_instruction_start() override {
		log_ricoh();
	}

	u16 get_nmi_vector(bool is_native = true) override;
	u16 get_irq_vector(bool is_native = true) override;
	u8 read_vector(u16 address) override;
	
	void turn_subcycle_accuracy_off();

	void turn_mouse_support_on(bool is_optional_mouse) {
		this->is_optional_mouse = is_optional_mouse;
		mouse_support = true;
		renderer->turn_mouse_support_on(is_optional_mouse);
	}

	void update_joyser_for_mouse() {
		if (!mouse_support) {
			return;
		}
		joyser.port1.length = renderer->has_mouse() ? 32 : 16;
	}

	void set_is_mario_paint(bool is_mario_paint);

private:

	Bus* bus = nullptr;

	Multiplier multiplier;
	Divisor divisor;

	CPURegisters mregs; // memory-mapped registers

	Renderer* renderer = nullptr;
	PPU* ppu = nullptr;
	DMA* dma = nullptr;

	u8 irq_mode;
	bool hv_irq_pending = false;
	bool superfx_irq_pending = false;
	bool sa1_irq_pending = false;
	bool nmi_enabled = false;
	bool auto_read_enabled = false;
	bool fastrom_enabled = false;
	bool first_tick = true;

	// For disassembler
	u8 prev_opcode = 0;
	int executed = 0;

	// Just because I am curious...
	std::vector<u8> emulation_mode_executed {}; // Seeing which emulation mode instructions actually get executed

	Serial joyser;

	bool is_optional_mouse = false;
	bool mouse_support = false;
	bool is_mario_paint = false;
};