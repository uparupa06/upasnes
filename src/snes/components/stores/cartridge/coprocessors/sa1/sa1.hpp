#pragma once
#include "utility.hpp"
#include "common.hpp"
#include "core_65816.hpp"
#include <iostream>
#include <vector>
#include <array>

enum class SA1Revision {
	None,
	SA1
};

class Ricoh5A22;

constexpr u16 SA1_IRAM_START = 0x0000;
constexpr u16 SA1_IRAM_END   = 0x07FF;

constexpr u16 IO_PORT_START = 0x2200;
constexpr u16 IO_PORT_END   = 0x23FF;

constexpr u16 IRAM_START = 0x3000;
constexpr u16 IRAM_END   = 0x37FF;

constexpr u16 BWRAM_BLOCK_START = 0x6000;
constexpr u16 BWRAM_BLOCK_END   = 0x7FFF;

constexpr u16 LOROM_BLOCK_START = 0x8000;
constexpr u16 LOROM_BLOCK_END   = 0xFFFF;

constexpr u16 BWRAM_START = 0x0000;
constexpr u16 BWRAM_END   = 0xFFFF;

constexpr u16 HIROM_BLOCK_START = 0x0000;
constexpr u16 HIROM_BLOCK_END   = 0xFFFF;


constexpr u16 IO_SFR       = 0x2300;
constexpr u16 IO_CFR       = 0x2301;
constexpr u16 IO_HCR_START = 0x2302;
constexpr u16 IO_HCR_END   = 0x2303;
constexpr u16 IO_VCR_START = 0x2304;
constexpr u16 IO_VCR_END   = 0x2305;
constexpr u16 IO_MR_START  = 0x2306;
constexpr u16 IO_MR_END    = 0x230A;
constexpr u16 IO_OF        = 0x230B;
constexpr u16 IO_VDP_START = 0x230C;
constexpr u16 IO_VDP_END   = 0x230D;
constexpr u16 IO_VC        = 0x230E;


constexpr u16 IO_CCNT       = 0x2200;
constexpr u16 IO_SIE        = 0x2201;
constexpr u16 IO_SIC        = 0x2202;
constexpr u16 IO_CRV_START  = 0x2203;
constexpr u16 IO_CRV_END    = 0x2204;
constexpr u16 IO_CNV_START  = 0x2205;
constexpr u16 IO_CNV_END    = 0x2206;
constexpr u16 IO_CIV_START  = 0x2207;
constexpr u16 IO_CIV_END    = 0x2208;
constexpr u16 IO_CXB        = 0x2220;
constexpr u16 IO_DXB        = 0x2221;
constexpr u16 IO_EXB        = 0x2222;
constexpr u16 IO_FXB        = 0x2223;
constexpr u16 IO_BMAPS      = 0x2224;
constexpr u16 IO_SBWE       = 0x2226;
constexpr u16 IO_BWPA       = 0x2228;
constexpr u16 IO_SIWP       = 0x2229;

constexpr u16 IO_SCNT       = 0x2209;
constexpr u16 IO_CIE        = 0x220A;
constexpr u16 IO_CIC        = 0x220B;
constexpr u16 IO_SNV_START  = 0x220C;
constexpr u16 IO_SNV_END    = 0x220D;
constexpr u16 IO_SIV_START  = 0x220E;
constexpr u16 IO_SIV_END    = 0x220F;
constexpr u16 IO_TMC        = 0x2210;
constexpr u16 IO_CTR        = 0x2211;
constexpr u16 IO_HCNT_START = 0x2212;
constexpr u16 IO_HCNT_END   = 0x2213;
constexpr u16 IO_VCNT_START = 0x2214;
constexpr u16 IO_VCNT_END   = 0x2215;
constexpr u16 IO_BMAP       = 0x2225;
constexpr u16 IO_CBWE       = 0x2227;
constexpr u16 IO_CIWP       = 0x222A;
constexpr u16 IO_DCNT       = 0x2230;
constexpr u16 IO_DTC_START  = 0x2238;
constexpr u16 IO_DTC_END    = 0x2239;
constexpr u16 IO_BBF        = 0x223F;
constexpr u16 IO_BRF_START  = 0x2240;
constexpr u16 IO_BRF_END    = 0x224F;
constexpr u16 IO_MCNT       = 0x2250;
constexpr u16 IO_MA_START   = 0x2251;
constexpr u16 IO_MA_END     = 0x2252;
constexpr u16 IO_MB_START   = 0x2253;
constexpr u16 IO_MB_END     = 0x2254;
constexpr u16 IO_VBD        = 0x2258;
constexpr u16 IO_VDA_START  = 0x2259;
constexpr u16 IO_VDA_END    = 0x225B;

