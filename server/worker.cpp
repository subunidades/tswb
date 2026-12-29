#include "worker.hpp"

#include <cstdio>

#include "tswb/mldsa.hpp"

namespace tswb::server {

bool run_one(Store& store, Bytes seed) {
  const auto job = store.next();
  if (!job) return false;
  // Placeholder processing: the result is the input. Replace this with the real job.
  const Bytes input{reinterpret_cast<const std::uint8_t*>(job->payload.data()), job->payload.size()};
  const auto container = encode(kPlaceholderKind, input, true);
  const auto signature = mldsa87_sign(seed, signed_region(container));
  if (!store.complete(job->id, container, signature)) {
    std::fprintf(stderr, "job %s failed\n", job->id.c_str());
    store.fail(job->id);  // no effect if another worker already completed it
  }
  return true;
}

}  // namespace tswb::server
