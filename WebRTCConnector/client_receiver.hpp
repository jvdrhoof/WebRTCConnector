#pragma once

#include "buffer.hpp"
#include "data_parser.hpp"
#include "stream_counters.hpp"

#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <string>

class ClientReceiver {

public:
	ClientReceiver(uint32_t client_number) {
		this->client_number = client_number;
	}

	std::map<std::pair<uint32_t, uint32_t>, ReceivedTile> recv_tiles;
	std::map<uint32_t, ReceivedAudio> recv_audio;
	DataParser data_parser;
	Buffer tile_buffer;
	AudioBuffer audio_buffer;

	// What happened to the frames of each received stream (#14), guarded by m_counters
	std::mutex m_counters;
	std::map<uint32_t, StreamCounters> tile_counters;
	StreamCounters audio_counters;

private:
	uint32_t client_number;
};
