#include "spiderman1/runtime.h"

#include "crt0_boot.h"
#include "game.h"
#include "guest_code_module.h"
#include "render/screen_widening.h"
#include "runtime/save_wording.h"
#include "runtime/stage_autosave.h"
#include "spiderman1/frame_driver.h"
#include "spiderman1/guest_layout.h"
#include "spiderman1/level_timers.h"
#include "spiderman1/load_floor.h"
#include "spiderman1/platform_facts.h"
#include "spiderman1/screen_skip.h"
#include "spiderman1/session.h"
#include "spiderman1_menu_skin.h"

namespace spider::spider1 {

psx::config::Var<long> webZipSetting("PSXPORT_SPIDER1_WEB_ZIP", 1, psx::config::kSaved);

namespace {

psx::config::Var<bool> cvAutosave("PSXPORT_SPIDER1_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kAutosaveRegistration{cvAutosave};
const psx::config::Registration kWebZipRegistration{webZipSetting};
psx::config::Var<long> cvEffects("PSXPORT_SPIDER1_EFFECTS_VOLUME", 75, psx::config::kSaved);
psx::config::Var<long> cvVoices("PSXPORT_SPIDER1_VOICE_VOLUME", 70, psx::config::kSaved);
psx::config::Var<long> cvMovies("PSXPORT_SPIDER1_MOVIE_VOLUME", 50, psx::config::kSaved);
psx::config::Var<long> cvSpeakers("PSXPORT_SPIDER1_MONO", 0, psx::config::kSaved);
const psx::config::Registration kSoundRegistration{cvEffects, cvVoices, cvMovies, cvSpeakers};
constexpr std::array kSpeakers{"Stereo", "Mono"};

psx::game::TitleIntSetting level(const char *id, const char *label, psx::config::Var<long> &var) {
  return {.id = id, .label = label, .unit = "%", .var = &var, .range = SoundSettings::kLevels};
}

const std::array kSettings{WebZip::setting(webZipSetting),
                           StickCamera::setting(),
                           level("effects_volume", "Music and effects", cvEffects),
                           level("voice_volume", "Voices", cvVoices),
                           level("movie_volume", "Movies", cvMovies),
                           psx::game::TitleIntSetting{.id = "speakers",
                                                      .label = "Speakers",
                                                      .unit = "",
                                                      .var = &cvSpeakers,
                                                      .range = {.min = 0, .max = 1, .step = 1},
                                                      .labels = kSpeakers}};

// The MUSIC AND SOUND page's words, live and in the game record; RE: spider-man-decomp
// docs/notes/menus.md.
const std::array soundWords{
    SoundSettings::Setting{.value = &cvEffects,
                           .live = {0x800A5188u, 2u},
                           .record = {0x800A571Cu, 4u},
                           .most = 0x3FFFu},
    SoundSettings::Setting{
        .value = &cvVoices, .live = {0x800A518Au, 2u}, .record = {0x800A5724u, 4u}, .most = 0xFFu},
    SoundSettings::Setting{
        .value = &cvMovies, .live = {0x800A5186u, 2u}, .record = {0x800A5720u, 4u}, .most = 0x7Fu},
    SoundSettings::Setting{.value = &cvSpeakers,
                           .live = {0x800B5520u, 4u},
                           .record = {0x800A5728u, 4u},
                           .most = 1u,
                           .level = false},
};
const SoundSettings::Layout soundLayout{.settings = soundWords, .applyRecord = 0x8006D1C0u};

// RE: spider-man-decomp docs/notes/saving.md: "game over", then every text the title shows.
constexpr TextTable textTable{.entries = 0x80097760u, .count = 279u};

// RE: spider-man-decomp docs/notes/saving.md (SLUS_008.75).
constexpr StageAutosave::Layout stageAutosave{
    .fileName = "BASLUS-00875SPD",
    .fileBytes = 0xA00u,
    .setting = &cvAutosave,
    .overlays = overlayList,
    .savePrompt = 0x8006F294u,
    .overlayLoad = 0x8001B990u,
    .overlayUnload = 0x8001BDCCu,
    .shellName = 0x800B57E8u,
    .shellHeap = 1u,
    .cardWrite = 0x80014F00u,
    .costume = 0x80046B40u,
    .applyRecord = 0x8006D1C0u,
    .shellChecksum = 0x15394u,
    .shellMerge = 0x1531Cu,
    .frontEndCostumeReturn = 0x18090u,
    .shellAfterCostume = 0u,
    .shellCardItem = 0x1B63Cu,
    .record = 0x800A5688u,
    .recordBytes = 0xB4u,
    .inProgress = 0x800A5700u,
    .recordCostume = 0x800A5704u,
    .fileBuffer = 0x800967CCu,
    .slotsOffset = 0x200u,
    .slotCount = 8u,
    .tailBytes = 0x242u,
    .gameTail = 0x800A51D0u,
    .tailCopyOffset = 0u,
    .tailCopyBytes = 0x242u,
    .resumeRow = 0u,
    .stringCopyN = 0u,
    .levels = levelWarpLayout,
};

// RE: spider-man-decomp docs/notes (SLUS_008.75), View_publish 0x80075D0C.
constexpr render::ScreenLayout screenLayout{
    .viewPublish = 0x80075D0Cu,
    .viewWords = 0x10E8u,
    .fieldCounter = 0x800B546Cu,
    .drawBuffer = 0x800B54A8u,
    .packetCursor = 0x800B54B0u,
    .cameraHeight = 0x800B4FF4u,
    .planes = 0x800AA8DCu,
    .setDrawArea = 0x800824F8u,
    .squareRoot = 0x80081438u,
    .setGeomScreen = 0x8008BF14u,
    .setGeomOffset = 0x8008BF24u,
    .transposeRotation = 0x800814FCu,
    .objectDraws =
        {{{.function = 0x8007ABDCu, .list = 0x800B5650u, .returnPc = 0x80076230u},
          {.function = 0x8007ABDCu, .list = 0x800B5654u, .returnPc = 0x80076240u},
          {.function = 0x8007ABDCu, .list = 0x800B545Cu, .returnPc = 0x80076250u, .byte = true},
          {.function = 0x8007ABDCu, .list = 0x800B53CCu, .returnPc = 0x80076260u, .byte = true},
          {.function = 0x8007A764u, .list = 0x800B545Cu, .returnPc = 0x80076270u, .byte = true}}},
    .screenWindow = 0x800B5918u,
    .projectPlain = 0x8007B628u,
    .projectPacked12 = 0x8007B798u,
    .projectPacked16 = 0x8007B9CCu,
    .projectUntranslated = 0x8007BE90u,
    .clipOutcodes = 0x8007C2ACu,
    .projectFlaggedOffset = 0x8007F278u,
    .projectFlagged12 = 0x8007BBD4u,
    .projectFlagged16 = 0x8007BD04u,
    .projectedVertices = 0x800B58F0u,
    .viewVertices = 0x800B58F4u,
    .reuseCursor = 0x800B5940u,
    .nearFlagPointer = 0x800B58ECu,
    .writeFlaggedFaces = 0x8007F394u,
    .orderingTable = 0x800B5944u,
    .colourTable = 0x800B5914u,
    .packetEnd = 0x800B4FE8u,
    .markFaces = 0x800B58BCu,
    .faceMarks = 0x800B5938u,
    .writeFaces = 0x8007C4D8u,
    .clipFaces = 0x80077EC8u,
    .writeClipped = 0x80079334u,
    .clipList = 0x800B5974u,
    .clipFace = 0x800B5978u,
    .clipSource = 0x800B5988u,
    .clipBuffer = 0x800AAA0Cu,
    .fogColour = 0x800B58C8u,
    .fillFirstHalf = 0x8007D4A0u,
    .fillSecondHalf = 0x8007D4E8u,
    .sealTriangleGrid = 0x8007D57Cu,
    .sealQuadGrid = 0x8007D5C0u,
    .irisDraw = 0x80060CF8u,
    .irisRadius = 0xCA0u,
    .storeImage = 0x80081CB0u,
    .loadImage = 0x80081C50u,
    .exitTintRead = 0x800605C8u,
    .exitTintWrite = 0x800606D4u,
    .hudDraw = 0x80067D88u,
    .hudTimer = 0x800662E8u,
    .hudCompass = 0x800671ACu,
    .pauseBacking = 0x8006A6F0u,
    .pauseMenu = 0x80017AF4u,
    .barDraw = 0x8006D34Cu,
    .moveImage = 0x80081D10u,
};

} // namespace

Runtime::Runtime()
    : spider::Runtime(
          psx::hle::StockVSync({.entry = vsyncAddress, .queryCounter = libetcVblankCountAddress}),
          padBuffers,
          buttonSetup,
          optionsMenuLayout,
          soundLayout,
          guestDmaCallbackTable),
      libgte_(libgteEntries), libcd_(libcdEntries, libcdWorkArea, 0) {}

void Runtime::startProgram(Core &core) {
  psx::game::Crt0Boot{crt0Image}.run(core);
  rewordSaves(core, textTable);
  core.game->frameDriverAs<FrameDriver>().beginGuest(core);
}

void Runtime::registerOverrides(Game &game) {
  spider::Runtime::registerOverrides(game);
  libgte_.bind(game);
  libcd_.bind(game);
  game.frameDriverAs<FrameDriver>().installOverrides();
  session(game.core).stream.install();
  LoadFloor::install(game.core);
  LevelTimers::install(game.core);
  WebZip::install(game.core, webZipLayout);
  StickCamera::install(game.core, stickCameraLayout);
  WebMoves::install<webMovesLayout>(game.core);
  OptionsMenu::install<optionsMenuLayout>(game.core);
  SoundSettings::install<soundLayout>(game.core);
  render::ScreenWidening::install<screenLayout>(game.core);
  replay::DrawReplay::registerOverrides(game.core);
  StageAutosave::registerOverrides<stageAutosave>(game.core);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(game.core);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game, FrameDriver::executeHostTurn);
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &session(core).drawReplay().frame();
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return kSettings;
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &spiderman1_menu::skin;
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &core) const {
  return session(core).promptIcons.fonts(core, promptIconsLayout);
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &session(core).promptIcons;
}

bool Runtime::skippable(Core &core) const {
  return ScreenSkip::movieUp(core);
}

bool Runtime::quickSaveReady(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().inPlay(core);
}

void Runtime::reportRun(Core &core) const {
  session(core).drawReplay().report();
}

void Runtime::stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) {
  psx::code_module::publishStockReadLanding(core, landing, overlayHeapArena);
}

} // namespace spider::spider1
