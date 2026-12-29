#pragma once
#include "common.hpp"
#include <cstdint>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <iomanip>

// I AM COUNTING ST018 HERE, BUT I WILL ACTUALLY MAKE THAT A SEPARATE THING (AT THE VERY VERY END)

enum class DSPRevision {
	None,
	DSP1, // DSP1A is equivalent to DSP1
	DSP1B,
	DSP2,
	DSP3,
	DSP4,
	ST010,
	ST011,
	ST018 // Uses ARM
};

constexpr i64 DSP_CLOCK   = 7600000;
constexpr i64 ST010_CLOCK = 10000000;
constexpr i64 ST011_CLOCK = 15000000;

class Ricoh5A22;

struct DSPFlag {
	bool S0  = false;
	bool Z   = false;
	bool C   = false;
	bool OV0 = false;
	bool S1  = false;
	bool OV1 = false;
};

class DSP {
public:
	DSP() { 
		initialise();
	}

	void initialise() {
		cycle = 0;
		PC = 0;
		DP = 0;
		RP = 0;
		sp = 0;

		flag_a.S0  = false;
		flag_a.Z   = false;
		flag_a.C   = false;
		flag_a.OV0 = false;
		flag_a.S1  = false;
		flag_a.OV1 = false;

		flag_b.S0  = false;
		flag_b.Z   = false;
		flag_b.C   = false;
		flag_b.OV0 = false;
		flag_b.S1  = false;
		flag_b.OV1 = false;

		std::fill(data_ram.begin(), data_ram.end(), 0);

		K = 0;
		L = 0;
		kl2 = 0;
		acc_a = 0;
		acc_b = 0;
		TR = 0;
		TRB = 0;
		DR = 0;
		SO = 0;
		SI = 0;
		jumped = false;

		RQM = 0;
		DRS = 0;
		DRC = 0;
		DMA = 0;
		SIC = 0;
		SOC = 0;
		EI = 0;
		P0 = 0;
		P1 = 0;
		USF0 = 0;
		USF1 = 0;
	}

	bool is_mad_2() {
		// WILL NEED TO CREATE DATABASE
		return false;
	}

	// Not considering LoROM (2MB) type, as no games use it
	bool is_DR(SNESAddress address) {
		uint8_t bank   = address.bank & 0x7F; // mirroring
		uint16_t offset = address.offset;
		
		if (revision == DSPRevision::ST010 || revision == DSPRevision::ST011) {
			return ((bank & 0xF0) == 0x60) && offset == 0x0000;
		}
		if (is_hirom) {
			return ((!is_mad_2() && bank <= 0x1F) || (is_mad_2() && bank <= 0x0F)) && offset >= 0x6000 && offset <= 0x6FFF;
		}
		return ((!has_sram && bank >= 0x30 && bank <= 0x3F) || (has_sram && bank >= 0x20 && bank <= 0x3F)) && offset >= 0x8000 && offset <= 0xBFFF;
	}

	bool is_SR(SNESAddress address) {
		uint8_t bank   = address.bank & 0x7F; // mirroring
		uint16_t offset = address.offset;
		
		if (revision == DSPRevision::ST010 || revision == DSPRevision::ST011) {
			return ((bank & 0xF0) == 0x60) && offset == 0x0001;
		}
		if (is_hirom) {
			return ((!is_mad_2() && bank <= 0x1F) || (is_mad_2() && bank <= 0x0F)) && offset >= 0x7000 && offset <= 0x7FFF;
		}
		return ((!has_sram && bank >= 0x30 && bank <= 0x3F) || (has_sram && bank >= 0x20 && bank <= 0x3F)) && offset >= 0xC000 && offset <= 0xFFFF;
	}

	bool is_ST_RAM(SNESAddress address) {
		uint8_t bank = address.bank & 0x7F;
		uint16_t offset = address.offset;

		return (revision == DSPRevision::ST010 || revision == DSPRevision::ST011) && (bank >= 0x68 && bank <= 0x6F) && offset <= 0x0FFF;
	}

	bool handles(SNESAddress address) {
		return is_DR(address) || is_SR(address) || is_ST_RAM(address);
	}