constexpr u16 IO_CDMA       = 0x2231;
constexpr u16 IO_SDA_START  = 0x2232;
constexpr u16 IO_SDA_END    = 0x2234;
constexpr u16 IO_DDA_START  = 0x2235;
constexpr u16 IO_DDA_END    = 0x2237;


constexpr u32 IRAM_SIZE  = 2048;
constexpr u32 BWRAM_SIZE = 262144; 

class SA1 final : public Core65816 {
public:
	SA1() {
		half_cycle_length = 1;
	}

	void receive_rom(std::vector<u8> rom) {
		for (auto r : rom) {
			this->rom.push_back(r);
		}

		std::cout << "SIZE OF ROM IS " << (int)(this->rom.size()) << "\n";
	}

	void reset_sa1() {
		write_CCNT(0x20);
		write_SIE(0x00);
		write_SIC(0x00);
		write_SCNT(0x00);
		write_CIE(0x00);
		write_CIC(0x00);
		write_TMC(0x00);
		write_CXB(0x00);
		write_DXB(0x01);
		write_EXB(0x02);
		write_FXB(0x03);
		write_BMAPS(0x00);
		write_BMAP(0x00);
		write_SBWE(0x00);
		write_CBWE(0x00);
		write_BWPA(0xFF);
		write_SIWP(0x00);
		write_CIWP(0x00);
		write_DCNT(0x00);
		write_CDMA(0x00);
		write_BBF(0x00);
		write_MCNT(0x00);
	}

	void release_sa1_from_reset() {
		regs = {};
		regs.PB = 0;
		regs.PC = CRV;
		regs.P = 0x34;
		regs.S = 0x01FF;
		regs.emulation_mode = true;
		nmi_level = false;
		instruction_cycle = 0;
		waiting = false;
		nmi_line = false;
		BufferOpCode = read(CRV);
		first_tick = true;
	}

	// Internal SA-1 reads/writes
	u8 read(u32 addr) override {
		SNESAddress address = to_snes_address(addr);
		u8 quadrant = get_quadrant(address.bank);
		u8 value = open_bus;
		switch (quadrant) {
			case 1:
			case 3:
				if (address.offset >= SA1_IRAM_START && address.offset <= SA1_IRAM_END) {
					value = read_iram(address);
				}
				else if (address.offset >= IO_PORT_START && address.offset <= IO_PORT_END) {
					value = read_io(address);
				}
				else if (address.offset >= IRAM_START && address.offset <= IRAM_END) {
					value = read_iram(address);
				}
				else if (address.offset >= BWRAM_BLOCK_START && address.offset <= BWRAM_BLOCK_END) {
					value = read_bwram_block(address);
				}
				else if (address.offset >= LOROM_BLOCK_START && address.offset <= LOROM_BLOCK_END) {
					value = read_lorom_block(address);
				}
				break;
			case 2:
				if (address.bank >= 0x40 && address.bank <= 0x4F) {
					value = read_full_bwram(address);
				}
				else if (address.bank >= 0x60 && address.bank <= 0x6F) {
					value = read_bwram_bitmap(address);
				}
				break;
			case 4:
				value = read_hirom_block(address);
				break;
			default:
				break;
		}
		open_bus = value;
		return value;
	}

