#pragma once
#include "seraph.h"
#include "field_palette.h"

namespace seraph {
// InitFlagAndVariableOfStart clears six pages, not FFSmith's eight-page headroom.
// Special fields without established initialization remain unknown until supplied.
class FieldBanks {
public:
    explicit FieldBanks(int basePage);
    int page() const { return page_; }
    bool flag(int bank,int index) const;
    void setFlag(int bank,int index,bool value);
    std::int32_t variable(int bank,int index) const;
    void setVariable(int bank,int index,std::int32_t value);
    std::optional<std::int32_t> messageBank,story,mainMode,system5,system6,system7;
private:
    int basePage_,page_;
    std::array<std::uint32_t,4> flags0_{};
    std::array<std::array<std::uint32_t,16>,6> flags1_{},flags3_{};
    std::array<std::uint32_t,3> flags2_{};
    std::array<std::uint32_t,6> flags4_{};
    std::uint32_t flags5_=0; // InitGameData explicitly clears GameClass+0x1a174.
    std::array<std::int32_t,128> vars0_{};
    // +e9ac: 32 work words followed by six 80-word pages (+ea2c).
    std::array<std::int32_t,512> workAndPages_{};
    std::array<std::int32_t,24> vars3_{};
    std::array<std::array<std::int32_t,8>,6> vars4_{};
    std::uint32_t& flagWord(int bank,int index);
    std::int32_t& variableCell(int bank,int index);
};
FieldBanks scenarioFieldBanks(const ScenarioStart&,int scenarioId);
std::int32_t fieldCalculate(std::int32_t left,int operation,std::int32_t right);
bool fieldCompare(std::int32_t left,int operation,std::int32_t right);
std::int32_t fieldReference(const FieldBanks&,int target,int parameter,int type,std::int32_t index);
bool fieldEventAppears(const FieldEvent&,const FieldBanks&);
struct FieldTrigger { int type,parameter; };
// Caller supplies observed player tile/layer and movement/key edges. Only local events.
std::vector<FieldTrigger> fieldRangeTriggers(const std::vector<FieldEvent>&,const FieldBanks&,
    int layer,int x,int y,bool moveEnded,bool selectPressed);
bool fieldEventStarts(const std::vector<FieldEvent>& localAndCommon,std::size_t event,
    const FieldBanks&,const std::vector<FieldTrigger>&,bool rootActive);

enum class FieldOutcome { running,waiting,finished,service };
struct FieldLocation { int event; std::size_t block,sourceOffset; };
struct FieldService {
    // Original packets retained for an explicit native service; never auto-acknowledged.
    FieldLocation location;
    std::uint8_t opcode;
    std::vector<std::int32_t> arguments;
};
// A single original root/call stack. Cross-root arbitration is a separate boundary.
class FieldMachine {
public:
    FieldMachine(std::vector<FieldEvent> localAndCommon,int eventId,int block=0);
    FieldLocation location() const;
    FieldOutcome step(FieldBanks&);
    // Original timer UpdateWait semantics: decrement first, release at <=0.
    bool tickWait(const PaletteControllers* palettes=nullptr,std::vector<FieldTrigger>* triggers=nullptr);
    const std::optional<FieldService>& service() const { return service_; }
    // Only the service implementation may call this after completing its contract.
    void completeService();
    void applyPaletteService(FieldPaletteScene&);
    bool finished() const { return stack_.empty(); }
    std::size_t depth() const { return stack_.size(); }
    bool waiting() const { return wait_.has_value() || paletteWait_.has_value(); }
    std::optional<int> paletteWaitController() const { return paletteWait_; }
private:
    struct Frame { std::size_t event,block; };
    std::vector<FieldEvent> events_;
    std::vector<Frame> stack_;
    std::optional<std::int32_t> wait_;
    std::optional<int> paletteWait_;
    std::optional<FieldService> service_;
    std::size_t findEvent(int id) const;
    void validateBlock(std::size_t event,int block) const;
};
// Logical asynchronous reservation, separate from playback. The previous track
// can remain unknown until the platform sound lifecycle has been initialized.
struct FieldSoundReservation {
    int id,mode;
    bool sourceFlag1c=false; // Original reservation byte is cleared; meaning not inferred here.
    std::optional<bool> restart;
};
struct FieldSceneServices {
    int controlEventId;
    bool controlVisible=true; // InitChara 0x443, then InitPlayer OR 0xc00.
    std::optional<int> playingBgm,currentMapBgm;
    std::optional<FieldSoundReservation> soundReservation;
    // Empty until native field resource ownership supplies a proven snapshot.
    std::optional<FieldPaletteScene> palette;
    explicit FieldSceneServices(const Bytes& fieldConstants);
    // Implements only ReserveBGM and the control actor's visible bit.
    // Other services remain pending. The event loop separately handles palette waits.
    bool apply(const FieldService&);
};
struct FieldDispatch {
    FieldOutcome outcome;
    std::optional<FieldService> service;
};
class FieldEventLoop {
public:
    explicit FieldEventLoop(std::vector<FieldEvent> localAndCommon);
    // One MoveEvent pass. Scene-change, appearance side effects on NPCs and
    // non-timer wait producers remain explicit integration boundaries.
    FieldDispatch tick(FieldBanks&,const std::vector<FieldTrigger>&,FieldSceneServices&);
    const std::vector<FieldLocation>& trace() const { return trace_; }
private:
    std::vector<FieldEvent> events_;
    std::vector<std::optional<FieldMachine>> roots_;
    std::vector<FieldLocation> trace_;
};
}
