#pragma once
#include <algorithm>
#include <variant>
#include "store.hpp"
#include "mapper.hpp"
#include "lorom_mapper.hpp"
#include "hirom_mapper.hpp"
#include "exhirom_mapper.hpp"
#include "superfx.hpp"
#include "dsp.hpp"
#include "sa1.hpp"
#include "sdd1.hpp"

class Ricoh5A22;
class SNES;

enum class MapperType {
	LoROM,
	HiROM,
	ExHiROM
};

enum class Coprocessor {
	None,
	DSP,
	SuperFX,
	SA1,
	SDD1
};

enum class Peripheral {
	None,
	SNESMouse,
	SNESMouseOptional
};

struct HardwareDatabaseEntry {
	std::array<u8, 4> game_code {};
	Coprocessor coprocessor;

	u16 checksum;
	u16 complement;

	DSPRevision dsp_revision = DSPRevision::None;
	SuperFXRevision superfx_revision = SuperFXRevision::None;
	SA1Revision sa1_revision = SA1Revision::None;
	SDD1Revision sdd1_revision = SDD1Revision::None;

	Peripheral peripheral = Peripheral::None;
	bool is_mario_paint = false;
};

struct CartridgeHardware {
	Coprocessor coprocessor = Coprocessor::None;

	DSPRevision dsp_revision = DSPRevision::None;
	SuperFXRevision superfx_revision = SuperFXRevision::None;
	SA1Revision sa1_revision = SA1Revision::None;
	SDD1Revision sdd1_revision = SDD1Revision::None;
	Peripheral peripheral = Peripheral::None;

	bool has_ram = false;
	bool has_battery = false;
};

struct CartridgeHeader {
	std::string title;

	u8 map_mode;
	u8 cartridge_type;

	u8 rom_size;
	u8 ram_size;

	u8 region;
	u8 version;

	u8 developer_id;

	u16 checksum;
 	u16 complement;

	u16 reset_vector;

	std::array<u8, 2> maker_code {};
	std::array<u8, 4> game_code {};
	u8 expansion_flash_size;
	u8 expansion_ram_size;
	u8 special_version;
	u8 chipset_subtype;
};

struct MapperCandidate {
	MapperType mapper;
	CartridgeHeader h;
	int score;
};

CartridgeHeader parse_header(const std::vector<u8>& rom, size_t offset);
int score(const MapperCandidate& candidate, size_t rom_size, const std::vector<u8>& rom);
void validate_hardware_mapping(const CartridgeHeader& h, int& score);
const HardwareDatabaseEntry* find_hardware_database_entry(const CartridgeHeader& h);
Coprocessor detect_coprocessor(const CartridgeHeader& h);
void detect_dsp_revision(CartridgeHeader& h, const std::vector<u8>& rom, CartridgeHardware& hardware);
void detect_superfx_revision(CartridgeHeader& h, const std::vector<u8>& rom, CartridgeHardware& hardware);
void detect_sa1_revision(CartridgeHeader& h, const std::vector<u8>& rom, CartridgeHardware& hardware);
void detect_sdd1_revision(CartridgeHeader& h, const std::vector<u8>& rom, CartridgeHardware& hardware);
void detect_hardware(CartridgeHeader& h, CartridgeHardware& hardware, const std::vector<u8>& rom);
void detect_memory_features(const CartridgeHeader& h, CartridgeHardware& hardware);
const char* mapper_to_string(MapperType mapper);
const char* coprocessor_to_string(Coprocessor coprocessor);
const char* dsp_revision_to_string(DSPRevision revision);
const char* superfx_revision_to_string(SuperFXRevision revision);
std::string byte_to_hex(u8 value);
std::string word_to_hex(u16 value);

class Cartridge : public Store {
public:

	u8 get_open_bus() {
		return std::visit([&](auto& m) { return m.get_open_bus(); }, mapper);
	}

	u8 read(SNESAddress address) override {
		address_bus = address;

		switch (hardware.coprocessor) {
			case Coprocessor::SuperFX:
				if (superfx.handles(address)) {
					return superfx.snes_side_read(address);
				}
				break;
			case Coprocessor::DSP:
				if (dsp.handles(address)) {
					return dsp.snes_read(address);
				}
				break;
			case Coprocessor::SA1:
				if (is_sa1_address(address)) {
					return sa1.communication_read(address);
				}
				break;
			default:
				break;
		}
		
		return std::visit(
		    [&](auto& m)
		    {
		        return m.read(address);
		    },
		    mapper
		);
	}

