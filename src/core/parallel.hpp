#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

#include <utils/flags.hpp>

namespace zonetool::parallel
{
	namespace detail
	{
		inline thread_local bool g_in_pool = false;

		class pool
		{
		public:
			static pool& instance()
			{
				static pool p;
				return p;
			}

			unsigned int thread_count() const
			{
				return static_cast<unsigned int>(this->workers_.size()) + 1u;
			}

			template <typename Fn>
			void run(const std::size_t count, const std::size_t grain, Fn&& fn)
			{
				if (count == 0)
				{
					return;
				}

				std::unique_lock run_lock(this->run_mutex_, std::defer_lock);
				if (g_in_pool || this->workers_.empty() || count <= grain || !run_lock.try_lock())
				{
					fn(std::size_t{0}, count);
					return;
				}

				std::atomic<std::size_t> next{0};
				const auto task = [&]()
				{
					for (;;)
					{
						const auto begin = next.fetch_add(grain, std::memory_order_relaxed);
						if (begin >= count)
						{
							break;
						}
						const auto end = std::min(begin + grain, count);
						fn(begin, end);
					}
				};

				std::function<void()> work = task;
				{
					std::lock_guard lock(this->mutex_);
					this->current_fn_ = &work;
					this->generation_++;
					this->active_workers_ = this->workers_.size();
				}
				this->cv_.notify_all();

				g_in_pool = true;
				task();
				g_in_pool = false;

				std::unique_lock lock(this->mutex_);
				this->done_cv_.wait(lock, [&]() { return this->active_workers_ == 0; });
				this->current_fn_ = nullptr;
			}

		private:
			pool()
			{
				const auto target = std::max(1u, utils::flags::get_thread_count());
				const auto worker_count = target > 1u ? target - 1u : 0u;
				this->workers_.reserve(worker_count);
				for (auto i = 0u; i < worker_count; i++)
				{
					this->workers_.emplace_back([this]() { this->worker_loop(); });
				}
			}

			~pool()
			{
				{
					std::lock_guard lock(this->mutex_);
					this->stop_ = true;
				}
				this->cv_.notify_all();
				for (auto& t : this->workers_)
				{
					if (t.joinable())
					{
						t.join();
					}
				}
			}

			void worker_loop()
			{
				g_in_pool = true;
				std::size_t seen_gen = 0;
				for (;;)
				{
					std::function<void()>* work = nullptr;
					{
						std::unique_lock lock(this->mutex_);
						this->cv_.wait(lock, [&]() { return this->stop_ || this->generation_ != seen_gen; });
						if (this->stop_)
						{
							break;
						}
						seen_gen = this->generation_;
						work = this->current_fn_;
					}

					if (work)
					{
						(*work)();
					}

					{
						std::lock_guard lock(this->mutex_);
						if (this->active_workers_ > 0)
						{
							this->active_workers_--;
							if (this->active_workers_ == 0)
							{
								this->done_cv_.notify_one();
							}
						}
					}
				}
				g_in_pool = false;
			}

			std::vector<std::thread> workers_;
			std::mutex run_mutex_;
			std::mutex mutex_;
			std::condition_variable cv_;
			std::condition_variable done_cv_;
			std::function<void()>* current_fn_ = nullptr;
			std::size_t generation_ = 0;
			std::size_t active_workers_ = 0;
			bool stop_ = false;
		};
	}

	template <typename Fn>
	void for_each(const std::size_t count, const std::size_t grain, Fn&& fn)
	{
		detail::pool::instance().run(count, std::max<std::size_t>(1, grain), std::forward<Fn>(fn));
	}
}
