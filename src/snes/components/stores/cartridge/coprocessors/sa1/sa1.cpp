#include <iomanip>
#include <algorithm>
#include <cstdlib>
#include "sa1.hpp"
#include "ricoh_5a22.hpp"
#include "ricoh_5a22_opcode_info.hpp"
#include "logging_options.hpp"

constexpr int LOG_EMULATION_MODE = false;

void SA1::log_sa1() {
	if constexpr (LOG_EMULATION_MODE) {
		if (instruction_cycle == 0 && BufferOpCode < 256 && regs.emulation_mode) {
			if (std::find(emulation_mode_executed.begin(), emulation_mode_executed.end(), BufferOpCode) == emulation_mode_executed.end()) {
				emulation_mode_executed.push_back(BufferOpCode);
				std::cout << "EMULATION MODE " << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(BufferOpCode) << "\n";
			}
		}
	}
	if constexpr (SHOW_SA1_LOGS) {
		if (instruction_cycle == 0) {
			executed++;
		}
		if (instruction_cycle == 0 && BufferOpCode < 256) {
			if (executed >= 12) {
				executed = 0;
			}
			const OpCodeInfo& info = ricoh_5a22_opcode_info[BufferOpCode];
			std::cout << "[SA1] ";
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
			    << "P:"  << std::setw(2) << std::setfill('0') << static_cast<int>(regs.P);

			std::cout << '\n';
		}
	}
}

SNESAddress SA1::map_bwram_block(SNESAddress addr, bool is_snes) {
	u8 block = 0;
	
	if (is_snes) {
		block = snes_bwram_block;
	} else if (sa1_bwram_source) {
		block = sa1_bwram_block;
	} else {
		block = sa1_bwram_block & 0x1F;
	}

	u8 bank = block >> 3;
	u16 offset = ((block & 7) * 0x2000) + (addr.offset & 0x1FFF);

	bank += 0x40;

	if (!is_snes && sa1_bwram_source) {
		bank += 0x20;
	}

	SNESAddress mapped_address {
		.bank = bank,
		.offset = offset
	};

	return mapped_address;
}

u8 SA1::read_io(SNESAddress addr, bool is_snes) {
	u8 value = 0;
	if (is_snes) {
		switch (addr.offset) {
		    case IO_SFR:
		        value = read_SFR();
		        break;

		    case IO_VC:
		        value = read_VC();
		        break;
		}
	} else {
		switch (addr.offset) {
		    case IO_CFR:
		        value = read_CFR();
		        break;

		    case IO_OF:
		        value = read_OF();
		        break;

		    default:
		        if (addr.offset >= IO_HCR_START && addr.offset <= IO_HCR_END) {
		            value = read_HCR(addr.offset);
		        }
		        else if (addr.offset >= IO_VCR_START && addr.offset <= IO_VCR_END) {
		            value = read_VCR(addr.offset);
		        }
		        else if (addr.offset >= IO_MR_START && addr.offset <= IO_MR_END) {
		            value = read_MR(addr.offset);
		        }
		        else if (addr.offset >= IO_VDP_START && addr.offset <= IO_VDP_END) {
		            value = read_VDP(addr.offset);
		        }
		        break;
		}
	}

	return value;
}

u8 SA1::read_iram(SNESAddress addr, bool is_snes) {
	return iram[addr.offset & 0x7FF];
}

u8 SA1::read_bwram_block(SNESAddress addr, bool is_snes) {
	SNESAddress bwram_address = map_bwram_block(addr, is_snes);
	if (ccdma_active && is_snes) {
		return read_full_bwram(bwram_address, is_snes);
	}
	if (!is_snes && sa1_bwram_source) {
		return read_bwram_bitmap(bwram_address);
	} else {
		return read_full_bwram(bwram_address, is_snes);
	}
}

u8 SA1::read_ccdma() {
	if (ccdma_bytes_to_read == 0) {
		do_character_conversion();
	}
	ccdma_bytes_to_read -= 1;
	return iram[(ccdma_reading_src++) % iram.size()];
}

