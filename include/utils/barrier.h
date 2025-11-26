#pragma once

#include<thread>
#include<condition_variable>
#include<mutex>
#include<functional>

struct Barrier {
  mutable std::mutex m;
  std::condition_variable cv;
  std::size_t size;
  std::ptrdiff_t remaining;
  std::ptrdiff_t phase = 0;
  std::function<void()> completion;
  Barrier( std::size_t s, std::function<void()> f ):
    size(s), remaining(s), completion(std::move(f))
  {}
  void arrive_and_wait()
  {
    auto l = std::unique_lock(m);
    --remaining;
    if (remaining != 0)
    {
      auto myphase = phase+1;
      cv.wait(l, [&]{
        return myphase - phase <= 0;
      });
    }
    else
    {
      completion();
      remaining = size;
      ++phase;
      cv.notify_all();
    }
  }
  void arrive_and_drop()
  {
      auto l = std::unique_lock(m);
      --size;
      --remaining;
      if (remaining == 0) {
          completion();
          remaining = size;
          ++phase;
          cv.notify_all();
      }
  }

};