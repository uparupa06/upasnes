#include "sdsp.hpp"
#include "apubus.hpp"
#include <cmath>

void Voice::mem_write(u16 address, u8 value) {
	if (bus) {
		bus->aram_write(address, value);
	}
}

u8 Voice::mem_read(u16 address) {
	if (bus) {
		return bus->aram_read(address);
	} else {
		return 0x00;
	}
}

void Voice::decode_brr_block() {
	header = mem_read(current_brr_address);
	
	shift     = header >> 4;
	filter    = (header >> 2) & 3;
	loop_flag = (header & 0x02) != 0;
	end_flag  = (header & 0x01) != 0;

	for (int i = 0; i < 16; i++) {
		u8 data = mem_read(current_brr_address + 1 + i / 2);
		u8 nibble;
		if ((i & 1) == 0) {
			nibble = data >> 4;
		} else {
			nibble = data & 0x0F;
		}

		Sample sample = nibble;

		if (sample >= 8) {
			sample -= 16;
		}

		if (shift <= 12) {
			sample = (sample << shift) >> 1;
		} else {
			sample = (sample < 0) ? -2048 : 0;
		}

		switch(filter) {
		case 1:
			sample += prev1;
			sample -= prev1 >> 4;
			break;
		case 2: 
			sample += (prev1 << 1);
			sample -= (prev1 * 3) >> 5;

			sample -= prev2;
			sample += prev2 >> 4;
			break;
		case 3:
			sample += (prev1 << 1);
			sample -= (prev1 * 13) >> 6;

			sample -= prev2;
			sample += (prev2 * 3) >> 4;
			break;
		}

		sample = std::clamp(sample, -32768, 32767);
		sample = ((sample & 0x7FFF) ^ 0x4000) - 0x4000;
		
		decoded_samples[i] = sample;
		prev2 = prev1;
		prev1 = sample;
	}

	next_brr_address = current_brr_address + 9;
}

StereoSample Voice::output() {
	if (!active) {
		return {0, 0};
	}

	return {
		static_cast<i16>( (final_sample * voll) >> 6),
		static_cast<i16>( (final_sample * volr) >> 6)
	};
}

void Voice::advance_brr_address() {
	if (end_flag) {
		endx_flag = true;
		if (loop_flag) {
			u16 directory_entry = (directory + srcn * 4) & 0xFFFF;
			loop_brr_address = (mem_read(directory_entry + 3) << 8) | mem_read(directory_entry + 2);
			current_brr_address = loop_brr_address;
		} else {
			envelope = 0;
			active = false;
		}
	} else {
		current_brr_address = next_brr_address;
	}
}

Sample Voice::gauss_interpolate() {
	int i = (pitch_counter >> 4) & 0xFF;
	Sample out = (gauss_table[0xFF - i] * gauss.oldest) >> 10;
	out += (gauss_table[0x1FF - i] * gauss.older) >> 10;
	out += (gauss_table[0x100 + i] * gauss.old) >> 10;
	out += (gauss_table[0x000 + i] * gauss.newest) >> 10;
	out = out >> 1;
	return out;
};

bool Voice::fire(int rate) {
	if (rate == 0) {
		return false;
	}

	if (fire_countdown[rate] == 0) {
		fire_countdown[rate] = ((envelope_tick + envelope_offset_table[rate])
			% envelope_period_table[rate]) + 1;
	}

	fire_countdown[rate]--;

	if (fire_countdown[rate] == 0) {
		fire_countdown[rate] = envelope_period_table[rate];
		return true;
	}
	return false;
}

void Voice::calculate_envelope() {
	is_adsr = adsr1 & 0x80;

	if (envelope_tick == 0) {
		envelope_tick = ENVELOPE_COUNTER_RANGE - 1;
	} else {
		envelope_tick--;
	}
	
	if (is_adsr || envelope_state == EnvelopeState::RELEASE) {
		switch (envelope_state) {
		case EnvelopeState::ATTACK: {
			int rate = (adsr1 & 0x0F) * 2 + 1;
			if (fire(rate)) {
				envelope += (rate == 31) ? 1024 : 32;
			}
			if (envelope >= 0x7E0) {
				envelope_state = EnvelopeState::DECAY;
			}
			if (envelope >= 0x800) {
				envelope = 0x7FF;
			}
			break;
		}
		case EnvelopeState::DECAY:
			if (fire(((adsr1 >> 4) & 7) * 2 + 16)) {
				envelope -= (((envelope - 1) >> 8) + 1);
			}
			if ((envelope >> 8) == (adsr2 >> 5)) {
				envelope_state = EnvelopeState::SUSTAIN;
			}
			break;
		case EnvelopeState::SUSTAIN:
			if (fire(adsr2 & 0x1F)) {
				envelope -= (((envelope - 1) >> 8) + 1);
			}
			break;
		case EnvelopeState::RELEASE:
			envelope -= 8;
			if (envelope <= 0) {
				envelope = 0;
				active = false;
			}
			break;
		}
	} else {
		// GAIN (to implement)
		if (!(gain & 0x80)) {
			envelope = (gain & 0x7F) << 4;
		} else {
			switch (gain_mode) {
			case 0:
				if (fire(gain_value)) {
					if (envelope > 32) {
						envelope -= 32;
					} else {
						envelope = 0;
					}
				}
				if (envelope < 0) {
					envelope = 0;
				}
				break;
			case 1:
				if (fire(gain_value)) {
					envelope -= (((envelope - 1) >> 8) + 1);
				}
				break;
			case 2:
				if (fire(gain_value)) {
					envelope += 32;
				}
				break;
			case 3:
				if (fire(gain_value)) {
					if (envelope < 0x600) {
						envelope += 32;
					} else {
						envelope += 8;
					}
				}
				break;
			default:
				break;
			}
			if (envelope < 0) {
				envelope = 0;
			}
			if (envelope > 0x7FF) {
				envelope = 0x7FF;
			}
		}
	}
}

void Voice::apply_envelope() {
	final_sample = (current_sample * envelope) >> 11; 
}

void Voice::tick(Sample modulation, Sample noise) {
	if (!active) {
		//std::cout << "VOICE INACTIVE\n";
		current_sample = 0;
		return;
	}
	
	u16 pitch = ((pitchr & 0x3F) << 8) | pitchl;
	u32 step = pitch;
	if (pitch_mod_enabled && id != 0) {
		i32 factor = (modulation >> 3) + 0x400;
		step = (pitch * factor) >> 10;
		if (step > 0x3FFF) {
			step = 0x3FFF;
		}
	}
	pitch_counter += step;
	//std::cout << "VOICE PITCH COUNTER " << pitch_counter << "\n";

	while (pitch_counter >= 0x1000) {
		pitch_counter -= 0x1000;
		sample_index += 1;

		if (sample_index == 16) {
			advance_brr_address();

			if (!active) {
				current_sample = 0;

				// Below might fix Super Punch Out?
				final_sample = 0;
				envx = 0;
				outx = 0;
				return;
			}

			decode_brr_block();
			sample_index = 0;
		}

		gauss.oldest   = gauss.older;
		gauss.older    = gauss.old;
		gauss.old      = gauss.newest;
		gauss.newest   = decoded_samples[sample_index];
	}
	
	if (noise_enabled) {
		current_sample = noise;
	} else {
		current_sample = gauss_interpolate();
	}

	calculate_envelope();
	apply_envelope();

	outx = final_sample >> 8;
	envx = envelope >> 4;

	return;
}