	void write(u32 addr, u8 value) override {
		SNESAddress address = to_snes_address(addr);
		u8 quadrant = get_quadrant(address.bank);
		open_bus = value;
		switch (quadrant) {
			case 1:
			case 3:
				if (address.offset >= SA1_IRAM_START && address.offset <= SA1_IRAM_END) {
					write_iram(address, value);
					return;
				}
				else if (address.offset >= IO_PORT_START && address.offset <= IO_PORT_END) {
					write_io(address, value);
					return;
				}
				else if (address.offset >= IRAM_START && address.offset <= IRAM_END) {
					write_iram(address, value);
					return;
				}
				else if (address.offset >= BWRAM_BLOCK_START && address.offset <= BWRAM_BLOCK_END) {
					write_bwram_block(address, value);
					return;
				}
				break;
			case 2:
				if (address.bank >= 0x40 && address.bank <= 0x4F) {
					write_full_bwram(address, value);
					return;
				}
				else if (address.bank >= 0x60 && address.bank <= 0x6F) {
					write_bwram_bitmap(address, value);
				}
				break;
			default:
				break;
		}
	}

	// SNES-side reads/writes
	u8 communication_read(SNESAddress addr) override {
		u8 quadrant = get_quadrant(addr.bank);
		u8 value = open_bus;
		switch (quadrant) {
			case 1:
			case 3:
				if (addr.offset >= IO_PORT_START && addr.offset <= IO_PORT_END) {
					value = read_io(addr, true);
				}
				else if (addr.offset >= IRAM_START && addr.offset <= IRAM_END) {
					value = read_iram(addr, true);
				}
				else if (addr.offset >= BWRAM_BLOCK_START && addr.offset <= BWRAM_BLOCK_END) {
					value = read_bwram_block(addr, true);
				}
				else if (addr.offset >= LOROM_BLOCK_START && addr.offset <= LOROM_BLOCK_END) {
					value = read_lorom_block(addr, true);
				}
				break;
			case 2:
				value = read_full_bwram(addr, true);
				break;
			case 4:
				value = read_hirom_block(addr, true);
				break;
			default:
				break;
		}
		open_bus = value;
		return value;
	}

	void communication_write(SNESAddress addr, u8 value) override {
		u8 quadrant = get_quadrant(addr.bank);
		open_bus = value;

		switch (quadrant) {
			case 1:
			case 3:
				if (addr.offset >= IO_PORT_START && addr.offset <= IO_PORT_END) {
					write_io(addr, value, true);
					return;
				}
				else if (addr.offset >= IRAM_START && addr.offset <= IRAM_END) {
					write_iram(addr, value, true);
					return;
				}
				else if (addr.offset >= BWRAM_BLOCK_START && addr.offset <= BWRAM_BLOCK_END) {
					write_bwram_block(addr, value, true);
					return;
				}
				break;
			case 2:
				write_full_bwram(addr, value, true);
				return;
			default:
				break;
		}
	}

	void tick_component() override {
		if (!snes_to_sa1_reset && !snes_to_sa1_wait) {
			if (first_tick) {
				log_sa1();
				first_tick = false;
			}
			tick_cpu();
		} else {
			cycle += 2;
		}
	}

	i64 get_coprocessor_cycle() {
		return cycle;
	}

	// NEED TO FILL THESE IN EVENTUALLY
	bool irq_asserted() override {
		return (snes_irq && snes_irq_enable) || (timer_irq && timer_irq_enable) || (dma_irq && dma_irq_enable);
	}

	void log_sa1();

	void on_instruction_start() override {
		log_sa1();
	}

	// sa1.cpp

	SNESAddress map_bwram_block(SNESAddress addr, bool is_snes);

	u8 read_io(SNESAddress addr, bool is_snes = false);
	u8 read_iram(SNESAddress addr, bool is_snes = false);
	u8 read_bwram_block(SNESAddress addr, bool is_snes = false);
	u8 read_lorom_block(SNESAddress addr, bool is_snes = false);
	u8 read_full_bwram(SNESAddress addr, bool is_snes = false);
	u8 read_hirom_block(SNESAddress addr, bool is_snes = false);

	void write_io(SNESAddress addr, u8 value, bool is_snes = false);
	void write_iram(SNESAddress addr, u8 value, bool is_snes = false);
	void write_bwram_block(SNESAddress addr, u8 value, bool is_snes = false);
	void write_full_bwram(SNESAddress addr, u8 value, bool is_snes = false);
		