u8 SA1::read_lorom_block(SNESAddress addr, bool is_snes) {
	u8 rom_bank = 0;
	u8 address_bank = 0;
	
	if (addr.bank >= 0x00 && addr.bank <= 0x1F) {
		rom_bank = c_to_lorom ? c_rom_bank : 0;
		address_bank = addr.bank - 0x00;
	}
	else if (addr.bank >= 0x20 && addr.bank <= 0x3F) {
		rom_bank = d_to_lorom ? d_rom_bank : 1;
		address_bank = addr.bank - 0x20;
	}
	else if (addr.bank >= 0x80 && addr.bank <= 0x9F) {
		rom_bank = e_to_lorom ? e_rom_bank : 2;
		address_bank = addr.bank - 0x80;
	}
	else if (addr.bank >= 0xA0 && addr.bank <= 0xBF) {
		rom_bank = f_to_lorom ? f_rom_bank : 3;
		address_bank = addr.bank - 0xA0;
	}

	u32 index = (0x100000 * rom_bank) + (0x8000 * address_bank) + (addr.offset - 0x8000);
	return rom[index & (rom.size() - 1)];
}

u8 SA1::read_full_bwram(SNESAddress addr, bool is_snes) {
	u8 bank = addr.bank & 3;
	u32 index = addr.offset + (0x10000) * bank; 
	if (is_snes && ccdma_active && addr.bank >= 0x40 && addr.bank <= 0x43) {
		return read_ccdma();
	}
	return bwram[index];
}

u8 SA1::read_hirom_block(SNESAddress addr, bool is_snes) {
	u8 rom_bank = 0;
	u8 address_bank = 0;
	if (addr.bank >= 0xC0 && addr.bank <= 0xCF) {
		rom_bank = c_rom_bank;
		address_bank = addr.bank - 0xC0;
	}
	else if (addr.bank >= 0xD0 && addr.bank <= 0xDF) {
		rom_bank = d_rom_bank;
		address_bank = addr.bank - 0xD0;
	}
	else if (addr.bank >= 0xE0 && addr.bank <= 0xEF) {
		rom_bank = e_rom_bank;
		address_bank = addr.bank - 0xE0;
	}
	else if (addr.bank >= 0xF0 && addr.bank <= 0xFF) {
		rom_bank = f_rom_bank;
		address_bank = addr.bank - 0xF0;
	}

	u32 index = (0x100000 * rom_bank) + (0x10000 * address_bank) + addr.offset;
	return rom[index & (rom.size() - 1)];
}

void SA1::write_io(SNESAddress addr, u8 value, bool is_snes) {
	if (is_snes) {
		switch (addr.offset) {
		    case IO_CCNT:  write_CCNT(value); break;
		    case IO_SIE:   write_SIE(value); break;
		    case IO_SIC:   write_SIC(value); break;
		    case IO_CXB:   write_CXB(value); break;
		    case IO_DXB:   write_DXB(value); break;
		    case IO_EXB:   write_EXB(value); break;
		    case IO_FXB:   write_FXB(value); break;
		    case IO_BMAPS: write_BMAPS(value); break;
		    case IO_SBWE:  write_SBWE(value); break;
		    case IO_BWPA:  write_BWPA(value); break;
		    case IO_SIWP:  write_SIWP(value); break;

		    default:
		        if (addr.offset >= IO_CRV_START && addr.offset <= IO_CRV_END) {
		        	write_CRV(value, addr.offset);
		        }
		        else if (addr.offset >= IO_CNV_START && addr.offset <= IO_CNV_END) {
		            write_CNV(value, addr.offset);
		        }
		        else if (addr.offset >= IO_CIV_START && addr.offset <= IO_CIV_END) {
		            write_CIV(value, addr.offset);
		        }
		        break;
		}
	} else {
		switch (addr.offset) {
		    case IO_SCNT: write_SCNT(value); break;
		    case IO_CIE:  write_CIE(value); return;
		    case IO_CIC:  write_CIC(value); return;
		    case IO_TMC:  write_TMC(value); return;
		    case IO_CTR:  write_CTR(value); return;
		    case IO_BMAP: write_BMAP(value); return;
		    case IO_CBWE: write_CBWE(value); return;
		    case IO_CIWP: write_CIWP(value); return;
		    case IO_DCNT: write_DCNT(value); return;
		    case IO_BBF:  write_BBF(value); return;
		   	case IO_MCNT: write_MCNT(value); return;
		    case IO_VBD:  write_VBD(value); return;

		    default:
		        if (addr.offset >= IO_SNV_START && addr.offset <= IO_SNV_END) { write_SNV(value, addr.offset); return; }
		        else if (addr.offset >= IO_SIV_START && addr.offset <= IO_SIV_END) { write_SIV(value, addr.offset); return; }
		        else if (addr.offset >= IO_HCNT_START && addr.offset <= IO_HCNT_END) { write_HCNT(value, addr.offset); return; }
		        else if (addr.offset >= IO_VCNT_START && addr.offset <= IO_VCNT_END) { write_VCNT(value, addr.offset); return; }
		        else if (addr.offset >= IO_DTC_START && addr.offset <= IO_DTC_END) { write_DTC(value, addr.offset); return; }
		        else if (addr.offset >= IO_MA_START && addr.offset <= IO_MA_END) { write_MA(value, addr.offset); return; }
		        else if (addr.offset >= IO_MB_START && addr.offset <= IO_MB_END) { write_MB(value, addr.offset); return; }
		        else if (addr.offset >= IO_VDA_START && addr.offset <= IO_VDA_END) { write_VDA(value, addr.offset); return; }
		        else if (addr.offset >= IO_BRF_START && addr.offset <= IO_BRF_END) { write_BRF(value, addr.offset); return; }
		        
		        break;
		}
	}

	if (addr.offset == IO_CDMA) {
		write_CDMA(value);
		return;
	}

	else if (addr.offset >= IO_SDA_START && addr.offset <= IO_SDA_END) {
		write_SDA(value, addr.offset);
		return;
	}

	else if (addr.offset >= IO_DDA_START && addr.offset <= IO_DDA_END) {
		write_DDA(value, addr.offset);
		return;
	}
}

