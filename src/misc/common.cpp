#include "common.hpp"

u8 set_bit(u8 byte, u8 bit) {
	return byte | (0b1 << bit);
}

u8 clear_bit(u8 byte, u8 bit) {
	return byte & ~(0b1 << bit);
}

void set_lo(u16& val, u8 lo) {
   val = (get_hi(val) << 8) | lo;
}

void set_hi(u16& val, u8 hi) {
   val = (hi << 8) | (get_lo(val));
}

u8 get_bit(u32 word, u8 bit) {
   return (word >> bit) & 1;
}

u32 extract_bits(u32 word, u8 start, u8 end) {
   if (end < start) {
      return extract_bits(word, end, start);
   }

   u32 width = end - start + 1;
   u32 mask = (width >= 32) ? 0xFFFFFFFF : ((1u << width) - 1u);

   return (word >> start) & mask;
}

Region region_from_header_byte(u8 code) {
   switch (code) {
      case 0x00:
      case 0x01:
      case 0x0D:
      case 0x0F:
      case 0x10:
         return Region::NTSC;
      default:
         return Region::PAL;
   }
}

bool is_sa1_address(SNESAddress address) {
   u8 quadrant = get_quadrant(address.bank);
    switch (quadrant) {
        case 1:
        case 3:
            return (address.offset >= 0x2200 && address.offset <= 0x23FF) ||
                   (address.offset >= 0x3000 && address.offset <= 0x37FF) ||
                   (address.offset >= 0x6000 && address.offset <= 0xFFFF);
        case 2:
            return (address.bank >= 0x40 && address.bank <= 0x4F);
        case 4:
            return (address.bank >= 0xC0);
        default:
            return false;
    }
}