	Region get_region() const {
		return region_from_header_byte(header.region);
	}

	std::string get_game_title() const {
		return header.title;
	}

	void write(SNESAddress address, u8 value) override {
		address_bus = address;

		switch (hardware.coprocessor) {
			case Coprocessor::SuperFX:
				if (superfx.handles(address)) {
					superfx.snes_side_write(address, value);
					return;
				}
				break;
			case Coprocessor::DSP:
				if (dsp.handles(address)) {
					dsp.snes_write(address, value);
					return;
				}
				break;
			case Coprocessor::SA1:
				if (is_sa1_address(address)) {
					sa1.communication_write(address, value);
					return;
				}
				break;
			default:
				break;
		}
		
		std::visit(
	        [&](auto& m)
	        {
	            m.write(address, value);
	        },
	        mapper
	    );
	}

	u8 gsu_read(SNESAddress address) {
		address_bus = address;
		return std::visit(
		    [&](auto& m)
		    {
		        return m.read(address);
		    },
		    mapper
		);
	}

	SNESAddress get_address_bus() override {
		return address_bus;
	}

	i64 penalty() override {
		bool memory2 = (address_bus.bank >= 0x80 && address_bus.bank <= 0xBF &&
						address_bus.offset >= 0x8000) || (address_bus.bank >= 0xC0);
		if (memory2 && fastrom_enabled && is_fastrom_cartridge) {
			return 0;
		}
		return 2;
	}

	void set_fastrom(bool fastrom_enabled) {
		this->fastrom_enabled = fastrom_enabled;
	}

	MapperCandidate make_candidate(const std::vector<u8>& rom, MapperType mapper, size_t offset) {
	    MapperCandidate c{
	        mapper,
	        parse_header(rom, offset),
	        0
	    };

	    c.score = score(c, rom.size(), rom);

	    return c;
	}

	bool is_exhirom_half_swapped(const std::vector<u8>& rom) {
		if (rom.size() != 0x600000) {
			return false;
		}

		if (rom.size() < 0x410000) {
			return false;
		}

		auto normal = make_candidate(rom, MapperType::ExHiROM, 0x40ffc0);
		std::vector<u8> test = rom;

		std::rotate(test.begin(), test.begin() + 0x400000, test.end());
		auto swapped = make_candidate(test, MapperType::ExHiROM, 0x40ffc0);

		return swapped.score > normal.score;
	}

	void fix_exhirom_half_swap(std::vector<u8>& rom) {
		std::rotate(rom.begin(), rom.begin() + 0x400000, rom.end());
	}

	void load_cartridge(const std::string& directory, Ricoh5A22* cpu, const std::string& game_name) {
		std::vector<u8> rom = load_rom(directory);

		std::vector<MapperCandidate> candidates;
		
		auto try_add = [&](MapperType type, size_t offset) {
	        if (offset >= 0x10 && offset + 0x40 <= rom.size()) {   // header needs up to offset+0x3e
	            candidates.push_back({type, parse_header(rom, offset), 0});
	        }
	    };

	    try_add(MapperType::LoROM,   0x7fc0);
	    try_add(MapperType::HiROM,   0xffc0);
	    try_add(MapperType::ExHiROM, 0x40ffc0);

	    if (candidates.empty()) {
	        throw std::runtime_error("ROM too small to contain a valid header");
	    }

		for (auto& c : candidates) {
			c.score = score(c, rom.size(), rom);
		}

		auto best = std::max_element(
			candidates.begin(),
			candidates.end(),
			[](const auto& a, const auto& b) {
				return a.score < b.score;
			}
		);

		if (best->mapper == MapperType::ExHiROM && is_exhirom_half_swapped(rom)) {
			std::cout << "Detected ExHiROM half-swapped dump; correcting\n";
			fix_exhirom_half_swap(rom);
		
			candidates.clear();

		    try_add(MapperType::LoROM,   0x7fc0);
		    try_add(MapperType::HiROM,   0xffc0);
		    try_add(MapperType::ExHiROM, 0x40ffc0);

		    for (auto& c : candidates) {
		        c.score = score(c, rom.size(), rom);
		    }

		    best = std::max_element(
		        candidates.begin(),
		        candidates.end(),
		        [](const auto& a, const auto& b) {
		            return a.score < b.score;
		        }
		    );
		}


		switch (best->mapper) {
			case MapperType::LoROM:
				mapper = LoROM{};
				break;
			case MapperType::HiROM:
				mapper = HiROM{};
				break;
			case MapperType::ExHiROM:
				mapper = ExHiROM{};
				break;
		}

		header = best->h;

		detect_hardware(header, hardware, rom);

		std::visit(
		    [&](auto& m)
		    {
		        m.connect_superfx(&superfx);
		    },
		    mapper
		);

		std::visit(
		    [&](auto& m)
		    {
		        m.load_rom(rom);
		        m.load_sram(header.ram_size, game_name, &hardware, &header);
		        m.connect_cpu(cpu);
		        m.to_string();
		    },
		    mapper
		);

		if (hardware.coprocessor == Coprocessor::SuperFX) {
			superfx.build_game_pak_ram(header.checksum);
			superfx.set_revision(hardware.superfx_revision);
			superfx.set_mapper_type(best->mapper == MapperType::HiROM);
			superfx.connect_cpu(cpu);
			std::visit(
			    [&](auto& m)
			    {
			        m.set_has_superfx();
			    },
			    mapper
			);
		}

		if (hardware.coprocessor == Coprocessor::DSP) {
			dsp.set_revision(hardware.dsp_revision);
			dsp.set_mapper_type(best->mapper == MapperType::HiROM);
			dsp.set_has_sram(header.ram_size != 0);
			dsp.connect_cpu(cpu);
			std::visit(
				[&](auto& m)
				{
					m.set_has_dsp();
				},
				mapper
			);
			dsp.build_dsp(header.checksum, header.complement);
		}

		if (hardware.coprocessor == Coprocessor::SA1) {
			copy_rom_to_sa1();
			sa1.connect_cpu(cpu);
			sa1.reset_sa1();
		}

		is_fastrom_cartridge = (header.map_mode & 0x10) != 0;
		
		is_rendering_ranger_r2 = detect_rendering_ranger_r2();
		
		hardware.peripheral = detect_peripheral();

		std::cout << header.title << "\n";

		superfx.connect_cartridge(this);
		print_info();
	}

