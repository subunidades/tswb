#include <cstdio>
#include <string>
#include <thread>

#include "http.hpp"
#include "tswb/mldsa.hpp"

using namespace tswb::server;
using Buf = std::vector<std::uint8_t>;

static int failures = 0;
static void check(const char* name, bool ok) {
  if (!ok) { std::printf("FAIL %s\n", name); ++failures; }
}

int main() {
  const Buf seed(tswb::kSeedSize, 3);
  std::int64_t now = 1000;
  Store store(":memory:", tswb::mldsa87_public_key(seed), [&] { return now; });
  const Principal alice{"t1", "alice"}, bob{"t2", "bob"};
  const auto id_of = [](const Response& r) { return r.body.substr(11, 32); };

  const auto first = store.submit(alice, "k1", "work");
  check("accepted", first.status == 202);
  check("replay", store.submit(alice, "k1", "work").body == first.body);
  check("reuse", store.submit(alice, "k1", "other").status == 422);
  check("no key", store.submit(alice, "", "work").status == 400);
  check("too big", store.submit(alice, "k9", std::string(Store::kMaxRequest + 1, 'a')).status == 413);
  now += Store::kKeyTtl + 1;
  check("replay after expiry", store.submit(alice, "k1", "work").body == first.body);
  check("other tenant", store.submit(bob, "k1", "work").body != first.body);

  const std::string id = id_of(first);
  check("queued", store.job(alice, id).body.find("queued") != std::string::npos);
  check("job hidden", store.job(bob, id).status == 404);

  const Buf box = tswb::encode(1, Buf(500, 'r'), true);
  const Buf sig = tswb::mldsa87_sign(seed, tswb::signed_region(box));
  Buf bad = sig;
  bad[0] ^= 1;
  check("bad signature refused", !store.complete(id, box, bad));
  check("complete", store.complete(id, box, sig));
  check("only once", !store.complete(id, box, sig));
  const std::string sha = sha256_hex(box);
  check("done", store.job(alice, id).body.find(sha) != std::string::npos);

  const std::string token(32, 'a'), other(32, 'b');
  const auto digest = [](const std::string& s) {
    return sha256_hex({reinterpret_cast<const std::uint8_t*>(s.data()), s.size()});
  };
  httplib::Server http;
  add_routes(http, store, {{digest(token), alice}, {digest(other), bob}});
  const int port = http.bind_to_any_port("127.0.0.1");
  std::thread server([&] { http.listen_after_bind(); });
  http.wait_until_ready();
  httplib::Client client("127.0.0.1", port);
  const auto auth = [](const std::string& t) { return httplib::Headers{{"Authorization", "Bearer " + t}}; };
  const std::string url = "/v1/artifacts/" + sha, body(box.begin(), box.end());

  auto r = client.Get(url);
  check("no token", r && r->status == 401);
  r = client.Get(url, auth(other));
  check("cross tenant", r && r->status == 404);
  r = client.Get(url, auth(token));
  check("download", r && r->status == 200 && r->body == body);
  auto headers = auth(token);
  headers.emplace("Range", "bytes=0-3");
  r = client.Get(url, headers);
  check("range", r && r->status == 206 && r->body == "TSWB");
  headers = auth(token);
  headers.emplace("Idempotency-Key", "h1");
  r = client.Post("/v1/jobs", headers, "over http", "application/octet-stream");
  check("post", r && r->status == 202);

  http.stop();
  server.join();
  std::printf(failures ? "%d FAILED\n" : "ALL TESTS PASSED\n", failures);
  return failures != 0;
}