	// BWRAM Bitmap view
	u8 read_bwram_bitmap(SNESAddress addr);
	void write_bwram_bitmap(SNESAddress addr, u8 value);

	// Timer
	void reset_timer() {
		std::cout << "TIMER RESET UNIMPLEMENTED\n";
	}

	// DMA
	void do_sa1_dma();
	u8 read_ccdma();
	void do_character_conversion();
	void semi_automatic_character_conversion();

	// Arithmetic
	i64 accumulator = 0;

	void reset_sum() {
		accumulator = 0;
	}

	i32 multiply_result = 0;

	i16 division_result = 0;
	u16 division_remainder = 0;

	void do_arithmetic() {
		if (cumulative) {
			i64 r = mr + (i64)ma * (i16)mb_multiply;
			OF = r > 0x7FFFFFFFFFLL || r < -0x8000000000LL;
			r &= 0xFFFFFFFFFFLL;
			if (r & 0x8000000000LL) {
				r -= 0x10000000000LL;
			}
			mr = r;
		} else if (divide) {
			if (mb_divide == 0) {
				u16 q = ma < 0 ? 1 : 0xFFFF;
				u16 rem = ma < 0 ? -ma : ma;
				mr = ((i64)rem << 16) | q;
			} else {
				i32 q = ma / (i32)mb_divide;
				i32 rem = ma % (i32)mb_divide;
				if (rem < 0) {
					rem += mb_divide;
					q -= 1;
				}
				mr = ((i64)(u16)rem << 16) | (u16)q;
			}
		} else {
			mr = (i64)ma * (i16)mb_multiply;
		}
	}

	u8 read_vector(u16 offset) override {
		switch(offset) {
			case 0xFFEA:
			case 0xFFFA:
				return CNV & 0xFF;
			case 0xFFEB:
			case 0xFFFB:
				return CNV >> 8;

			case 0xFFEE:
			case 0xFFFE:
				return CIV & 0xFF;
			case 0xFFEF:
			case 0xFFFF:
				return CIV >> 8;

			case 0xFFFC:
				return CRV & 0xFF;

			case 0xFFFD:
				return CRV >> 8;

			default:
				return read(offset);
		}
	}

	u16 get_SNV() {
		return SNV;
	}

	u16 get_SIV() {
		return SIV;
	}

	void connect_cpu(Ricoh5A22* cpu) {
		this->cpu = cpu;
	}

	void signal_snes_irq();
	void unsignal_snes_irq();

	bool snes_vector_override(u16 offset, u8& output) {
		switch (offset) {
			case 0xFFEA:
				if (snes_nmi_vector) {
					output = SNV & 0xFF;
					return true;
				}
				break;

			case 0xFFEB:
				if (snes_nmi_vector) {
					output = SNV >> 8;
					return true;
				}
				break;

			case 0xFFEE:
				if (snes_irq_vector) {
					output = SIV & 0xFF;
					return true;
				}
				break;

			case 0xFFEF:
				if (snes_irq_vector) {
					output = SIV >> 8;
					return true;
				}
				break;

			default:
				return false;
		}
		return false;
	}

	void update_snes_irq() {
		if ((sa1_to_snes_irq && snes_from_sa1_irq_enable) || (ccdma_irq && snes_ccdma_irq_enable)) {
			signal_snes_irq();
		} else {
			unsignal_snes_irq();
		}
	}

	bool nmi_level = false;

	void update_sa1_nmi() {
		bool level = snes_nmi && snes_nmi_enable;
		if (level && !nmi_level) {
			nmi_line = true;
		}
		nmi_level = level;
	}

	// Unused (not needed but can't keep these pure)

	void enable_test_mode() override { return; }
	void disable_test_mode() override { return; }
	void reset_test_memory() override { return; }
	u8 test_peek(u32 addr) override { return 0; }
	void test_poke(u32 addr, u8 value) override { return; }

private:
	SA1Revision revision = SA1Revision::None;

	std::vector<u8> rom {};
	std::array<u8, IRAM_SIZE> iram {};
	std::array<u8, BWRAM_SIZE> bwram {};

	u8 open_bus = 0;

	bool sa1_running = true;

	// WRITE-ONLY REGISTERS

