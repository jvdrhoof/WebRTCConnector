#pragma once

#include "received_audio.hpp"
#include <chrono>
#include <condition_variable>
#include <list>

class AudioBuffer {

public:
	AudioBuffer() {
		frame_number = 0;
	}
	~AudioBuffer() {
		stop();
	}

	// Wake all waiters and make every later wait return false at once (#13).
	void stop() {
		std::unique_lock<std::mutex> guard(m);
		stop_waiting = true;
		guard.unlock();
		cv.notify_all();
	}

	// The oldest frame; if more than 100 are queued, the oldest are thrown away, and their number added to *skipped (#14).
	ReceivedAudio next(uint64_t* skipped = nullptr) {
		std::unique_lock<std::mutex> guard(m);
		
		ReceivedAudio next_audio_frame = audio_queue.top();
		audio_queue.pop();
		while (audio_queue.size() > 100) {
			next_audio_frame = audio_queue.top();
			audio_queue.pop();
			if (skipped != nullptr) {
				(*skipped)++;
			}
		}
		frame_number = next_audio_frame.get_frame_number();
		guard.unlock();
		return std::move(next_audio_frame);
	}

	bool insert_audio_frame(ReceivedAudio& audio_frame) {
		std::unique_lock<std::mutex> guard(m);
		uint32_t new_frame_number = audio_frame.get_frame_number();
		if (new_frame_number < frame_number) {
			guard.unlock();
			return false;
		}
		audio_queue.push(std::move(audio_frame));
		guard.unlock();
		cv.notify_one();
		// frame_numbers[tile_number] = frame_number;
		
		return true;
	}

	size_t get_buffer_size() {;
		return audio_queue.size();
	}

	std::priority_queue<ReceivedAudio>& get_queue() {
		return audio_queue;
	}

	// Wait at most timeout for a frame: false if there is none (yet), or if stopped (#13).
	bool wait_for_audio(std::chrono::milliseconds timeout = std::chrono::milliseconds(100)) {
		std::unique_lock<std::mutex> guard(m);

		bool ready = cv.wait_for(guard, timeout, [this] { return stop_waiting || audio_queue.size() > 0; });
		bool stopped = stop_waiting;
		guard.unlock();
		return ready && !stopped;
	}

private:
	std::priority_queue<ReceivedAudio> audio_queue;
	std::condition_variable cv;
	uint32_t frame_number;
	std::mutex m;

	bool stop_waiting = false;
};
