#pragma once

#include <cstddef>
#include <cstdint>

/*
	What happened to the frames of one received stream (one tile of a client, or a client's audio), counted
	since initialize() (#14). The terms are those of receive_stats in plugin.h. Not thread-safe by itself:
	ClientReceiver guards its counters with a mutex.
*/
struct StreamCounters {
	uint64_t packets = 0;
	uint64_t bytes = 0;
	uint64_t frames_complete = 0;
	uint64_t frames_incomplete = 0;
	uint64_t frames_skipped = 0;
	uint64_t frames_late = 0;
	uint64_t packets_rejected = 0;

	// Frames of which at least one packet arrived but which are neither complete nor discarded yet
	uint64_t frames_pending = 0;

	// Lowest and highest frame number of which a packet arrived; frames_missing is derived from these
	bool any_frame = false;
	uint32_t first_frame = 0;
	uint32_t highest_frame = 0;

	// Packets of frames below this number are ignored: those frames were discarded as incomplete, or are
	// older than a frame that was complete
	uint32_t discard_below = 0;

	// A packet for frame_number arrived. Returns false if the packet should be ignored.
	bool packet(uint32_t frame_number, size_t size) {
		packets++;
		bytes += size;
		if (frame_number < discard_below) {
			return false;
		}
		if (!any_frame) {
			any_frame = true;
			first_frame = frame_number;
			highest_frame = frame_number;
		}
		else if (frame_number > highest_frame) {
			highest_frame = frame_number;
		}
		return true;
	}

	// Frames between the first and the highest frame number of which no packet arrived at all
	uint64_t frames_missing() const {
		if (!any_frame) {
			return 0;
		}
		uint64_t expected = (uint64_t)highest_frame - first_frame + 1;
		uint64_t accounted = frames_complete + frames_incomplete + frames_pending;
		return expected > accounted ? expected - accounted : 0;
	}
};