	// SNES-side registers

	// CCNT
	u8 snes_to_sa1_message = 0;
	bool snes_to_sa1_nmi = false;
	bool snes_to_sa1_reset = false;
	bool snes_to_sa1_wait = false;
	bool snes_to_sa1_irq = false;
	bool irq_line = false;

	void write_CCNT(u8 value) {

		bool old_reset = snes_to_sa1_reset;
		bool old_nmi = snes_to_sa1_nmi;
		
		snes_to_sa1_message = value & 0xF;
		snes_to_sa1_nmi = (value >> 4) & 1;
		snes_to_sa1_reset = (value >> 5) & 1;
		snes_to_sa1_wait = (value >> 6) & 1;
		snes_to_sa1_irq = (value >> 7) & 1;

		if (old_reset && !snes_to_sa1_reset) {
			release_sa1_from_reset();
		}

		if (snes_to_sa1_irq) {
			snes_irq = true;
		}

		if (snes_to_sa1_nmi) {
			snes_nmi = true;
		}

		update_sa1_nmi();
	}

	// SIE
	bool snes_ccdma_irq_enable = false;
	bool snes_from_sa1_irq_enable = false;

	void write_SIE(u8 value) {
		snes_ccdma_irq_enable = (value >> 5) & 1;
		snes_from_sa1_irq_enable = (value >> 7) & 1;
		update_snes_irq();
	}

	// SIC
	bool snes_ccdma_irq_acknowledge = false;
	bool snes_from_sa1_irq_acknowledge = false;

	void write_SIC(u8 value) {
		snes_ccdma_irq_acknowledge = (value >> 5) & 1;
		snes_from_sa1_irq_acknowledge = (value >> 7) & 1;

		if (snes_ccdma_irq_acknowledge) {
			ccdma_irq = false;
		}
		if (snes_from_sa1_irq_acknowledge) {
			sa1_to_snes_irq = false;
		}

		update_snes_irq();
	}

	// CRV
	u16 CRV = 0;

	void write_CRV(u8 value, u16 offset) {
		if (offset - IO_CRV_START) {
			CRV = (value << 8) | (CRV & 0xFF);
		} else {
			CRV = (CRV & 0xFF00) | value;
		}
	}

	// CNV
	u16 CNV = 0;

	void write_CNV(u8 value, u16 offset) {
		if (offset - IO_CNV_START) {
			CNV = (value << 8) | (CNV & 0xFF);
		} else {
			CNV = (CNV & 0xFF00) | value;
		}
	}

	// CIV
	u16 CIV = 0;

	void write_CIV(u8 value, u16 offset) {
		if (offset - IO_CIV_START) {
			CIV = (value << 8) | (CIV & 0xFF);
		} else {
			CIV = (CIV & 0xFF00) | value;
		}
	}

	// CXB, DXB, EXB, FXB
	u8 c_rom_bank = 0;
	u8 d_rom_bank = 0;
	u8 e_rom_bank = 0;
	u8 f_rom_bank = 0;

	// if false, then just HiROM, if true, then both HiROM and LoROM
	bool c_to_lorom = false;
	bool d_to_lorom = false;
	bool e_to_lorom = false;
	bool f_to_lorom = false;

	void write_CXB(u8 value) {
		c_rom_bank = value & 7;
		c_to_lorom = (value >> 7) & 1;
	}

	void write_DXB(u8 value) {
		d_rom_bank = value & 7;
		d_to_lorom = (value >> 7) & 1;
	}

	void write_EXB(u8 value) {
		e_rom_bank = value & 7;
		e_to_lorom = (value >> 7) & 1;
	}

	void write_FXB(u8 value) {
		f_rom_bank = value & 7;
		f_to_lorom = (value >> 7) & 1;
	}

	// BMAPS
	u8 snes_bwram_block = 0;

	void write_BMAPS(u8 value) {
		snes_bwram_block = value & 0x1F;
	}

	// SBWE
	bool snes_bwram_write_enable = false;

	void write_SBWE(u8 value) {
		snes_bwram_write_enable = (value >> 7) & 1;
	}

	// BWPA
	u8 write_protected_area_size = 0;