void SA1::write_iram(SNESAddress addr, u8 value, bool is_snes) {
	u8 enable_flags = is_snes ? SIWP : CIWP;
	u8 chunk = (addr.offset & 0x7FF) >> 8;

	if ((enable_flags >> chunk) & 1) {
		iram[addr.offset & 0x7FF] = value;
	}
}

void SA1::write_bwram_block(SNESAddress addr, u8 value, bool is_snes) {
	SNESAddress bwram_address = map_bwram_block(addr, is_snes);

	if (!is_snes && sa1_bwram_source) {
		write_bwram_bitmap(bwram_address, value);
	} else {
		write_full_bwram(bwram_address, value, is_snes);
	}
}

void SA1::write_full_bwram(SNESAddress addr, u8 value, bool is_snes) {
	u8 bank = addr.bank & 3;
	u32 index = addr.offset + (0x10000) * bank; 
	
	bool this_write_enable = snes_bwram_write_enable || sa1_bwram_write_enable;
	bool allow_write = this_write_enable || (index >= (256u << write_protected_area_size));

	if (allow_write) {
		bwram[index] = value;
	}
	return;
}
	

// BITMAP VIEW

u8 SA1::read_bwram_bitmap(SNESAddress addr) {
	u8 bank = addr.bank & 0xF;
	u32 pixel_index = addr.offset + (0x10000) * bank; 
	
	if (bwram_bitmap_format) { // 2-bit
		u32 index = pixel_index >> 2;
		u8 shift = pixel_index & 3;

		u8 byte = bwram[index % bwram.size()];

		return (byte >> (2 * shift)) & 0x3;
	} else { // 4-bit
		u32 index = pixel_index >> 1;
		u8 shift = pixel_index & 1;

		u8 byte = bwram[index % bwram.size()];
		
		return (byte >> (4 * shift)) & 0xF;
	}
}

void SA1::write_bwram_bitmap(SNESAddress addr, u8 value) {
	u8 bank = addr.bank & 0xF;
	u32 pixel_index = addr.offset + (0x10000) * bank; 
	
	if (bwram_bitmap_format) { // 2-bit
		u32 index = pixel_index >> 2;
		u8 shift = pixel_index & 3;

		u8& byte = bwram[index % bwram.size()];

		switch (shift) {
			case 0:
				byte = (byte & 0b11111100) | (value & 0b11);
				break;
			case 1:
				byte = (byte & 0b11110011) | ((value & 0b11) << 2);
				break;
			case 2:
				byte = (byte & 0b11001111) | ((value & 0b11) << 4);
				break;
			case 3:
				byte = (byte & 0b00111111) | ((value & 0b11) << 6);
				break;
			default:
				break;
		}
	} else { // 4-bit
		u32 index = pixel_index >> 1;
		u8 shift = pixel_index & 1;

		u8& byte = bwram[index % bwram.size()];
		
		switch (shift) {
			case 0:
				byte = (byte & 0b11110000) | (value & 0b1111);
				break;
			case 1:
				byte = (byte & 0b00001111) | ((value & 0b1111) << 4);
				break;
			default:
				break;
		}
	}
}
	
