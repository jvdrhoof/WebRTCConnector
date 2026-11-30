#pragma once

#include "received_tile.hpp"
#include "tile_queue.hpp"
#include <chrono>
#include <condition_variable>
#include <list>

class Buffer {

public:
	Buffer() {}
	~Buffer() {
		stop();
	}

	// Wake all waiters and make every later wait return false at once (#13).
	void stop() {
		std::unique_lock<std::mutex> guard(m);
		stop_waiting = true;
		for (auto& tq : tile_queues) {
			tq.cv->notify_all();
		}
	}

	// The newest frame of this tile; older ones still queued are thrown away, and their number added to *skipped (#14).
	ReceivedTile next(uint32_t tile_number, uint64_t* skipped = nullptr) {
		std::unique_lock<std::mutex> guard(m);

		// Dynamic size
		if (tile_number >= tile_queues.size()) {
			tile_queues.resize(tile_number + 1);
		}

		ReceivedTile next_tile = tile_queues[tile_number].prio_queue.top();
		tile_queues[tile_number].prio_queue.pop();
		while (!tile_queues[tile_number].prio_queue.empty()) {
			next_tile = tile_queues[tile_number].prio_queue.top();
			tile_queues[tile_number].prio_queue.pop();
			if (skipped != nullptr) {
				(*skipped)++;
			}
		}

		tile_queues[tile_number].frame_number = next_tile.get_frame_number();
		guard.unlock();
		return std::move(next_tile);
	}

	bool insert_tile(ReceivedTile& tile, uint32_t tile_number) {
		std::unique_lock<std::mutex> guard(m);
		uint32_t frame_number = tile.get_frame_number();

		// Dynamic size
		if (tile_number >= tile_queues.size()) {
			tile_queues.resize(tile_number + 1);
		}

		if (frame_number < tile_queues[tile_number].frame_number) {
			guard.unlock();
			return false;
		}


		tile_queues[tile_number].prio_queue.push(std::move(tile));
		// frame_numbers[tile_number] = frame_number;
		guard.unlock();
		tile_queues[tile_number].cv->notify_one();
		return true;
	}

	size_t get_buffer_size(uint32_t tile_number) {
		std::unique_lock<std::mutex> guard(m);
		
		// Dynamic size
		if (tile_number >= tile_queues.size()) {
			tile_queues.resize(tile_number + 1);
		}

		size_t size = tile_queues[tile_number].prio_queue.size();
		guard.unlock();
		return size;
	}

	std::priority_queue<ReceivedTile>& get_queue(uint32_t tile_number) {
		std::unique_lock<std::mutex> guard(m);

		// Dynamic size
		if (tile_number >= tile_queues.size()) {
			tile_queues.resize(tile_number + 1);
		}

		std::priority_queue<ReceivedTile>& q = tile_queues[tile_number].prio_queue;
		guard.unlock();
		return q;
	}

	// Wait at most timeout for a frame of this tile: false if there is none (yet), or if stopped (#13).
	bool wait_for_tile(uint32_t tile_number, std::chrono::milliseconds timeout = std::chrono::milliseconds(100)) {
		std::unique_lock<std::mutex> guard(m);

		if (tile_number >= tile_queues.size()) {
			tile_queues.resize(tile_number + 1);
		}

		bool ready = tile_queues[tile_number].cv->wait_for(guard, timeout, [this, tile_number] { return stop_waiting || tile_queues[tile_number].prio_queue.size() > 0; });
		bool stopped = stop_waiting;
		guard.unlock();
		return ready && !stopped;
	}

private:
	std::vector<TileQueue> tile_queues;
	std::mutex m;

	bool stop_waiting = false;
};
