#include "render/ClipLoader.h"
#include <algorithm>
#include <chrono>
#include "audio/AudioEngine.h"
#include "render/ClipPlayer.h"

namespace stltvj
{
ClipLoader::ClipLoader( int threads )
{
	if( threads <= 0 )
		threads = std::clamp( (int)std::thread::hardware_concurrency() / 2, 2, 4 );
	for( int i = 0; i < threads; ++i )
		workers.emplace_back( [ this ] { Run(); } );
}

ClipLoader::~ClipLoader()
{
	{
		std::lock_guard< std::mutex > lock( mutex );
		quit = true;
		queue.clear();
	}
	wake.notify_all();
	for( std::thread& t : workers )
		t.join();
}

uint64_t ClipLoader::Request( const std::string& path, int sampleRate, bool urgent, bool soundAlone )
{
	uint64_t id;
	{
		std::lock_guard< std::mutex > lock( mutex );
		id = nextId++;
		Job job{ id, path, sampleRate, soundAlone };
		if( urgent )
			queue.push_front( std::move( job ) );
		else
			queue.push_back( std::move( job ) );
	}
	wake.notify_one();
	return id;
}

std::vector< ClipLoader::Result > ClipLoader::Take()
{
	std::lock_guard< std::mutex > lock( mutex );
	std::vector< Result > taken;
	taken.swap( done );
	return taken;
}

size_t ClipLoader::Pending() const
{
	std::lock_guard< std::mutex > lock( mutex );
	return queue.size() + working + done.size();
}

void ClipLoader::Run()
{
	std::unique_lock< std::mutex > lock( mutex );
	for( ;; )
	{
		wake.wait( lock, [ this ] { return quit || !queue.empty(); } );
		if( quit )
			return;
		Job job = std::move( queue.front() );
		queue.pop_front();
		working++;
		lock.unlock();

		auto start = std::chrono::steady_clock::now();
		Result result;
		result.id     = job.id;
		result.player = std::make_unique< ClipPlayer >();
		bool opened   = result.player->Open( job.path );
		if( opened )
			result.player->DecodeFirstFrame( result.firstFrame );
		if( job.sampleRate > 0 && ( opened || job.soundAlone ) )
			result.audio = AudioVoice::Open( job.path, job.sampleRate );
		result.seconds = std::chrono::duration< double >( std::chrono::steady_clock::now() - start ).count();

		lock.lock();
		working--;
		done.push_back( std::move( result ) );
	}
}
}
