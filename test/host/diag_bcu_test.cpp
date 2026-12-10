// Host regression tests for session authorization, transport and cancellation.
#include <cassert>
#include <functional>
#include <iostream>
#include <Arduino.h>
#include "../../src/kline.h"
uint64_t fakeMicros = 1000000;
HardwareSerial Serial, Serial2;
using Bytes = std::vector<uint8_t>;
static std::vector<Bytes> sent;
static std::function<KStatus(const Bytes&, KResponse&)> responder;
namespace kline {
KStatus request(const uint8_t* p, uint8_t n, KResponse& r, uint32_t, bool (*cancelBeforeTx)()) {
  if (cancelBeforeTx && cancelBeforeTx()) return KStatus::CANCELLED;
  sent.emplace_back(p, p + n); return responder(sent.back(), r);
}
KStatus stopCommunication(KResponse& r, uint32_t) {
  const uint8_t stop[] = {0x82}; return request(stop, 1, r);
}
KStatus requestAddressed(uint8_t, uint8_t, const uint8_t* p, uint8_t n, KResponse& r) { return request(p, n, r); }
KStatus slowInit(uint8_t, uint32_t, SlowInitReport&) { return KStatus::TIMEOUT; }
void begin() {}
void fastInit(uint32_t) {}
void transceiverEnable(bool) {}
void sniffPoll() {}
void logText(const char*) {}
const char* statusText(KStatus s) { return s == KStatus::OK ? "ok" : "error"; }
}
#include "../../src/td5_security.cpp"
#include "../../src/td5.cpp"

static KStatus reply(KResponse& r, std::initializer_list<uint8_t> data, KStatus status = KStatus::OK) {
  r = KResponse{}; r.len = data.size(); std::copy(data.begin(), data.end(), r.data);
  if (status == KStatus::NEGATIVE) r.nrc = r.data[2];
  return status;
}
static void connected() {
  td5::setState(Td5State::STOPPED, nullptr);
  td5::S.module = Module::BCU;
  td5::setState(Td5State::CONNECTED, nullptr);
  td5::S.security = true;
  td5::S.devMode = true;
  sent.clear();
}
static void poll() { td5::bcuNextPoll = millis(); td5::pollBcu(); }

