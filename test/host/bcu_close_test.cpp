// Host regression tests for session authorization, transport and cancellation.

#include <cassert>
#include <iostream>
#include <Arduino.h>
uint64_t fakeMicros = 1000000;
HardwareSerial Serial, Serial2;
#include "../../src/kline.cpp"
#include "../../src/td5_security.cpp"
#include "../../src/td5.cpp"
using Bytes = std::vector<uint8_t>;
static const Bytes stop{0x01, 0x82, 0x83};

static void connected(Module m = Module::BCU) {
  hostDelayHook = nullptr;
  Serial2 = HardwareSerial{};
  fakeMicros += 1000000;
  kline::lastRxEndMs = 0;
  kline::logHead = kline::logCount = 0;
  td5::S = td5::Shared{};
  td5::S.module = m;
  td5::S.state = Td5State::CONNECTED;
  td5::S.devMode = true;
  td5::closeNeedsStop = false;
  td5::afterClose = Td5Cmd::DISCONNECT;
  td5::faultRequest = td5::secRetryReq = td5::pagesRequest = false;
  xQueueReset(td5::cmdQueue);
  xQueueReset(td5::actQueue);
  kline::transceiverEnable(true);
}
static void rx(const Bytes& frame, unsigned afterMs = 1, unsigned intervalMs = 1) {
  for (size_t i = 0; i < frame.size(); ++i)
    Serial2.push(fakeMicros + uint64_t(afterMs + i * intervalMs) * 1000, frame[i]);
}
static void noMoreTraffic() {
  const Bytes before = Serial2.tx;
  for (unsigned i = 0; i < 4; ++i) {
    delay(2000); td5::handleCommands(); td5::pollBcu(); td5::pollEcu();
  }
  assert(Serial2.tx == before);
}
int main() {
  kline::begin(); td5::begin();

  connected();
  for (unsigned i = 0; i < 8; ++i) td5::command(Td5Cmd::BCU_PAGES);
  td5::S.bcuUnlockPending = true;
  td5::S.bcuActionPending = 0;
  td5::command(Td5Cmd::DISCONNECT);
  assert(td5::S.state == Td5State::CLOSING && td5::cmdQueue->items.empty());
  assert(!td5::S.bcuUnlockPending && td5::S.bcuActionPending < 0);
  unsigned webTicks = 0;
  hostDelayHook = [&] {
    if (Serial2.tx != stop) return;
    ++webTicks;
    assert(std::string(td5::stateJson().c_str()).find("\"state\":\"CLOSING\"") != std::string::npos);
    td5::command(Td5Cmd::DISCONNECT);
    td5::command(Td5Cmd::BCU_SETTINGS);
    td5::pollBcu(); 
    if (webTicks == 10) td5::command(Td5Cmd::CONNECT_SLABS);
  };
  const uint32_t start = millis();
  td5::handleCommands();
  hostDelayHook = nullptr;
  assert(webTicks >= 300 && millis() - start < 400);
  assert(Serial2.tx == stop);
  assert(td5::S.state == Td5State::CONNECTING && td5::S.module == Module::SLABS);
  std::string log = kline::logJson().c_str();
  assert(log.find(">> 01 82 83") != std::string::npos);
  assert(log.find(">> 01 82 83", log.find(">> 01 82 83") + 1) == std::string::npos);
  assert(log.find("3E 01") == std::string::npos);
  std::cout << "Silent BCU, log: " << log << '\n';
  noMoreTraffic();

  for (const Bytes& frame : {Bytes{1, 0xC2, 0xC3}, Bytes{1, 0xC2, 0}, Bytes{1, 0x7E, 0x7F},
                             Bytes{1}, Bytes{3, 0x7F, 0x82, 0x78, 0x7C}, Bytes{}}) {
    connected();
    bool scheduled = false;
    hostDelayHook = [&] {
      if (!scheduled && Serial2.tx == stop) { scheduled = true; rx(frame); }
    };
    td5::command(Td5Cmd::DISCONNECT);
    const uint32_t t = millis();
    td5::handleCommands(); hostDelayHook = nullptr;
    assert(millis() - t <= SESSION_CLOSE_TIMEOUT_MS + 20);
    assert(Serial2.tx == stop && td5::S.state == Td5State::STOPPED);
    assert(hostPinLevels[PIN_KL_SLP] == LOW);
    const std::string closeLog = kline::logJson().c_str();
    const std::string closeMsg = td5::S.msg;
    if (frame == Bytes{1, 0xC2, 0xC3}) {
      assert(closeLog.find("<< 01 C2 C3") != std::string::npos);
      assert(closeMsg == "BCU disconnected: Stop confirmed");
    } else if (frame == Bytes{3, 0x7F, 0x82, 0x78, 0x7C}) {
      assert(closeMsg == "BCU disconnected: Stop rejected (NRC 78)");
      assert(closeLog.find("BCU StopCommunication rejected (7F 82 78)") != std::string::npos);
    } else if (frame.empty()) {
      assert(closeMsg == "BCU disconnected: Stop without response");
    } else {
      assert(closeMsg.find("BCU disconnected: Stop") == 0 && closeMsg != "BCU disconnected: Stop confirmed");
    }
    td5::command(Td5Cmd::DISCONNECT); td5::handleCommands();
    noMoreTraffic();
  }

  connected();
  Bytes longFrame(65, 0); longFrame[0] = 63; longFrame[1] = 0xC2;
  bool scheduled = false;
  hostDelayHook = [&] { if (!scheduled && Serial2.tx == stop) { scheduled = true; rx(longFrame, 1, 20); } };
  td5::command(Td5Cmd::DISCONNECT);
  const uint32_t slowStart = millis();
  td5::handleCommands(); hostDelayHook = nullptr;
  assert(millis() - slowStart <= SESSION_CLOSE_TIMEOUT_MS + 20);
  assert(Serial2.tx == stop && td5::S.state == Td5State::STOPPED);

  connected(); kline::lastRxEndMs = millis();
  bool clicked = false;
  hostDelayHook = [&] { if (!clicked) { clicked = true; td5::command(Td5Cmd::DISCONNECT); } };
  td5::bcuNextPoll = millis(); td5::pollBcu();
  assert(Serial2.tx.empty());
  hostDelayHook = nullptr; td5::handleCommands();
  assert(Serial2.tx == stop);

  connected(); td5::S.bcuUnlockPending = true;
  clicked = false;
  hostDelayHook = [&] {
    if (!clicked && Serial2.tx == Bytes{2, 0x3E, 1, 0x41}) {
      clicked = true; td5::command(Td5Cmd::CONNECT);
    }
  };
  td5::bcuNextPoll = millis(); td5::pollBcu();
  assert(clicked && td5::S.state == Td5State::CLOSING);
  hostDelayHook = nullptr; td5::handleCommands();
  assert(Serial2.tx == (Bytes{2, 0x3E, 1, 0x41, 1, 0x82, 0x83}));
  assert(td5::S.state == Td5State::CONNECTING && td5::S.module == Module::ECU);
  noMoreTraffic();

#ifdef BCU_KEYGEN_AVAILABLE
  
  connected(); td5::S.bcuUnlockPending = true;
  unsigned stage = 0;
  hostDelayHook = [&] {
    if (stage == 0 && Serial2.tx.size() == 4) { ++stage; rx({1, 0x7E, 0x7F}); }
    if (stage == 1 && Serial2.tx.size() == 8) {
      ++stage; td5::command(Td5Cmd::DISCONNECT); rx({4, 0x67, 1, 0x2B, 0x89, 0x20});
    }
  };
  td5::bcuNextPoll = millis(); td5::pollBcu();
  hostDelayHook = nullptr;
  assert(stage == 2 && Serial2.tx.size() == 8 && td5::S.state == Td5State::CLOSING);
  td5::handleCommands();
  assert(Serial2.tx == (Bytes{2, 0x3E, 1, 0x41, 2, 0x27, 1, 0x2A, 1, 0x82, 0x83}));
#endif

  connected(); Serial2.echo = false;
  td5::command(Td5Cmd::DISCONNECT); td5::handleCommands();
  assert(Serial2.tx == Bytes{1} && td5::S.state == Td5State::STOPPED);
  assert(hostPinLevels[PIN_KL_SLP] == LOW);
  noMoreTraffic();

  connected(); fakeMicros = (uint64_t(UINT32_MAX) - 100) * 1000;
  td5::command(Td5Cmd::DISCONNECT); td5::handleCommands();
  assert(Serial2.tx == stop && td5::S.state == Td5State::STOPPED);

  connected(Module::ECU);
  for (unsigned i = 0; i < 8; ++i) td5::command(Td5Cmd::READ_FAULTS);
  td5::command(Td5Cmd::DISCONNECT);
  assert(td5::S.state == Td5State::CLOSING && td5::cmdQueue->items.empty());
  assert(td5::S.msg == std::string("ECU closing"));
  webTicks = 0;
  hostDelayHook = [&] {
    if (Serial2.tx != stop) return;
    ++webTicks;
    td5::command(Td5Cmd::DISCONNECT);
    td5::command(Td5Cmd::READ_FAULTS);
    td5::command(Td5Cmd::SEC_RETRY);
    td5::pollEcu(); 
  };
  const uint32_t ecuStart = millis();
  td5::handleCommands();
  hostDelayHook = nullptr;
  assert(webTicks >= 300 && millis() - ecuStart <= SESSION_CLOSE_TIMEOUT_MS + 20);
  assert(Serial2.tx == stop && td5::S.state == Td5State::STOPPED);
  assert(td5::S.msg == std::string("ECU disconnected: Stop without response"));
  assert(hostPinLevels[PIN_KL_SLP] == LOW);
  log = kline::logJson().c_str();
  assert(log.find("ECU StopCommunication no response; closing complete") != std::string::npos);
  assert(log.find(">> 02 21") == std::string::npos);
  noMoreTraffic();

  connected(Module::ECU);
  scheduled = false;
  hostDelayHook = [&] { if (!scheduled && Serial2.tx == stop) { scheduled = true; rx({1, 0xC2, 0xC3}); } };
  td5::command(Td5Cmd::DISCONNECT);
  td5::handleCommands(); hostDelayHook = nullptr;
  assert(Serial2.tx == stop && td5::S.state == Td5State::STOPPED);
  log = kline::logJson().c_str();
  assert(log.find("<< 01 C2 C3") != std::string::npos);
  assert(log.find("ECU StopCommunication confirmed") != std::string::npos);
  assert(td5::S.msg == std::string("ECU disconnected: Stop confirmed"));

  connected(Module::ECU);
  scheduled = false;
  hostDelayHook = [&] { if (!scheduled && Serial2.tx == stop) { scheduled = true; rx({3, 0x7F, 0x82, 0x10, 0x14}); } };
  td5::command(Td5Cmd::DISCONNECT);
  td5::handleCommands(); hostDelayHook = nullptr;
  assert(Serial2.tx == stop && td5::S.state == Td5State::STOPPED);
  assert(td5::S.msg == std::string("ECU disconnected: Stop rejected (NRC 10)"));
  log = kline::logJson().c_str();
  assert(log.find("ECU StopCommunication rejected (7F 82 10); closing complete") != std::string::npos);
  noMoreTraffic();
  noMoreTraffic();

  connected(Module::ECU);
  clicked = false;
  hostDelayHook = [&] {
    if (!clicked && Serial2.tx == Bytes{2, 0x21, 0x09, 0x2C}) {
      clicked = true; td5::command(Td5Cmd::CONNECT_BCU);
    }
  };
  td5::pollEcu();
  assert(clicked && td5::S.state == Td5State::CLOSING);
  td5::pollEcu();                         
  hostDelayHook = nullptr; td5::handleCommands();
  assert(Serial2.tx == (Bytes{2, 0x21, 0x09, 0x2C, 1, 0x82, 0x83}));
  assert(td5::S.state == Td5State::CONNECTING && td5::S.module == Module::BCU);

  connected(Module::ECU); td5::secRetryReq = true;
  unsigned ecuStage = 0;
  hostDelayHook = [&] {
    if (ecuStage == 0 && Serial2.tx.size() == 4) {
      ++ecuStage; td5::command(Td5Cmd::DISCONNECT); rx({4, 0x67, 1, 0x12, 0x34, 0xB2});
    }
  };
  td5::pollEcu();
  hostDelayHook = nullptr;
  assert(ecuStage == 1 && Serial2.tx == (Bytes{2, 0x27, 1, 0x2A}));
  assert(td5::S.state == Td5State::CLOSING && !td5::S.security && td5::S.secFail[0] == 0);
  td5::handleCommands();
  assert(Serial2.tx == (Bytes{2, 0x27, 1, 0x2A, 1, 0x82, 0x83}) && td5::S.state == Td5State::STOPPED);
  noMoreTraffic();

  connected(Module::ECU);
  td5::command(Td5Cmd::SNIFF_ON); td5::handleCommands();
  assert(Serial2.tx == stop && td5::S.state == Td5State::SNIFFING);

  std::cout << "OK: diagnostic protocol and session checks\n";
}