	// read-write stuff
	u8 snes_read(SNESAddress address) {
		if (is_ST_RAM(address)) {
			uint16_t value = data_ram[address.offset >> 1];
			return (address.offset & 1) ? (value >> 8) : (value & 0xFF);
		}
		if (is_SR(address)) {
			return (get_SR() >> 8) & 0xFF;
		}
		if (is_DR(address)) {
			return get_DR();
		}
		return 0x00;
	}

	void snes_write(SNESAddress address, u8 value) {
		if (is_ST_RAM(address)) {
			uint16_t& word = data_ram[address.offset >> 1];
			if (address.offset & 1) {
				word = (value << 8) | (word & 0xFF);
			} else {
				word = (word & 0xFF00) | value;
			}
			return;
		}
		if (is_DR(address)) {
			set_DR(value);
			return;
		}
	}

	// Creating dsp, loading dumps etc.
	void build_dsp(uint16_t checksum, uint16_t complement) {
		std::string firmware_name;

		switch (revision) {
			case DSPRevision::DSP1:  firmware_name = "dsp1.rom";  break;
			case DSPRevision::DSP1B: firmware_name = "dsp1b.rom"; break;
			case DSPRevision::DSP2:  firmware_name = "dsp2.rom";  break;
			case DSPRevision::DSP3:  firmware_name = "dsp3.rom";  break;
			case DSPRevision::DSP4:  firmware_name = "dsp4.rom";  break;
			case DSPRevision::ST010: firmware_name = "st010.rom"; break;
			case DSPRevision::ST011: firmware_name = "st011.rom"; break;
			case DSPRevision::ST018: firmware_name = "st018.rom"; break;
			default:
				firmware_name = "dsp1.rom";
				break;
		}

		std::string path = "firmware/" + firmware_name;
		std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
		if (!file) {
			throw std::runtime_error("Dump of " + firmware_name + " is missing. Please provide the bsnes dump in the firmware folder under that name.\n");
		}

		std::streamsize size = file.tellg();
		file.seekg(0, std::ios::beg);

		std::vector<u8> data(static_cast<size_t>(size));
		file.read(reinterpret_cast<char*>(data.data()), size);

		if (file.gcount() != size) {
			throw std::runtime_error("Failed to read entire dump.");
		}

		// READING DUMPS INTO PROGRAM AND DATA ROM VECTORS

		int program_words = 2048;
		int data_words = 1024;
		int ram_words = 256;

		if (revision == DSPRevision::ST010 || revision == DSPRevision::ST011) {
			program_words = 16384;
			data_words = 2048;
			ram_words = 2048;
		}

		int expected_size = program_words * 3 + data_words * 2;
		if (data.size() != expected_size) {
			throw std::runtime_error("ROM DUMP for " + firmware_name + " is of an unexpected size.\n");
		}

		program_rom.clear();
		data_rom.clear();
		data_ram.clear();

		int word = 0;
		for (int i = 0; i < program_words; i++) {
			program_rom.push_back(data[word] | (data[word+1] << 8) | (data[word+2] << 16));
			word += 3;
		}
		for (int i = 0; i < data_words; i++) {
			data_rom.push_back(data[word] | (data[word+1] << 8));
			word += 2;
		}

		for (int i = 0; i < ram_words; i++) {
			data_ram.push_back(0);
		}
	}

	void set_revision(DSPRevision revision) {
		this->revision = revision;
	
		bool big = (this->revision == DSPRevision::ST010 || this->revision == DSPRevision::ST011);
		dp_mask = big ? 0x07FF : 0x00FF;
		rp_mask = big ? 0x07FF : 0x03FF;
		pc_mask = big ? 0x3FFF : 0x07FF;
		stack_depth = big ? 8 : 4;

		this_dsp_clock = DSP_CLOCK;
		if (this->revision == DSPRevision::ST010) {
			this_dsp_clock = ST010_CLOCK;
		}
		if (this->revision == DSPRevision::ST011) {
			this_dsp_clock = ST011_CLOCK;
		}
	}

	void set_mapper_type(bool is_hirom) {
		this->is_hirom = is_hirom;
	}

	void connect_cpu(Ricoh5A22* cpu) {
		this->cpu = cpu;
	}

	void set_has_sram(bool has_sram) {
		this->has_sram = has_sram;
	}

	i64 get_coprocessor_cycle() {
		return cycle * MASTER_CLOCK_NTSC / this_dsp_clock;
	}

	void tick_component() {
		cycle += 1; // Slightly overclocked, might have to change
		cpu_tick();
	}