	void write_BWPA(u8 value) {
		write_protected_area_size = value & 0x0F;
	}

	// SIWP
	u8 SIWP = 0;

	void write_SIWP(u8 value) {
		SIWP = value;
	}

	// SA1-side registers

	// SCNT
	u8 sa1_to_snes_message = 0;
	bool snes_nmi_vector = false;
	bool snes_irq_vector = false;
	bool sa1_to_snes_irq = false;

	void write_SCNT(u8 value) {
		sa1_to_snes_message = (value & 0x0F);
		snes_nmi_vector = (value >> 4) & 1;
		snes_irq_vector = (value >> 6) & 1;
		
		if (value & 0x80) {
			sa1_to_snes_irq = (value >> 7) & 1;
		}

		update_snes_irq();
	}

	// CIE
	bool snes_nmi_enable  = false;
	bool dma_irq_enable   = false;
	bool timer_irq_enable = false;
	bool snes_irq_enable  = false;

	void write_CIE(u8 value) {
		snes_nmi_enable  = (value >> 4) & 1;
		dma_irq_enable   = (value >> 5) & 1;
		timer_irq_enable = (value >> 6) & 1;
		snes_irq_enable  = (value >> 7) & 1;
	
		update_sa1_nmi();
	}

	// CIC
	bool snes_nmi_acknowledge  = false;
	bool dma_irq_acknowledge   = false;
	bool timer_irq_acknowledge = false;
	bool snes_irq_acknowledge  = false;

	void write_CIC(u8 value) {
		snes_nmi_acknowledge  = (value >> 4) & 1;
		dma_irq_acknowledge   = (value >> 5) & 1;
		timer_irq_acknowledge = (value >> 6) & 1;
		snes_irq_acknowledge  = (value >> 7) & 1;
	
		if (snes_nmi_acknowledge) {
			snes_nmi = false;
		}
		if (dma_irq_acknowledge) {
			dma_irq = false;
		}
		if (timer_irq_acknowledge) {
			timer_irq = false;
		}
		if (snes_irq_acknowledge) {
			snes_irq = false;
		}

		update_sa1_nmi();
	}


	// SNV
	u16 SNV = 0;

	void write_SNV(u8 value, u16 offset) {
		if (offset - IO_SNV_START) {
			SNV = (value << 8) | (SNV & 0xFF);
		} else {
			SNV = (SNV & 0xFF00) | value;
		}
	}

	// SIV
	u16 SIV = 0;

	void write_SIV(u8 value, u16 offset) {
		if (offset - IO_SIV_START) {
			SIV = (value << 8) | (SIV & 0xFF);
		} else {
			SIV = (SIV & 0xFF00) | value;
		}
	}

	// TMC
	bool HEN = false;
	bool VEN = false;
	bool timer_mode = false;

	void write_TMC(u8 value) {
		HEN = value & 1;
		VEN = (value >> 1) & 1;
		timer_mode = (value >> 7) & 1;
	}

	// CTR

	void write_CTR(u8 value) {
		reset_timer();
	}

	// HCNT
	u16 HCNT = 0;

	void write_HCNT(u8 value, u16 offset) {
		if (offset - IO_HCNT_START) {
			HCNT = ((value & 1) << 8) | (HCNT & 0xFF);
		} else {
			HCNT = (HCNT & 0x0100) | value;
		}
	}

	// VCNT
	u16 VCNT = 0;

	void write_VCNT(u8 value, u16 offset) {
		if (offset - IO_VCNT_START) {
			VCNT = ((value & 1) << 8) | (VCNT & 0xFF);
		} else {
			VCNT = (VCNT & 0x0100) | value;
		}
	}

	// BMAP
	u8 sa1_bwram_block = 0;
	bool sa1_bwram_source = false;

	void write_BMAP(u8 value) {
		sa1_bwram_block = value & 0x7F;
		sa1_bwram_source = (value >> 7) & 1;
	}

	// CBWE
	bool sa1_bwram_write_enable = false;

	void write_CBWE(u8 value) {
		sa1_bwram_write_enable = (value >> 7) & 1;
	}

	// CIWP
	u8 CIWP = 0;

	void write_CIWP(u8 value) {
		CIWP = value;
	}

