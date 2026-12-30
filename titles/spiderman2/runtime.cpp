#include "spiderman2/runtime.h"

#include "game.h"
#include "render/screen_widening.h"
#include "runtime/save_wording.h"
#include "runtime/stage_autosave.h"
#include "spiderman2/frame_driver.h"
#include "spiderman2/guest_facts.h"
#include "spiderman2/overlay_loader.h"
#include "spiderman2/session.h"
#include "spiderman2_menu_skin.h"

#include <array>

#include <lucent/log.h>

namespace spider::enterelectro {

psx::config::Var<long> webZipSetting("PSXPORT_SPIDER2_WEB_ZIP", 1, psx::config::kSaved);

namespace {

psx::config::Var<bool> cvLoadRemoval("PSXPORT_SPIDER2_LOAD_REMOVAL", true, psx::config::kRunOnly);
const psx::config::Registration kLoadRemovalRegistration{cvLoadRemoval};
constexpr std::array<LoadCover::Range, 4> kCoverSpins{{{0x80031FB4u, 0x80031FC0u},
                                                       {0x800320ECu, 0x800320F8u},
                                                       {0x80032390u, 0x8003239Cu},
                                                       {0x80032408u, 0x80032414u}}};

psx::config::Var<bool> cvAutosave("PSXPORT_SPIDER2_AUTOSAVE", true, psx::config::kSaved);
const psx::config::Registration kAutosaveRegistration{cvAutosave};
const psx::config::Registration kWebZipRegistration{webZipSetting};
psx::config::Var<long> cvEffects("PSXPORT_SPIDER2_EFFECTS_VOLUME", 75, psx::config::kSaved);
psx::config::Var<long> cvMusic("PSXPORT_SPIDER2_MUSIC_VOLUME", 75, psx::config::kSaved);
psx::config::Var<long> cvVoices("PSXPORT_SPIDER2_VOICE_VOLUME", 70, psx::config::kSaved);
psx::config::Var<long> cvMovies("PSXPORT_SPIDER2_MOVIE_VOLUME", 50, psx::config::kSaved);
psx::config::Var<long> cvSpeakers("PSXPORT_SPIDER2_MONO", 0, psx::config::kSaved);
const psx::config::Registration kSoundRegistration{
    cvEffects, cvMusic, cvVoices, cvMovies, cvSpeakers};
constexpr std::array kSpeakers{"Stereo", "Mono"};

psx::game::TitleIntSetting level(const char *id, const char *label, psx::config::Var<long> &var) {
  return {.id = id, .label = label, .unit = "%", .var = &var, .range = SoundSettings::kLevels};
}

const std::array kSettings{WebZip::setting(webZipSetting),
                           StickCamera::setting(),
                           level("effects_volume", "Effects", cvEffects),
                           level("music_volume", "Music", cvMusic),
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
                           .live = {0x800B2D5Cu, 2u},
                           .record = {0x800B3216u, 2u},
                           .most = 0x3FFFu},
    SoundSettings::Setting{
        .value = &cvMusic, .live = {0x800B2D62u, 2u}, .record = {0x800B322Au, 2u}, .most = 0x3FFFu},
    SoundSettings::Setting{
        .value = &cvVoices, .live = {0x800B2D5Eu, 2u}, .record = {0x800B321Au, 2u}, .most = 0xFFu},
    SoundSettings::Setting{
        .value = &cvMovies, .live = {0x800B2D5Au, 2u}, .record = {0x800B3218u, 2u}, .most = 0x7Fu},
    SoundSettings::Setting{.value = &cvSpeakers,
                           .live = {0x800C25D4u, 4u},
                           .record = {0x800B321Cu, 1u},
                           .most = 1u,
                           .level = false},
};
const SoundSettings::Layout soundLayout{.settings = soundWords, .applyRecord = 0x8007873Cu};

// RE: spider-man-decomp docs/notes/saving.md: "game over", then every text the title shows.
constexpr TextTable textTable{.entries = 0x800A382Cu, .count = 209u};

// RE: spider-man-decomp docs/notes/saving.md (SLUS_013.78). Save_prompt's YES names the level with
// the lowest completion count, runs shell entry 1 (the save list) and puts the name back.
constexpr StageAutosave::Layout stageAutosave{
    .fileName = "BASLUS-01378",
    .fileBytes = 0x980u,
    .setting = &cvAutosave,
    .overlays = overlayList,
    .savePrompt = 0x8007A3C4u,
    .overlayLoad = 0x8001E8E4u,
    .overlayUnload = 0x8001ED48u,
    .shellName = 0x800C2954u,
    .shellHeap = 1u,
    .cardWrite = 0x80016B28u,
    .costume = 0x8004E4B0u,
    .applyRecord = 0x8007873Cu,
    .shellChecksum = 0xE878u,
    .shellMerge = 0xE7C8u,
    .frontEndCostumeReturn = 0x11F80u,
    .shellAfterCostume = 0xC124u,
    .shellCardItem = 0x147F4u,
    .record = 0x800B3180u,
    .recordBytes = 0xB4u,
    .inProgress = 0x800B31EEu,
    .recordCostume = 0x800B31F2u,
    .fileBuffer = 0x800A29E0u,
    .slotsOffset = 0x200u,
    .slotCount = 8u,
    .tailBytes = 0x1E0u,
    .gameTail = 0x800B2DA4u,
    .tailCopyOffset = 3u,
    .tailCopyBytes = 0x15Eu,
    .resumeRow = 0x8007A6CCu,
    .stringCopyN = 0x80069E28u,
    .levels = levelWarpLayout,
};

// Spider-Man 1's view and cull routines at Enter Electro's addresses: the same instructions but
// for their globals, View_publish's object draws (skipped while [0x800C2618] is set) and the seals'
// early return.
constexpr render::ScreenLayout screenLayout{
    .viewPublish = 0x800822F4u,
    .viewWords = 0x12D8u,
    .fieldCounter = 0x800C243Cu,
    .drawBuffer = 0x800C2484u,
    .packetCursor = 0x800C248Cu,
    .cameraHeight = 0x800C2040u,
    .planes = 0x800B83D8u,
    .setDrawArea = 0x8008EB9Cu,
    .squareRoot = 0x8008DADCu,
    .setGeomScreen = 0x80096CD4u,
    .setGeomOffset = 0x80096CE4u,
    .transposeRotation = 0x8008DBA0u,
    .objectDraws =
        {{{.function = 0x8008721Cu, .list = 0x800C26F8u, .returnPc = 0x8008282Cu},
          {.function = 0x8008721Cu, .list = 0x800C26FCu, .returnPc = 0x8008283Cu},
          {.function = 0x8008721Cu, .list = 0x800C2428u, .returnPc = 0x8008284Cu, .byte = true},
          {.function = 0x8008721Cu, .list = 0x800C236Cu, .returnPc = 0x8008285Cu, .byte = true},
          {.function = 0x80086DA4u, .list = 0x800C2428u, .returnPc = 0x8008286Cu, .byte = true}}},
    .objectDrawSkip = 0x800C2618u,
    .screenWindow = 0x800C2A78u,
    .projectPlain = 0x80087C68u,
    .projectPacked12 = 0x80087DD8u,
    .projectPacked16 = 0x8008800Cu,
    .projectUntranslated = 0x800884D0u,
    .clipOutcodes = 0x800888ECu,
    .projectFlaggedOffset = 0x8008B8F0u,
    .projectFlagged12 = 0x80088214u,
    .projectFlagged16 = 0x80088344u,
    .projectedVertices = 0x800C2A50u,
    .viewVertices = 0x800C2A54u,
    .reuseCursor = 0x800C2AA0u,
    .nearFlagPointer = 0x800C2A4Cu,
    .writeFlaggedFaces = 0x8008BA0Cu,
    .orderingTable = 0x800C2AA4u,
    .colourTable = 0x800C2A74u,
    .packetEnd = 0x800C2034u,
    .markFaces = 0x800C2A1Cu,
    .faceMarks = 0x800C2A98u,
    .writeFaces = 0x80088B18u,
    .clipFaces = 0x80084508u,
    .writeClipped = 0x80085974u,
    .clipList = 0x800C2AD4u,
    .clipFace = 0x800C2AD8u,
    .clipSource = 0x800C2AE8u,
    .clipBuffer = 0x800B8508u,
    .fogColour = 0x800C2A28u,
    .fillFirstHalf = 0x80089AE0u,
    .fillSecondHalf = 0x80089B28u,
    .sealTriangleGrid = 0x80089BBCu,
    .sealQuadGrid = 0x80089C1Cu,
    .sealSkip = 0x1F800084u,
    .irisDraw = 0x8006B888u,
    .irisRadius = 0xD08u,
    .storeImage = 0x8008E354u,
    .loadImage = 0x8008E2F4u,
    .exitTintRead = 0x8006B154u,
    .exitTintWrite = 0x8006B260u,
    .hudDraw = 0x80072B88u,
    .hudTimer = 0x80071364u,
    .hudCompass = 0x800721E4u,
    .pauseBacking = 0x8007590Cu,
    .pauseMenu = 0x8001935Cu,
    .barDraw = 0x800788BCu,
    .moveImage = 0x8008E3B4u,
};

} // namespace

