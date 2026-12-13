// SPDX-License-Identifier: GPL-3.0-or-later
#define main fixture_main
#include "tests/host/msgtest.cpp"
#undef main

static uint64_t clock_ns() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return static_cast<uint64_t>(t.tv_sec) * 1000000000 + t.tv_nsec;
}

int main() {
  shm::init();
  ipc::init(getpid());
  const uint32_t port = ipc::port_allocate(1);
  for (unsigned bytes : {0u, 12u, 24u, 28u, 32u, 128u}) {
    uint32_t send[40] = {20, 24 + bytes, port, 0, 0, 0x4321};
    uint32_t recv[40]{};
    auto one = [&](unsigned i) {
      if (bytes) send[6] = i;
      ipc::KeventMessage meta{};
      if (ipc::kernel_send(port, 20, reinterpret_cast<uint8_t*>(send), send[1]) ||
          ipc::receive_into(port, 2, reinterpret_cast<uint64_t>(recv), sizeof recv, false, meta) ||
          recv[1] != send[1] || recv[5] != send[5] || (bytes && recv[6] != i)) std::abort();
    };
    for (unsigned i = 0; i < 8000; ++i) one(i);
    const unsigned repeats = 180000;
    const auto start = clock_ns();
    for (unsigned i = 0; i < repeats; ++i) one(i);
    std::printf("%u %.2f\n", bytes, double(clock_ns() - start) / repeats);
  }
}