	// Rendering Ranger R2 is the only game that requires sub-cycle accuracy to boot
	bool detect_rendering_ranger_r2() {
		return header.maker_code[0] == 0x31 && header.maker_code[1] == 0x46 &&
		        header.game_code[0] == 0x41 &&  header.game_code[1] == 0x56 &&
		        header.game_code[2] == 0x43 &&  header.game_code[3] == 0x4a;
	}

	Peripheral detect_peripheral();

	void connect_cpu(Ricoh5A22* cpu) {
		ricoh_5a22 = cpu;
	    std::visit([&](auto& m) { m.connect_cpu(cpu); }, mapper);
	    superfx.connect_cpu(cpu);
	    // SA-1 games will always disable sub-cycle accuracy off (even if half cycles are being forced)
	    // If it isn't rendering ranger R2 and half-cycles are not being forced and it is a non-SA1 game, then turn sub-cycle accuracy off
	    if (hardware.coprocessor == Coprocessor::SA1 || (!is_rendering_ranger_r2 && !HALF_CYCLES)) {
			turn_subcycle_accuracy_off();
	    }
	    if (hardware.peripheral == Peripheral::SNESMouse || hardware.peripheral == Peripheral::SNESMouseOptional) {
	    	turn_mouse_support_on(hardware.peripheral == Peripheral::SNESMouseOptional);
	    }
	    if (is_mario_paint) {
	    	set_cpu_mario_paint();
	    }

	}

	void copy_rom_to_sa1() {
		std::vector<u8> game_rom = std::visit(
		    [&](auto& m)
		    {
		        return m.get_rom();
		    },
		    mapper
		);

		sa1.receive_rom(game_rom);
	}

