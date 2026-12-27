#pragma once

#include <atomic>
#include <condition_variable>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include <utils/flags.hpp>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace detail
		{
			struct parallel_job
			{
				std::uint32_t count = 0;
				std::function<void(std::uint32_t, std::uint32_t)> fn;
				std::atomic<std::uint32_t> next{ 0 };
				std::atomic<std::uint32_t> finished{ 0 };
				std::atomic<std::uint32_t> slots{ 0 };
				std::mutex error_mutex;
				std::exception_ptr error;
				std::mutex done_mutex;
				std::condition_variable done;

				void work(const std::uint32_t slot)
				{
					for (;;)
					{
						const auto i = this->next++;
						if (i >= this->count)
						{
							return;
						}
						try
						{
							this->fn(i, slot);
						}
						catch (...)
						{
							std::lock_guard _(this->error_mutex);
							if (!this->error)
							{
								this->error = std::current_exception();
							}
							const auto taken = this->next.exchange(this->count);
							if (taken < this->count)
							{
								this->complete(this->count - taken);
							}
						}
						this->complete(1);
					}
				}

				void complete(const std::uint32_t n)
				{
					if (this->finished.fetch_add(n) + n == this->count)
					{
						std::lock_guard _(this->done_mutex);
						this->done.notify_all();
					}
				}
			};

			class thread_pool // started once: every thread start and exit runs each DLL's attach / detach under the loader lock
			{
			public:
				static thread_pool& get()
				{
					static auto* pool = new thread_pool(); // never destroyed: its detached threads wait on its members
					return *pool;
				}

				std::uint32_t size() const
				{
					return static_cast<std::uint32_t>(this->threads_.size());
				}

				void submit(const std::shared_ptr<parallel_job>& job)
				{
					{
						std::lock_guard _(this->mutex_);
						this->jobs_.push_back(job);
					}
					this->wake_.notify_all();
				}

			private:
				thread_pool()
				{
					const auto count = std::max(1u, utils::flags::get_thread_count());
					for (auto i = 0u; i < count; i++)
					{
						this->threads_.emplace_back([this]
						{
							this->loop();
						});
						this->threads_.back().detach();
					}
				}

				void loop()
				{
					for (;;)
					{
						std::shared_ptr<parallel_job> job;
						{
							std::unique_lock lock(this->mutex_);
							this->wake_.wait(lock, [&]
							{
								while (!this->jobs_.empty() && this->jobs_.front()->next >= this->jobs_.front()->count)
								{
									this->jobs_.pop_front();
								}
								return !this->jobs_.empty();
							});
							job = this->jobs_.front();
						}
						job->work(job->slots++);
					}
				}

				std::mutex mutex_;
				std::condition_variable wake_;
				std::deque<std::shared_ptr<parallel_job>> jobs_;
				std::vector<std::thread> threads_;
			};
		}

		template <typename F>
		void parallel_for(const std::uint32_t count, F&& fn)
		{
			if (!count)
			{
				return;
			}
			auto job = std::make_shared<detail::parallel_job>();
			job->count = count;
			job->fn = [&fn](const std::uint32_t i, const std::uint32_t slot)
			{
				fn(i, slot);
			};
			if (count > 1)
			{
				detail::thread_pool::get().submit(job);
			}
			job->work(job->slots++);
			{
				std::unique_lock lock(job->done_mutex);
				job->done.wait(lock, [&]
				{
					return job->finished >= job->count;
				});
			}
			if (job->error)
			{
				std::rethrow_exception(job->error);
			}
		}
	}
}
