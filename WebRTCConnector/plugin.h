#pragma once

#ifdef WIN32
#define DLLExport __declspec(dllexport)
#else
#define DLLExport
#endif

#include <stdint.h>

// All exported functions should be declared here
extern "C"
{
	// Receive counters of one stream, cumulative since initialize() (#14). The caller sets struct_size to
	// sizeof(struct receive_stats) as it knows it, and gets at most that many bytes back.
	// Layout rule: new fields are only ever added at the end, which is a minor API version change. Reordering,
	// removing or retyping a field, or changing the meaning of a counter, is a major API version change.
	struct receive_stats {
		uint32_t struct_size;
		uint32_t reserved;            // explicit padding, so the layout is the same everywhere
		uint64_t packets;             // packets received from the peer
		uint64_t bytes;               // bytes in those packets
		uint64_t frames_complete;     // frames of which all packets arrived
		uint64_t frames_incomplete;   // some packets arrived; discarded when a newer frame was complete
		uint64_t frames_missing;      // no packet arrived (gaps in the frame numbers)
		uint64_t frames_skipped;      // complete, but replaced by a newer one before the reader asked
		uint64_t frames_late;         // complete, but older than a frame the reader already took
		uint64_t packets_rejected;    // malformed, not fitting their frame, or duplicates; not used (also counted in packets)
	};

	DLLExport void set_logging(char* log_directory, int log_level);
	DLLExport int initialize(char* ip_send, uint32_t port_send, char* ip_recv, uint32_t port_recv, uint32_t n_tiles,
		uint32_t client_id, char* api_version);
	DLLExport void listen_for_data();
	DLLExport void clean_up();
	DLLExport int send_tile(void* data, uint32_t size, uint32_t tile_id, uint32_t quality);
	DLLExport int get_tile_size(uint32_t client_id, uint32_t tile_id);
	DLLExport void retrieve_tile(void* buff, uint32_t size, uint32_t client_id, uint32_t tile_id);
	DLLExport int send_audio(void* data, uint32_t size);
	DLLExport int get_audio_size(uint32_t client_id);
	DLLExport void retrieve_audio(void* buff, uint32_t size, uint32_t client_id);
	DLLExport int send_control_packet(void* data, uint32_t size);
	DLLExport int is_peer_ready();
	DLLExport int get_tile_receive_stats(uint32_t client_id, uint32_t tile_id, struct receive_stats* out);
	DLLExport int get_audio_receive_stats(uint32_t client_id, struct receive_stats* out);
}