	void print_info() const {
		std::cout << "Cartridge Information\n";
		
		std::cout << "Title:           " << header.title << '\n';
		std::cout << "Mapper:          " << mapper_to_string(
			std::visit(
				[](const auto& m) -> MapperType {
					using T = std::decay_t<decltype(m)>;

					if constexpr (std::is_same_v<T, LoROM>)
						return MapperType::LoROM;
					else if constexpr (std::is_same_v<T, HiROM>)
						return MapperType::HiROM;
					else
						return MapperType::ExHiROM;
				},
				mapper
			)
		) << '\n';

		std::cout << "FastROM:         "
		          << ((header.map_mode & 0x10) ? "Yes" : "No")
		          << '\n';

		std::cout << "Map mode:        " << byte_to_hex(header.map_mode) << '\n';
		std::cout << "Cartridge type:  " << byte_to_hex(header.cartridge_type) << '\n';
		std::cout << "ROM size field:  " << byte_to_hex(header.rom_size) << '\n';
		std::cout << "RAM size field:  " << byte_to_hex(header.ram_size) << '\n';
		std::cout << "Region:          " << static_cast<unsigned>(header.region) << '\n';
		std::cout << "Version:         " << static_cast<unsigned>(header.version) << '\n';

		std::cout << "Coprocessor:     "
		          << coprocessor_to_string(hardware.coprocessor)
		          << '\n';

		switch (hardware.coprocessor) {
		case Coprocessor::DSP:
			std::cout << "DSP revision:    "
			          << dsp_revision_to_string(hardware.dsp_revision)
			          << '\n';
			break;

		case Coprocessor::SuperFX:
			std::cout << "Super FX rev:    "
			          << superfx_revision_to_string(hardware.superfx_revision)
			          << '\n';
			break;

		default:
			break;
		}

		switch (hardware.peripheral) {
		case Peripheral::SNESMouse:
			std::cout << "Peripheral:      SNES Mouse\n";
			break;

		case Peripheral::SNESMouseOptional:
			std::cout << "Peripheral:      SNES Mouse (Optional)\n";
			break;

		default:
			break;
		}

		std::cout << "Checksum:        " << word_to_hex(header.checksum) << '\n';
		std::cout << "Complement:      " << word_to_hex(header.complement) << '\n';
		std::cout << "Reset vector:    " << word_to_hex(header.reset_vector) << '\n';

		
		std::cout << "Game code:       \n";
		for (auto& c : header.game_code) {
			std::cout << std::hex << (int)c << " ";
		}
		std::cout << "\n";

		std::cout << "Maker code:      \n";
		for (auto& c : header.maker_code) {
			std::cout << std::hex << (int)c << " ";
		}
		std::cout << "\n";

		std::cout << "Chipset subtype: "
		          << byte_to_hex(header.chipset_subtype)
		          << '\n';
	}

	void tick_coprocessor() {
		switch (hardware.coprocessor) {
			case Coprocessor::SuperFX:
				superfx.tick_component();
				break;
			case Coprocessor::DSP:
				dsp.tick_component();
				break;
			case Coprocessor::SA1:
				sa1.tick_component();
				break;
			default:
				break;
		}
	}

	bool has_coprocessor() { // Only for ticked coprocessors
		return hardware.coprocessor == Coprocessor::SuperFX || hardware.coprocessor == Coprocessor::DSP || hardware.coprocessor == Coprocessor::SA1;
	}

	bool has_sa1() {
		return hardware.coprocessor == Coprocessor::SA1;
	}

	i64 get_coprocessor_cycle() {
		switch (hardware.coprocessor) {
			case Coprocessor::SuperFX:
				return superfx.get_coprocessor_cycle();
			case Coprocessor::DSP:
				return dsp.get_coprocessor_cycle();
			case Coprocessor::SA1:
				return sa1.get_coprocessor_cycle();
			default:
				break;
		}
		return 0;
	}

	void connect_snes(SNES* snes) {
		superfx.connect_snes(snes);
	}

	size_t get_rom_size() {
		return std::visit(
		    [&](auto& m)
		    {
		        return m.get_rom_size();
		    },
		    mapper
		);
	}

	u8 get_from_rom(unsigned int address) {
		return std::visit(
		    [&](auto& m)
		    {
		        return m.get_from_rom(address);
		    },
		    mapper
		);
	}

	bool snes_vector_override(u16 offset, u8& output) {
		return sa1.snes_vector_override(offset, output);
	}

	void turn_subcycle_accuracy_off();
	void turn_mouse_support_on(bool is_optional_mouse = false);
	void set_cpu_mario_paint();
	
	bool has_st011() {
		return hardware.coprocessor == Coprocessor::DSP && hardware.dsp_revision == DSPRevision::ST011;
	}

	void advance_st011() {
		dsp.advance_st011();
	}

private:
	u8 mapping; // Stores cartridge's mapping
	bool is_fastrom_cartridge = false;
	bool fastrom_enabled = false;
	bool is_rendering_ranger_r2 = false;
	bool is_mouse_game = false;
	bool is_mario_paint = false;

	i64 penalty_value = 0;
	CartridgeHeader header;
	CartridgeHardware hardware;
	
	std::variant<LoROM, HiROM, ExHiROM> mapper;

	SNESAddress address_bus;
	Ricoh5A22* ricoh_5a22 = nullptr;
	SuperFX superfx;
	DSP dsp;
	SA1 sa1;
};