const LoadCover loadCover({.hold = 0x800C2430u,
                           .capture = {0x8006B058u, 0x8006B2D4u},
                           .spins = kCoverSpins,
                           .setting = &cvLoadRemoval});

Runtime::Runtime()
    : spider::Runtime(
          psx::hle::StockVSync({.entry = vsyncAddress, .queryCounter = libetcVblankCountAddress}),
          padBuffers,
          buttonSetup,
          optionsMenuLayout,
          soundLayout,
          guestDmaCallbackTable) {}

void Runtime::startProgram(Core &core) {
  rewordSaves(core, textTable);
}

void Runtime::registerOverrides(Game &game) {
  spider::Runtime::registerOverrides(game);
  OverlayLoader::install(game.core);
  render::ScreenWidening::install<screenLayout>(game.core);
  replay::DrawReplay::registerOverrides(game.core);
  StageAutosave::registerOverrides<stageAutosave>(game.core);
  WebZip::install(game.core, webZipLayout);
  StickCamera::install(game.core, stickCameraLayout);
  WebMoves::install<webMovesLayout>(game.core);
  OptionsMenu::install<optionsMenuLayout>(game.core);
  SoundSettings::install<soundLayout>(game.core);
  game.frameDriverAs<FrameDriver>().installOverrides();
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  (void)game;
  return std::make_unique<Session>();
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &session(core).drawReplay().frame();
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return kSettings;
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game);
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &spiderman2_menu::skin;
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &core) const {
  return session(core).promptIcons.fonts(core, promptIconsLayout);
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &session(core).promptIcons;
}

bool Runtime::quickSaveReady(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().inPlay(core);
}

void Runtime::reportRun(Core &core) const {
  const FrameDriver &driver = core.game->frameDriverAs<FrameDriver>();
  lucent::info("frame",
               "Spider-Man 2 run: {} presented turn(s), {} waited turn(s), {} field(s)",
               driver.presentedFrames(),
               driver.waitedFields(),
               driver.fields());
  session(core).drawReplay().report();
}

} // namespace spider::enterelectro
