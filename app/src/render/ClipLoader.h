#pragma once
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace stltvj
{
class AudioVoice;
class ClipPlayer;

// Opens clips away from the GL thread, several at once: a project's clips used to open one after the other while
// the whole program stood still. A worker opens the movie, decodes its first frame into memory (for the
// thumbnail) and opens its sound; the GL thread takes the finished ones each frame and only uploads a picture.
class ClipLoader
{
public:
	struct Result
	{
		uint64_t id = 0;
		std::unique_ptr< ClipPlayer > player;      // opened, or with its error
		std::shared_ptr< AudioVoice > audio;       // null: no sound (or no audio output)
		std::vector< uint8_t > firstFrame;         // frame 0 in the player's layout; empty if it could not decode
		double seconds = 0;                        // the time the worker spent on it
	};

	// threads <= 0: a few, from the number of cores.
	explicit ClipLoader( int threads = 0 );
	~ClipLoader(); // waits for the clips being opened (not for those still queued)
	ClipLoader( const ClipLoader& ) = delete;
	ClipLoader& operator=( const ClipLoader& ) = delete;

	// Queues a clip; `urgent` ones go before the others. sampleRate <= 0: no sound. soundAlone: the sound opens
	// even when the picture does not (a sound file on the timeline). Returns the id its Result will carry.
	uint64_t Request( const std::string& path, int sampleRate, bool urgent = false, bool soundAlone = false );
	// The clips finished since the last call.
	std::vector< Result > Take();
	// Clips queued or being opened.
	size_t Pending() const;

private:
	struct Job
	{
		uint64_t id = 0;
		std::string path;
		int sampleRate  = 0;
		bool soundAlone = false;
	};
	void Run();

	mutable std::mutex mutex;
	std::condition_variable wake;
	std::deque< Job > queue;
	std::vector< Result > done;
	std::vector< std::thread > workers;
	size_t working  = 0;
	uint64_t nextId = 1;
	bool quit       = false;
};
}
