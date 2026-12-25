#pragma once

#include <array>
#include <cstdint>

class Core;

namespace spider::render {

// One draw View_publish ends with: `function` called with the word or byte at `list`, returning to
// `returnPc` after its jal. The colour cycle catches up every field since its last run, so after a
// screen that skipped it (the title idling) one call can outlast a field.
struct ObjectDraw {
  std::uint32_t function = 0;
  std::uint32_t list = 0;
  std::uint32_t returnPc = 0;
  bool byte = false;
};

// The draw buffer's ordering table pointer, and where in that table DrawOTag starts.
constexpr std::uint32_t drawBufferOrderingTable = 0x70u;
constexpr std::uint32_t orderingTableHead = 0x3FFCu;

// Where a title keeps the hand-written view and cull code both Spider-Man engines share. The
// routines are the same instructions at other addresses; RE: spider-man-decomp docs/notes.
struct ScreenLayout {
  // View_publish(camera, window, ot) and what it reads, writes and calls.
  std::uint32_t viewPublish = 0;
  // gp offset of View_publish's word block, its field-change count first.
  std::uint32_t viewWords = 0;
  std::uint32_t fieldCounter = 0;
  std::uint32_t drawBuffer = 0;
  std::uint32_t packetCursor = 0;
  std::uint32_t cameraHeight = 0;
  // Ten planes of (nx, ny, nz, d) halfwords; the first six rotated into the camera at +0x50.
  std::uint32_t planes = 0;
  std::uint32_t setDrawArea = 0;
  std::uint32_t squareRoot = 0;
  std::uint32_t setGeomScreen = 0;
  std::uint32_t setGeomOffset = 0;
  std::uint32_t transposeRotation = 0;
  std::array<ObjectDraw, 5> objectDraws{};
  // A word that, when set, skips the object draws; 0 where the title has none.
  std::uint32_t objectDrawSkip = 0;

  // The pointer to the screen window View_publish takes: u16 right, bottom, left, top, near, far,
  // lens divisor, H, OFX, OFY.
  std::uint32_t screenWindow = 0;

  // The vertex passes that project a list and outcode it against the window.
  std::uint32_t projectPlain = 0;
  std::uint32_t projectPacked12 = 0;
  std::uint32_t projectPacked16 = 0;
  std::uint32_t projectUntranslated = 0;
  std::uint32_t clipOutcodes = 0;
  std::uint32_t projectFlaggedOffset = 0;
  std::uint32_t projectFlagged12 = 0;
  std::uint32_t projectFlagged16 = 0;
  // Pointers to where the passes write (SXY, outcode << 16 | z) and (IR1, IR2) per vertex.
  std::uint32_t projectedVertices = 0;
  std::uint32_t viewVertices = 0;
  // The reuse cache's cursor, growing down.
  std::uint32_t reuseCursor = 0;
  // Clip_outcodes ORs "a vertex nearer than 0x8B" into the word this points at.
  std::uint32_t nearFlagPointer = 0;

  // The flagged face writer and its packet state.
  std::uint32_t writeFlaggedFaces = 0;
  std::uint32_t orderingTable = 0;
  std::uint32_t colourTable = 0;
  std::uint32_t packetEnd = 0;
  // While [markFaces] is set, each drawn face sets its bit in the 64-bit mask at faceMarks.
  std::uint32_t markFaces = 0;
  std::uint32_t faceMarks = 0;

  // The plain face writer, and the cut of a list's near faces at the picture's edges: its entry,
  // the writer of a cut polygon it calls, and the words and buffer it leaves for that one.
  std::uint32_t writeFaces = 0;
  std::uint32_t clipFaces = 0;
  std::uint32_t writeClipped = 0;
  std::uint32_t clipList = 0;
  std::uint32_t clipFace = 0;
  std::uint32_t clipSource = 0;
  std::uint32_t clipBuffer = 0;
  // The fog colour, three halfwords.
  std::uint32_t fogColour = 0;

  // The subdivision writers' grid fills, a triangle or a quad's first half and its second half, and
  // their grid seals.
  std::uint32_t fillFirstHalf = 0;
  std::uint32_t fillSecondHalf = 0;
  std::uint32_t sealTriangleGrid = 0;
  std::uint32_t sealQuadGrid = 0;
  // A scratchpad word whose bit 0x40 makes a seal return before stepping the edges; 0 where the
  // title has none.
  std::uint32_t sealSkip = 0;

  // The level-transition iris and the gp offset of its radius word.
  std::uint32_t irisDraw = 0;
  std::uint32_t irisRadius = 0;

  // libgpu StoreImage and LoadImage, and the return addresses of the exit tint's row read and
  // write.
  std::uint32_t storeImage = 0;
  std::uint32_t loadImage = 0;
  std::uint32_t exitTintRead = 0;
  std::uint32_t exitTintWrite = 0;

  // Hud_draw, and the level timer and compass it calls.
  std::uint32_t hudDraw = 0;
  std::uint32_t hudTimer = 0;
  std::uint32_t hudCompass = 0;
  // The pause screen's grey pass with its backing, and its menu.
  std::uint32_t pauseBacking = 0;
  std::uint32_t pauseMenu = 0;
  // Bar_draw, the streak behind a button line.
  std::uint32_t barDraw = 0;
  // libgpu MoveImage.
  std::uint32_t moveImage = 0;
};

using LayoutHandler = void (*)(Core &, const ScreenLayout &);

// A native override handler bound to one title's layout.
template <const ScreenLayout &layout, LayoutHandler handler> void bound(Core *core) {
  handler(*core, layout);
}

} // namespace spider::render
