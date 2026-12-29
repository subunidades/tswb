// tswb-worker keygen SEED PUBLIC   write a new test key pair
// tswb-worker                      run jobs; TSWB_SEED=file  TSWB_DB=file
#include <fcntl.h>
#include <openssl/rand.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>

#include "tswb/mldsa.hpp"
#include "worker.hpp"

namespace {

// Never overwrites an existing file.
bool write_new(const char* path, const std::vector<std::uint8_t>& data, mode_t mode) {
  const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, mode);
  if (fd < 0) return false;
  const bool ok = write(fd, data.data(), data.size()) == static_cast<ssize_t>(data.size());
  return close(fd) == 0 && ok;
}

}  // namespace

int main(int argc, char** argv) {
  using namespace tswb::server;
  if (argc == 4 && std::string(argv[1]) == "keygen") {
    std::vector<std::uint8_t> seed(tswb::kSeedSize);
    if (RAND_bytes(seed.data(), int(seed.size())) != 1 || !write_new(argv[2], seed, 0600) ||
        !write_new(argv[3], tswb::mldsa87_public_key(seed), 0644)) {
      std::fputs("keygen failed (do the files already exist?)\n", stderr);
      return 1;
    }
    return 0;
  }
  const char* seed_path = std::getenv("TSWB_SEED");
  std::ifstream file(seed_path ? seed_path : "", std::ios::binary);
  const std::vector<std::uint8_t> seed(std::istreambuf_iterator<char>(file), {});
  if (argc != 1 || seed.size() != tswb::kSeedSize) {
    std::fputs("usage: tswb-worker [keygen SEED PUBLIC]; set TSWB_SEED\n", stderr);
    return 1;
  }
  const char* db = std::getenv("TSWB_DB");
  Store store(db ? db : "tswb.db", tswb::mldsa87_public_key(seed),
              [] { return std::int64_t(std::time(nullptr)); });
  for (;;) {
    try {
      if (run_one(store, seed)) continue;
    } catch (const std::exception& e) {
      std::fprintf(stderr, "worker: %s\n", e.what());
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