void SA1::signal_snes_irq() {
	cpu->signal_sa1_irq();
}

void SA1::unsignal_snes_irq() {
	cpu->unsignal_sa1_irq();
}

void SA1::do_sa1_dma() {
	if (dma_enable) {
		if (dma_char_conversion_enable) {
			if (dma_char_conversion_type) {
				std::cout << "AUTOMATIC CHARACTER CONVERSION DMA\n";
			} else {
				std::cout << "SEMI-AUTOMATIC CHARACTER CONVERSION DMA\n";
			}
			ccdma_base_src = sda_bwram_offset;
			ccdma_base_dst = sda_iram_offset;
			ccdma_tile = 0;
			do_character_conversion();
			ccdma_active = true;
			ccdma_irq = true;
		} else {
			std::cout << "NORMAL DMA\n";
		}
	}
}

void SA1::do_character_conversion() {
	if (dma_char_conversion_type) {
		// AUTOMATIC CHARACTER CONVERSION

		ccdma_dst = sda_iram_offset;
		u32 temp_src = ccdma_src;

		int bpp = 8 >> colour_depth;
		int bp1 = (8 << virtual_vram_width) >> colour_depth;

		for (int tile = 0; tile < 2; tile++) {
			for (int row = 0; row < 8; row++) {

				u32 t = ccdma_tile + tile;
				u32 tx = t & ((1 << virtual_vram_width) - 1);
				u32 ty = t >> virtual_vram_width;
				ccdma_src = ccdma_base_src + ty * 8 * bp1 + tx * bpp + row * bp1;

				int pixels_read = 0;
				std::vector<u8> pixels {};

				int cd = 0;

				while (pixels_read < 8) {
					switch (colour_depth) {
						case 0:
							cd = 8;
							pixels_read++;
							pixels.push_back(bwram[ccdma_src % bwram.size()]);
							break;
						case 1:
							cd = 4;
							pixels.push_back((bwram[ccdma_src % bwram.size()] >> 0) & 0xF);
							pixels.push_back((bwram[ccdma_src % bwram.size()] >> 4) & 0xF);
							pixels_read += 2;
							break;
						case 2:
							cd = 2;
							pixels.push_back((bwram[ccdma_src % bwram.size()] >> 0) & 0x3);
							pixels.push_back((bwram[ccdma_src % bwram.size()] >> 2) & 0x3);
							pixels.push_back((bwram[ccdma_src % bwram.size()] >> 4) & 0x3);
							pixels.push_back((bwram[ccdma_src % bwram.size()] >> 6) & 0x3);
							pixels_read += 4;
							break;
						default:
							cd = 2;
							pixels_read++;
							pixels.push_back(0);
							break;
					}
					ccdma_src++;
				}

				std::vector<u8> bitplane {};
				for (int i = 0; i < cd; i++) {
					bitplane.push_back(0);
				}

				int pi = 0;
				for (auto p : pixels) {
					for (int i = 0; i < cd; i++) {
						u8& byte = bitplane[i];
						bool bit = (p >> i) & 1;
						byte |= (bit << (7 - pi));
					}
					pi++;
				}

				u32 tile_base = sda_iram_offset + tile * 8 * cd;
				for (int i = 0; i < cd; i++) {
					iram[(tile_base + row * 2 + (i >> 1) * 16 + (i & 1)) % iram.size()] = bitplane[i];
				}

			}
		}

		ccdma_tile += 2;
		ccdma_bytes_to_read = 2 * 8 * bpp;
		ccdma_reading_src = sda_iram_offset;
		ccdma_irq = true;
	}
}

void SA1::semi_automatic_character_conversion() {
	int bpp = 8 >> colour_depth;
	const u8* pixels = &brf[(semi_auto_line & 1) * 8];

	u32 addr = dda_iram_offset & ~(16 * bpp - 1);
	addr += (semi_auto_line >> 3) * 8 * bpp;
	addr += (semi_auto_line & 7) * 2;

	for (int plane = 0; plane < bpp; plane++) {
		u8 byte = 0;
		for (int x = 0; x < 8; x++) {
			byte |=  ((pixels[x] >> plane) & 1) << (7 - x);
		}
		iram[(addr + (plane >> 1) * 16 + (plane & 1)) % iram.size()] = byte;
	}

	semi_auto_line = (semi_auto_line + 1) & 15;
}