	void advance_st011() { // Hayazashi Nidan Morita Shogi 1 relies on this fix
		cpu_tick();
		cpu_tick();
		// Game for some reason carries out a DMA transfer and the ST011 needs to be ticked during that
		// Just tick it two times, seems to work (for now?)
	}

	// dsp.cpp
	void cpu_tick();
	void do_alu(u32 instruction);
	void do_jmp(u32 instruction);
	void do_ld(u32 instruction);
	u32 get_SRC(u8 value, bool is_flag_a = false);
	void copy_to_DST(u32 SRC, u8 DST);
	u32 access_program_rom(u32 idx);
	u16 access_data_rom(u32 idx);
	u16 access_data_ram(u32 idx);
	void set_data_ram(u32 idx, u16 value);
	void do_return();

private:

	// Registers

	i64 this_dsp_clock = 0;

	u16 stack[16] = {};
	u8 sp = 0;

	u16 DP = 0; // 8-bit for rest, 11-bit for ST010/11
	u16 RP = 0; // 10-bit for rest, 11-bit for ST010/11
	u16 PC = 0; // 11-bit for rest, 14-bit for ST010/11
	
	std::vector<u16> STACK {}; // 11-bit, 4 levels for rest, 14-bit and 8 levels for ST010/11

	// Multiplier input
	u16 K = 0;
	u16 L = 0;
	i32 kl2 = 0;

	// Accumulators
	u16 acc_a = 0;
	u16 acc_b = 0;

	// Temporary storage
	u16 TR = 0;
	u16 TRB = 0;

	// FLAG_A, FLAG_B handling
	DSPFlag flag_a;
	DSPFlag flag_b;

	// SR handling
	bool P0   = false;
	bool P1   = false;
	bool EI   = false;
	bool SIC  = false;
	bool SOC  = false;
	bool DRC  = false;
	bool DMA  = false;
	bool DRS  = false;
	bool USF0 = false;
	bool USF1 = false;
	bool RQM  = false;

	u16 get_SR() {
		return (RQM << 15) | (USF1 << 14) | (USF0 << 13) | ((DRS && !DRC) << 12) | (DMA << 11) | (DRC << 10) |
		       (SOC << 9)  | (SIC << 8)   | (EI << 7)    | (P1 << 1)   | (P0 << 0);
	}

	void set_SR(u16 value) {
		USF1 = (value >> 14) & 1;
		USF0 = (value >> 13) & 1;
		DMA  = (value >> 11) & 1;
		DRC  = (value >> 10) & 1;
		SOC  = (value >> 9)  & 1;
		SIC  = (value >> 8)  & 1;
		EI   = (value >> 7)  & 1;
		P1   = (value >> 1)  & 1;
		P0   = (value >> 0)  & 1;
	}

	// DR handling

	u16 DR = 0;
	bool read_byte = false;

	u8 get_DR() {
		if (!DRC) {
			if (!DRS) {
				DRS = true;
				return DR & 0xFF;
			}
			DRS = false;
			RQM = false;
			return DR >> 8;
		}
		RQM = false;
		return DR & 0xFF;
	}

	void set_DR(u8 value) {
		if (!DRC) {
			if (!DRS) {
				DRS = true;
				DR = (DR & 0xFF00) | value;
			} else {
				DRS = false;
				RQM = false;
				DR = (value << 8) | (DR & 0x00FF);
			}
		} else {
			RQM = false;
			DR = (DR & 0xFF00) | value;
		}
	}

	void internal_set_DR(u16 value) {
		DR = value;
		RQM = true;
	}

	u16 internal_get_DR(bool no_RQM = false) {
		if (!no_RQM) {
			RQM = true;
		}
		return DR;
	}

	// SI, SO handling
	u16 SO = 0;
	u16 SI = 0;

	// Useful flags for implementation
	bool jumped = false;
	u16 dp_mask = 0x00FF;
	u16 rp_mask = 0x03FF;
	u16 pc_mask = 0x07FF;
	u8  stack_depth = 4;

	i64 cycle = 0;

	DSPRevision revision = DSPRevision::None;
	bool is_hirom = false;
	bool has_sram = false;

	Ricoh5A22* cpu = nullptr;

	std::vector<u32> program_rom {}; // u32, but it contains 24-bit words
	std::vector<u16> data_rom {};
	std::vector<u16> data_ram {};
};