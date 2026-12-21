#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace seraph {
struct LanSavePeer {
    std::uint32_t address=0;
    std::uint16_t port=0;
    std::string label;
};

enum class LanSavePhase {waiting,pairing,transferring,received,sent,failed};
struct LanSaveStatus {
    LanSavePhase phase=LanSavePhase::waiting;
    std::vector<LanSavePeer> peers;
    std::string code,error;
};

// An empty payload discovers senders. A nonempty payload advertises one
// save until a receiver connects. Closing the session cancels its worker.
// The transport owns no paths and never writes a save.
class LanSaveTransfer {
public:
    explicit LanSaveTransfer(std::vector<std::uint8_t> outgoing={});
    ~LanSaveTransfer();
    LanSaveStatus status() const;
    void choose(const LanSavePeer&);
    void confirmPair();
    std::vector<std::uint8_t> takeReceived();
private:
    struct Session;
    std::unique_ptr<Session> session_;
};
}