int main() {
  // Public car observations: four data bytes, auth provenance and possible echoes.
  bcu::Scan scan;
  assert(scan.begin(false));
  KResponse sample{};
  reply(sample, {0x61, 0x20, 1, 2, 3, 4});
  scan.accept(KStatus::OK, sample, 100, false);
  assert(!scan.rows[0].authenticated && !scan.rows[0].authRequired);
  sample.data[1] = 0x21;
  scan.accept(KStatus::OK, sample, 200, false);
  assert(scan.rows[1].possibleEcho && scan.rows[1].status == KStatus::OK);
  sample.data[1] = 0x22;
  scan.accept(KStatus::OK, sample, 300, true);
  assert(scan.rows[2].authenticated && !scan.rows[2].possibleEcho);
  sample.data[1] = 0x23; sample.len = 7;
  scan.accept(KStatus::OK, sample, 400, false);
  assert(scan.rows[3].status == KStatus::BAD_FORMAT);
  scan.next = 11;
  reply(sample, {0x61, 0xD8, 1, 2, 3, 4});
  scan.accept(KStatus::OK, sample, 500, false);
  assert(scan.rows[11].authRequired);
  sample.data[1] = 0xD9;
  scan.accept(KStatus::OK, sample, 600, true);
  assert(!scan.rows[12].authRequired && scan.rows[12].authenticated);

  
  unsigned computed = 0;
  auto compute = [&](uint16_t seed, uint16_t& key) { ++computed; assert(seed == 0x1234); key = 0xABCD; return true; };
  auto transport = [](const uint8_t* p, uint8_t n, KResponse& r) { return kline::request(p, n, r); };
  for (bool swap : {false, true}) {
    sent.clear();
    responder = [swap](const Bytes& req, KResponse& r) {
      if (req == Bytes{0x27, 1}) return swap ? reply(r, {0x67, 1, 0x34, 0x12}) : reply(r, {0x67, 1, 0x12, 0x34});
      assert(req == (swap ? Bytes{0x27, 2, 0xCD, 0xAB} : Bytes{0x27, 2, 0xAB, 0xCD}));
      return reply(r, {0x67, 2});
    };
    assert(bcu::securityAccess(transport, compute, swap).unlocked && sent.size() == 2);
  }
  assert(computed == 2);
  for (Bytes invalid : {Bytes{0x67}, Bytes{0x67, 2, 0x12, 0x34}, Bytes{0x61, 1, 0x12, 0x34}, Bytes{0x67, 1, 0x12, 0x34, 0}}) {
    sent.clear();
    responder = [&](const Bytes&, KResponse& r) { r.len = invalid.size(); std::copy(invalid.begin(), invalid.end(), r.data); return KStatus::OK; };
    assert(!bcu::securityAccess(transport, compute, false).unlocked && sent.size() == 1);
  }
  assert(computed == 2);
  for (uint8_t nrc : {0x35, 0x36, 0x37}) {
    sent.clear();
    responder = [nrc](const Bytes& req, KResponse& r) {
      if (req[1] == 1) return reply(r, {0x67, 1, 0x12, 0x34});
      return reply(r, {0x7F, 0x27, nrc}, KStatus::NEGATIVE);
    };
    assert(!bcu::securityAccess(transport, compute, false).unlocked && sent.size() == 2);
  }
  sent.clear();
  responder = [](const Bytes&, KResponse& r) { return reply(r, {0x67, 1, 0x12, 0x34}); };
  assert(!bcu::securityAccess(transport, [](uint16_t, uint16_t&) { return false; }, false).unlocked);
  assert(sent.size() == 1);
  for (Bytes invalid : {Bytes{0x67}, Bytes{0x67, 1}, Bytes{0x67, 2, 0}}) {
    responder = [&](const Bytes& req, KResponse& r) {
      if (req[1] == 1) return reply(r, {0x67, 1, 0x12, 0x34});
      r.len = invalid.size(); std::copy(invalid.begin(), invalid.end(), r.data); return KStatus::OK;
    };
    assert(!bcu::securityAccess(transport, compute, false).unlocked);
  }

  td5::begin();
#ifdef BCU_KEYGEN_AVAILABLE
  
  uint16_t key;
  assert(bcuComputeKey(0, key) && key == 0xAA77);
  // Worked examples in the BCU algorithm documentation.
  assert(bcuComputeKey(0x892B, key) && key == 0x0E79);
  assert(bcuComputeKey(0x1B42, key) && key == 0x04C1);
  assert(bcuComputeKey(0x6BBE, key) && key == 0xFFFF);
  assert(bcuComputeKey(0x6BBF, key) && key == 0xFFFF);
  assert(bcuComputeKey(0xFFBF, key) && key == 0xCCF5);
  assert(bcuComputeKey(0xFFFF, key) && key == 0xCCF5);
  connected(); td5::S.security = false;
  responder = [](const Bytes& req, KResponse& r) {
    if (req == Bytes{0x27, 1}) return reply(r, {0x67, 1, 0, 0});
    assert(req == Bytes({0x27, 2, 0xAA, 0x77})); return reply(r, {0x67, 2});
  };
  assert(td5::bcuSecurityAccess() && td5::S.security);
  
  responder = [](const Bytes&, KResponse& r) { return reply(r, {0x67}); };
  assert(!td5::bcuSecurityAccess() && !td5::S.security);
#else
  
#endif
  responder = [](const Bytes& req, KResponse& r) {
    if (req == Bytes{0x3E, 1}) return reply(r, {0x7E});
    assert(req.size() == 6 && req[0] == 0x3B);
    return reply(r, {0x7B, req[1]});
  };
  for (size_t i = 0; i < bcu::ACTION_COUNT; ++i) {
    connected();
    assert(td5::runBcuActuator(i));
    assert(!td5::runBcuActuator(i)); 
    poll();
    const auto& a = bcu::ACTIONS[i];
    assert(sent.size() == 2 && sent.back() == Bytes(a.frame + 1, a.frame + 7));
    assert(td5::S.bcuLastAction == int(i) && td5::S.bcuActionPending < 0 && !td5::S.bcuActionBusy);
    poll(); assert(sent.size() == 3 && sent.back()[0] == 0x3E); 
  }
  connected(); assert(!td5::runBcuActuator(-1) && !td5::runBcuActuator(31));
  td5::S.security = false; assert(!td5::runBcuActuator(0));          
  td5::S.security = true; td5::S.devMode = false; assert(!td5::runBcuActuator(0)); 
  
  connected(); assert(td5::runBcuActuator(0)); td5::S.devMode = false; poll();
  assert(sent.size() == 1 && sent[0][0] == 0x3E);
  
  responder = [](const Bytes& req, KResponse& r) {
    assert(req == Bytes{0x82}); return reply(r, {0xC2});
  };
  for (Td5Cmd c : {Td5Cmd::CONNECT, Td5Cmd::CONNECT_SLABS, Td5Cmd::DISCONNECT, Td5Cmd::SNIFF_ON}) {
    connected(); assert(td5::runBcuActuator(0));
    td5::command(c); td5::handleCommands();
    assert(td5::S.bcuActionPending < 0 && !td5::S.security);
    assert(sent.size() == 1 && sent[0] == Bytes{0x82});
  }
  
  connected(); td5::setState(Td5State::WAITING, nullptr);
  td5::command(Td5Cmd::DISCONNECT); td5::handleCommands();
  assert(sent.empty() && td5::S.state == Td5State::STOPPED);
  
  connected();
  responder = [](const Bytes&, KResponse&) { return KStatus::TIMEOUT; };
  td5::command(Td5Cmd::DISCONNECT); td5::handleCommands();
  assert(sent.size() == 1 && td5::S.state == Td5State::STOPPED);
  
  // Developer mode off with the BCU connected: it stays connected read-only.
  connected();
  td5::setDevMode(false); td5::handleCommands();
  assert(sent.empty() && td5::S.state == Td5State::CONNECTED && td5::S.module == Module::BCU);
  assert(!td5::runBcuActuator(0));
  // BCU connection without developer mode is allowed (read-only).
  td5::setState(Td5State::STOPPED, nullptr); td5::S.module = Module::ECU; td5::S.devMode = false;
  td5::command(Td5Cmd::CONNECT_BCU); td5::handleCommands();
  assert(td5::S.module == Module::BCU && td5::S.state == Td5State::CONNECTING);
  td5::setState(Td5State::STOPPED, nullptr);
  
  connected(); td5::S.module = Module::ECU; td5::setDevMode(false); td5::handleCommands();
  assert(sent.empty() && td5::S.state == Td5State::CONNECTED);
  
  connected(); td5::S.security = false; td5::S.bcuUnlockPending = true; td5::S.devMode = false;
  responder = [](const Bytes& req, KResponse& r) { assert(req[0] == 0x3E); return reply(r, {0x7E}); };
  poll(); assert(sent.size() == 1 && !td5::S.security);
  connected(); assert(td5::runBcuActuator(0));
  td5::setState(Td5State::WAITING, nullptr);
  assert(td5::S.bcuActionPending < 0 && !td5::S.security);
  connected();
  responder = [](const Bytes& req, KResponse& r) {
    if (req[0] == 0x3E) return reply(r, {0x7E});
    return KStatus::TIMEOUT;
  };
  assert(td5::runBcuActuator(0)); poll(); poll();
  assert(sent.size() == 3 && sent.back()[0] == 0x3E && !td5::S.bcuActionBusy);
  connected();
  responder = [](const Bytes& req, KResponse& r) {
    if (req[0] == 0x3E) return reply(r, {0x7E});
    return reply(r, {0x7F, 0x3B, 0x33}, KStatus::NEGATIVE);
  };
  assert(td5::runBcuActuator(0)); poll();
  assert(!td5::S.security && !td5::runBcuActuator(0));
  assert(std::string(td5::stateJson().c_str()).find("\"bcuActionReply\":\"7F 3B 33\"") != std::string::npos);
  
  auto secReset = [] { td5::setSecFail(""); td5::secRetryReq = false; };
#ifdef BCU_KEYGEN_AVAILABLE
  connected(); secReset(); td5::S.security = false; td5::S.bcuUnlockPending = true;
  responder = [](const Bytes& req, KResponse& r) {
    if (req[0] == 0x3E) return reply(r, {0x7E});
    if (req == Bytes{0x27, 1}) return reply(r, {0x67, 1, 0x12, 0x34});
    return reply(r, {0x7F, 0x27, 0x35}, KStatus::NEGATIVE);
  };
  poll();
  assert(sent.size() == 3 && sent[1] == Bytes({0x27, 1}) && sent[2][1] == 2);
  assert(!td5::S.security && td5::S.secFail[0] && !td5::S.bcuUnlockPending);
  const uint16_t fails = td5::S.secFailCount;
  sent.clear(); poll(); poll();                   
  assert(sent.size() == 2 && sent[0][0] == 0x3E && sent[1][0] == 0x3E);
  td5::command(Td5Cmd::SEC_RETRY); td5::handleCommands();
  sent.clear(); poll();                           
  assert(sent.size() == 3 && sent[1] == Bytes({0x27, 1}));
  assert(td5::S.secFailCount == fails + 1 && !td5::secRetryReq);
  sent.clear(); poll();
  assert(sent.size() == 1 && sent[0][0] == 0x3E);
  assert(std::string(td5::stateJson().c_str()).find("\"secFail\":\"BCU 27 02") != std::string::npos);
  // Optional SecurityAccess: no 27 without a request; bcu_sec runs one exchange.
  connected(); secReset(); td5::S.security = false;
  responder = [](const Bytes& req, KResponse& r) {
    if (req[0] == 0x3E) return reply(r, {0x7E});
    if (req == Bytes{0x27, 1}) return reply(r, {0x67, 1, 0x12, 0x34});
    if (req[0] == 0x27) return reply(r, {0x67, 2});
    return KStatus::TIMEOUT;
  };
  poll(); poll();
  assert(sent.size() == 2 && sent[0][0] == 0x3E && sent[1][0] == 0x3E && !td5::S.security);
  td5::S.bcuScan.begin(false);                    // read running: request ignored
  td5::command(Td5Cmd::BCU_SEC); td5::handleCommands();
  assert(!td5::S.bcuUnlockPending);
  td5::S.bcuScan.stop();
  td5::command(Td5Cmd::BCU_SEC); td5::handleCommands();
  assert(td5::S.bcuUnlockPending);
  sent.clear(); poll();
  assert(sent.size() == 3 && sent[1] == Bytes({0x27, 1}) && sent[2][1] == 2);
  assert(td5::S.security && !td5::S.bcuUnlockPending && td5::S.secFail[0] == '\0');
  td5::command(Td5Cmd::BCU_SEC); td5::handleCommands();   // already authenticated
  assert(!td5::S.bcuUnlockPending);
  connected(); td5::S.security = false; td5::S.devMode = false;   // no developer mode
  td5::command(Td5Cmd::BCU_SEC); td5::handleCommands();
  assert(!td5::S.bcuUnlockPending);
#endif
  
  connected(); secReset();
  td5::command(Td5Cmd::SEC_RETRY); td5::handleCommands(); assert(!td5::secRetryReq);
  td5::setSecFail("x"); td5::setState(Td5State::WAITING, nullptr);
  td5::command(Td5Cmd::SEC_RETRY); td5::handleCommands(); assert(!td5::secRetryReq);
  
  connected(); td5::setSecFail("x");
  responder = [](const Bytes&, KResponse& r) { return reply(r, {0xC2}); };
  td5::command(Td5Cmd::CONNECT); td5::handleCommands();
  assert(td5::S.secFail[0] == '\0');
  
  secReset(); connected(); td5::S.module = Module::ECU; td5::S.security = false;
  responder = [](const Bytes& req, KResponse& r) {
    if (req == Bytes{0x27, 1}) return reply(r, {0x67, 1, 0x12, 0x34});
    if (req[0] == 0x27) return reply(r, {0x7F, 0x27, 0x35}, KStatus::NEGATIVE);
    return KStatus::TIMEOUT;
  };
  assert(!td5::ecuSecurityAccess());
  assert(!td5::S.security && std::string(td5::S.secFail) == "ECU: key rejected (NRC 35)");
  td5::command(Td5Cmd::SEC_RETRY); td5::handleCommands(); assert(td5::secRetryReq);
  sent.clear(); td5::pollEcu();
  assert(sent.size() == 2 && sent[0] == Bytes({0x27, 1}) && !td5::secRetryReq);
  responder = [](const Bytes& req, KResponse& r) {
    if (req == Bytes{0x27, 1}) return reply(r, {0x67, 1, 0x12, 0x34});
    return reply(r, {0x67, 2});
  };
  assert(td5::ecuSecurityAccess() && td5::S.security && td5::S.secFail[0] == '\0');
  assert(bcu::actionAllowed(true, true, true));
  assert(!bcu::actionAllowed(true, true, false));
  std::cout << "OK: diagnostic protocol and session checks\n";
  delete td5::cmdQueue; delete td5::actQueue;
}