	// DCNT
	u8 dma_source_device = 0;
	bool dma_destination_device = false;
	bool dma_char_conversion_type = false;
	bool dma_char_conversion_enable = false;
	bool dma_priority = false;
	bool dma_enable = false;
	bool ccdma_active = false;

	void write_DCNT(u8 value) {
		dma_source_device = value & 3;
		dma_destination_device = (value >> 2) & 1;
		dma_char_conversion_type = (value >> 4) & 1;
		dma_char_conversion_enable = (value >> 5) & 1;
		dma_priority = (value >> 6) & 1;
		dma_enable = (value >> 7) & 1;
		if (!dma_enable) {
			semi_auto_line = 0;
		}
	}

	// DTC
	u16 DTC  = 0;

	void write_DTC(u8 value, u16 offset) {
		if (offset - IO_DTC_START) {
			DTC = ((value & 1) << 8) | (DTC & 0xFF);
		} else {
			DTC = (DTC & 0xFF00) | value;
		}
	}

	// BBF
	bool bwram_bitmap_format = false;

	void write_BBF(u8 value) {
		bwram_bitmap_format = (value >> 7) & 1;
	}

	// BRF
	u8 brf[16] {};

	void write_BRF(u8 value, u16 offset) {
		brf[offset & 0xF] = value;

		bool cc2 = dma_enable && dma_char_conversion_enable && !dma_char_conversion_type;
		if (cc2 && (offset == 0x2247 || offset == 0x224F)) {
			semi_automatic_character_conversion();
		}
	}

	// MCNT
	i64 mr = 0;
	bool cumulative = false;
	bool divide = false;

	void write_MCNT(u8 value) {
		cumulative = value & 2;
		divide = (value & 1) && !cumulative;
		if (cumulative) {
			mr = 0;
			OF = false;
		}
	}

	// MA
	u16 ma_tmp = 0;
	i16 ma = 0;

	void write_MA(u8 value, u16 offset) {
		if (offset - IO_MA_START) {
			ma_tmp = (value << 8) | (ma_tmp & 0xFF);
		} else {
			ma_tmp = (ma_tmp & 0xFF00) | value;
		}

		ma = static_cast<i16>(ma_tmp);
	}

	// MB
	u16 mb_divide = 0;
	i16 mb_multiply = 0;

	void write_MB(u8 value, u16 offset) {
		if (offset - IO_MB_START) {
			mb_divide = (value << 8) | (mb_divide & 0xFF);
		} else {
			mb_divide = (mb_divide & 0xFF00) | value;
		}

		mb_multiply = static_cast<i16>(mb_divide);

		if (offset - IO_MB_START) {
			do_arithmetic();
		}
	}

	// VBD
	u8 vbd_data_length = 0;
	bool vbd_data_read_mode = false;

	void write_VBD(u8 value) {
		vbd_data_length = value & 0xFF;
		vbd_data_read_mode = (value >> 7) & 1;
	}

	// VDA
	u32 VDA = 0;

	void write_VDA(u8 value, u16 offset) {
		switch (offset - IO_VDA_START) {
			case 0:
				VDA = (VDA & 0xFFFF00) | value;
				break;
			case 1:
				VDA = (VDA & 0xFF00FF) | (value << 8);
				break;
			case 2:
				VDA = (VDA & 0x00FFFF) | (value << 16);
				break;
			default:
				break;
		}
	}

	// Both

	// CDMA
	u8 colour_depth = 0;
	u8 virtual_vram_width = 0;
	bool terminate_character_conversion_1 = false;

	int ccdma_src = 0;
	int ccdma_dst = 0;
	int ccdma_base_src = 0;
	int ccdma_base_dst = 0;
	int ccdma_tile = 0;

	int semi_auto_line = 0;

	int ccdma_reading_src = 0;
	int ccdma_bytes_to_read = 0;

	void write_CDMA(u8 value) {
		colour_depth = value & 3;
		virtual_vram_width = (value >> 2) & 7;
		terminate_character_conversion_1 = (value >> 7) & 1;

		if (terminate_character_conversion_1) {
			dma_char_conversion_enable = false;
			dma_enable = false;
			ccdma_active = false;
			std::cout << "DISABLED DMA\n";
		}
	}

