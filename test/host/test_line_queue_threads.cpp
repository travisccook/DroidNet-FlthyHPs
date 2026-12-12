// Two-thread test of src/mesh/line_queue.h with a real lock: a producer thread stands in for
// WCB_Client's Wi-Fi-task callback, the main thread for loop(). Every line pushed is either
// received, in order, or counted as dropped. Run under ThreadSanitizer by run.sh (stage 6t).
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
#include "../../src/mesh/line_queue.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>

struct MutexLock {
  std::mutex m;
  void lock() { m.lock(); }
  void unlock() { m.unlock(); }
};
#ifdef LQ_NO_LOCK   // the RED run: no lock, so ThreadSanitizer must report a race
typedef NoLock TestLock;
#else
typedef MutexLock TestLock;
#endif

int main() {
  static LineQueue<TestLock, 8, 96> q;
  const int N = 200000;
  std::atomic<bool> done(false);
  std::atomic<long> accepted(0);
  std::thread producer([&] {
    char line[16];
    for (int i = 0; i < N; i++) {
      snprintf(line, sizeof line, "L%d", i);
      if (q.push((uint8_t)(i % 20 + 1), line)) accepted++;
      if ((i & 63) == 0) std::this_thread::yield();
    }
    done = true;
  });
  long received = 0, last = -1, outOfOrder = 0, badSender = 0;
  char out[96]; uint8_t sender = 0;
  while (true) {
    if (q.pop(out, &sender)) {
      long n = strtol(out + 1, nullptr, 10);
      if (n <= last) outOfOrder++;
      if (sender != (uint8_t)(n % 20 + 1)) badSender++;
      last = n; received++;
    } else if (done) {
      if (!q.pop(out, &sender)) break;
      long n = strtol(out + 1, nullptr, 10);
      if (n <= last) outOfOrder++;
      last = n; received++;
    }
  }
  producer.join();
  bool ok = received == accepted && (long)q.dropped() == (N - accepted < 65535 ? N - accepted : 65535)
            && outOfOrder == 0 && badSender == 0 && received > 0;
  printf("%s  pushed %d, received %ld, dropped %u, out of order %ld, wrong sender %ld\n",
         ok ? "OK " : "FAIL", N, received, (unsigned)q.dropped(), outOfOrder, badSender);
  return ok ? 0 : 1;
}