	// SDA
	u32 SDA = 0;
	u32 sda_memory_address = 0;
	u32 sda_bwram_offset = 0;
	u16 sda_iram_offset = 0;

	void write_SDA(u8 value, u16 offset) {
		switch (offset - IO_SDA_START) {
			case 0:
				SDA = (SDA & 0xFFFFFF00) | value;
				break;
			case 1:
				SDA = (SDA & 0xFFFF00FF) | (value << 8);
				break;
			case 2:
				SDA = (SDA & 0xFF00FFFF) | (value << 16);
				break;
			default:
				break;
		}

		sda_memory_address = SDA & 0xFFFFFF;
		sda_bwram_offset = SDA & 0x3FFFF;
		sda_iram_offset = SDA & 0x7FF;
	}

	// DDA
	u32 DDA = 0;
	u32 dda_bwram_offset = 0;
	u16 dda_iram_offset = 0;

	void write_DDA(u8 value, u16 offset) {
		switch (offset - IO_DDA_START) {
			case 0:
				DDA = (DDA & 0xFFFFFF00) | value;
				break;
			case 1:
				DDA = (DDA & 0xFFFF00FF) | (value << 8);
				break;
			case 2:
				DDA = (DDA & 0xFF00FFFF) | (value << 16);
				break;
			default:
				break;
		}

		dda_bwram_offset = DDA & 0x3FFFF;
		dda_iram_offset = DDA & 0x7FF;

		bool start_iram_dma  = (dma_destination_device == 0) && (offset - IO_DDA_START == 1);
		bool start_bwram_dma = (dma_destination_device == 1) && (offset - IO_DDA_START == 2);

		if (start_iram_dma || start_bwram_dma) {
			do_sa1_dma();
		}
	}

	// Read-only

	// SNES side

	// SFR
	bool ccdma_irq = false;

	u8 read_SFR() {
		return (sa1_to_snes_message) | (snes_nmi_vector << 4) | (ccdma_irq << 5) | (snes_irq_vector << 6) | (sa1_to_snes_irq << 7);
	}

	// VC
	u8 VC = 0;

	u8 read_VC() {
		return VC;
	}


	// SA1 side

	// CFR
	bool snes_nmi  = false; // triggered by 2200 bit 4, which is snes_to_sa1_nmi
	bool dma_irq   = false; // triggered by DMA finished
	bool timer_irq = false; // triggered by timer
	bool snes_irq  = false; // triggered by 2200 bit 7, which is snes_to_sa1_irq

	u8 read_CFR() {
		return (snes_to_sa1_message) | (snes_nmi << 4) | (dma_irq << 5) | (timer_irq << 6) | (snes_irq << 7);
	}

	// HCR

	u8 latched_hcr_msb = 0;
	u8 latched_vcr_lsb = 0;
	u8 latched_vcr_msb = 0;

	u8 read_HCR(u16 offset) {
		if (offset - IO_HCR_START) {
			return latched_hcr_msb;
		} else {
			latched_hcr_msb = (HCNT >> 8) & 0xFF;
			latched_vcr_lsb = VCNT & 0xFF;
			latched_vcr_msb = (VCNT >> 8) & 0xFF;
			return HCNT & 0xFF;
		}
	}

	// VCR
	u8 read_VCR(u16 offset) {
		if (offset - IO_VCR_START) {
			return latched_vcr_msb;
		} else {
			return latched_vcr_lsb;
		}
	}

	// MR
	u8 read_MR(u16 offset) {
		return (mr >> (8 * (offset - IO_MR_START))) & 0xFF;
	}

	// OF
	bool OF = false;

	u8 read_OF() {
		return (OF << 7);
	}

	// VDP
	u16 VDP = 0;

	u8 read_VDP(u16 offset) {
		if (offset - IO_VDP_START) {
			return (VDP >> 8) & 0xFF;
		} else {
			return VDP & 0xFF;
		}
	}

	Ricoh5A22* cpu = nullptr;

	bool first_tick = true;
	int executed = 0;
	std::vector<u8> emulation_mode_executed {};
};