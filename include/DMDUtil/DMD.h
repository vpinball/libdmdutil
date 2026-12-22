#pragma once

#ifdef _MSC_VER
#define DMDUTILAPI __declspec(dllexport)
#define DMDUTILCALLBACK __stdcall
#else
#define DMDUTILAPI __attribute__((visibility("default")))
#define DMDUTILCALLBACK
#endif

#define DMDUTIL_FRAME_BUFFER_SIZE 128  // Must be a divider of 65535! Must not exceed 256!
#define DMDUTIL_MIN_FRAMES_BEHIND 4
#define DMDUTIL_MAX_FRAMES_BEHIND 32
#define DMDUTIL_MAX_NAME_SIZE 16
#define DMDUTIL_MAX_PATH_SIZE 256
#define DMDUTIL_MAX_TRANSITIONAL_FRAME_DURATION 25

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <shared_mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if !(                                                                                                                \
    (defined(__APPLE__) && ((defined(TARGET_OS_IOS) && TARGET_OS_IOS) || (defined(TARGET_OS_TV) && TARGET_OS_TV))) || \
    defined(__ANDROID__))
#define DMDUTIL_HAS_USB_DEVICES 1
#endif

class ZeDMD;

struct _Serum_Frame_Struc;
typedef _Serum_Frame_Struc SerumFrameStruct;
struct Vni_Context;

namespace PUPDMD
{
class DMD;
}

namespace DMDUtil
{

enum class AlphaNumericLayout
{
  NoLayout,
  __2x16Alpha,
  __2x20Alpha,
  __2x7Alpha_2x7Num,
  __2x7Alpha_2x7Num_4x1Num,
  __2x7Num_2x7Num_4x1Num,
  __2x7Num_2x7Num_10x1Num,
  __2x7Num_2x7Num_4x1Num_gen7,
  __2x7Num10_2x7Num10_4x1Num,
  __2x6Num_2x6Num_4x1Num,
  __2x6Num10_2x6Num10_4x1Num,
  __4x7Num10,
  __6x4Num_4x1Num,
  __2x7Num_4x1Num_1x16Alpha,
  __1x16Alpha_1x16Num_1x7Num,
  __1x7Num_1x16Alpha_1x16Num,
  __1x16Alpha_1x16Num_1x7Num_1x4Num
};

class AlphaNumeric;
class Serum;
class PixelcadeDMD;
class PinDMD2;
class PinDMD3;
class PIN2DMD;
class DMDExtStream;
class LevelDMD;
class RGB24DMD;
class ConsoleDMD;
class DMDServerConnector;

class DMDUTILAPI DMD
{
 public:
  DMD();
  ~DMD();

  enum class Mode : int
  {
    Unknown = 0,
    Data = 1,
    RGB24 = 2,  // RGB888
    RGB16 = 3,  // RGB565
    AlphaNumeric = 4,
    SerumV1 = 5,        // Serum v1 indexed color frame plus palette in segData.
    SerumV2_32 = 6,     // Serum v2 RGB565 32p frame only, typically 128x32.
    SerumV2_32_64 = 7,  // Serum v2 RGB565 32p frame when a matching 64p frame is also queued.
    SerumV2_64 = 8,     // Serum v2 RGB565 64p frame only, typically 256x64.
    SerumV2_64_32 = 9,  // Serum v2 RGB565 64p frame when a matching 32p frame is also queued.
    NotColorized = 10,
    Vni = 11,
    SerumCommand = 12,
    LightEffects = 13,  // Internal SPI trailer, never a network image.
  };

  bool IsSerumMode(Mode mode, bool showNotColorized = false)
  {
    return (mode == Mode::SerumV1 || mode == Mode::SerumV2_32 || mode == Mode::SerumV2_32_64 ||
            mode == Mode::SerumV2_64 || mode == Mode::SerumV2_64_32 || mode == Mode::Vni ||
            mode == Mode::SerumCommand || mode == Mode::LightEffects || (showNotColorized && mode == Mode::NotColorized));
  }

  bool IsSerumV2Mode(Mode mode)
  {
    return (mode == Mode::SerumV2_32 || mode == Mode::SerumV2_32_64 || mode == Mode::SerumV2_64 ||
            mode == Mode::SerumV2_64_32);
  }

#pragma pack(push, 1)  // Align to 1-byte boundaries, important for sending over socket.
  struct Update
  {
    Mode mode = Mode::Data;                                    // int
    AlphaNumericLayout layout = AlphaNumericLayout::NoLayout;  // int
    int depth = 2;
    uint8_t data[256 * 64 * 3] = {0};
    uint16_t segData[256 * 64] = {0};  // RGB16 or segment data or SerumV1 palette
    uint16_t segData2[128];
    bool hasData = false;
    bool hasSegData = false;
    bool hasSegData2 = false;
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint16_t width = 128;
    uint16_t height = 32;

    DMDUTILAPI void convertToHostByteOrder();
    DMDUTILAPI Update toNetworkByteOrder() const;
  };

  struct FrameContext
  {
    bool valid = false;
    uint64_t sourceOrdinal = 0;
    uint32_t sourceFrameIndex = 0;
    uint32_t originalFrameIndex = 0;
    uint32_t inputCrc32 = 0;
    uint32_t inputTimestampMs = 0;
    uint32_t inputDurationMs = 0;
  };

  struct SerumCapture
  {
    bool valid = false;
    bool hasOutput = false;
    bool isRotation = false;
    bool hasTimestamp = false;
    uint64_t sourceOrdinal = 0;
    uint32_t sourceFrameIndex = 0;
    uint32_t originalFrameIndex = 0;
    uint32_t inputCrc32 = 0;
    uint32_t inputTimestampMs = 0;
    uint32_t inputDurationMs = 0;
    uint32_t serumResult = 0xffffffff;
    uint32_t serumVersion = 0;
    uint32_t serumFrameId = 0xffffffff;
    uint32_t serumTriggerId = 0xffffffff;
    uint32_t serumRotationTimer = 0;
    uint32_t serumFeatureFlags = 0;
    uint32_t colorizeTimeUs = 0;
    uint32_t averageColorizeTimeUs = 0;
    uint32_t outputTimestampMs = 0;
    Update update;
  };

  struct StreamHeader
  {
    char header[10] = "DMDStream";
    uint8_t version = 1;
    Mode mode = Mode::Data;  // int
    uint16_t width = 0;
    uint16_t height = 0;
    uint8_t buffered = 0;          // 0 => unbuffered, 1 => buffered
    uint8_t disconnectOthers = 0;  // 0 => no, 1 => yes
    uint32_t length = 0;

    DMDUTILAPI void convertToHostByteOrder();
    DMDUTILAPI void convertToNetworkByteOrder();
  };

  struct PathsHeader
  {
    char header[6] = "Paths";
    char name[DMDUTIL_MAX_NAME_SIZE] = {0};
    char altColorPath[DMDUTIL_MAX_PATH_SIZE] = {0};
    char pupVideosPath[DMDUTIL_MAX_PATH_SIZE] = {0};

    void convertToHostByteOrder() {}
    void convertToNetworkByteOrder() {}
  };
#pragma pack(pop)  // Reset to default packing

  void FindDisplays();
  static bool IsFinding();
  bool HasDisplay() const;
  bool HasHDDisplay() const;
  void SetRomName(const char* name);
  void SetAltColorPath(const char* path);
  void SetPUPVideosPath(const char* path);
  void SetPUPTrigger(const char source, const uint16_t id, const uint8_t value = 1);
  // The speaker lights of a PPUCDMD, for a host whose colorizer is not the one in here. Available without Serum, only
  // with ZeDMD-SPI. Collected for the next SPI frame trailer.
  bool SupportsLightEffects() const;
  void SetLightEffect(uint8_t channel, uint8_t mode, uint16_t speed, uint8_t options, const uint32_t colors[3],
                      uint16_t durationMs = 0, bool isDefault = false, uint8_t brightness = 255);
  // Back to the device's own light setting. 0xff: every channel.
  void ResetLightEffect(uint8_t channel = 0xff);
  void DumpDMDTxt();
  void DumpDMDLum();
  void DumpDMDRaw();
  void DumpDMDRgb565();
  void DumpDMDRgb888();
  uint16_t GetUpdateQueuePosition() const;
  bool WaitForDumpers(uint16_t targetPosition, uint32_t timeoutMs);
  LevelDMD* CreateLevelDMD(uint16_t width, uint16_t height, bool sam);
  bool DestroyLevelDMD(LevelDMD* pLevelDMD);
  void AddRGB24DMD(RGB24DMD* pRGB24DMD);
  RGB24DMD* CreateRGB24DMD(uint16_t width, uint16_t height);
  bool DestroyRGB24DMD(RGB24DMD* pRGB24DMD);
  ConsoleDMD* CreateConsoleDMD(bool overwrite, FILE* out = stdout);
  bool DestroyConsoleDMD(ConsoleDMD* pConsoleDMD);
  void UpdateData(const uint8_t* pData, int depth, uint16_t width, uint16_t height, uint8_t r, uint8_t g, uint8_t b,
                  bool buffered = false);
  void UpdateDataWithTimestamp(const uint8_t* pData, int depth, uint16_t width, uint16_t height, uint8_t r, uint8_t g,
                               uint8_t b, uint32_t timestampMs, bool buffered = false);
  void UpdateDataWithMetadataAndTimestamp(const uint8_t* pData, int depth, uint16_t width, uint16_t height, uint8_t r,
                                          uint8_t g, uint8_t b, uint32_t timestampMs, const FrameContext& frameContext,
                                          bool buffered = false);
  void UpdateRGB24Data(const uint8_t* pData, int depth, uint16_t width, uint16_t height, uint8_t r, uint8_t g,
                       uint8_t b, bool buffer = false);
  void UpdateRGB24Data(const uint8_t* pData, uint16_t width, uint16_t height, bool buffered = false);
  void UpdateRGB24DataWithTimestamp(const uint8_t* pData, int depth, uint16_t width, uint16_t height, uint8_t r,
                                    uint8_t g, uint8_t b, uint32_t timestampMs, bool buffered = false);
  void UpdateRGB24DataWithTimestamp(const uint8_t* pData, uint16_t width, uint16_t height, uint32_t timestampMs,
                                    bool buffered = false);
  void UpdateRGB24DataWithMetadataAndTimestamp(const uint8_t* pData, uint16_t width, uint16_t height,
                                               uint32_t timestampMs, const FrameContext& frameContext,
                                               bool buffered = false);
  void UpdateRGB16Data(const uint16_t* pData, uint16_t width, uint16_t height, bool buffered = false);
  void UpdateRGB16DataWithTimestamp(const uint16_t* pData, uint16_t width, uint16_t height, uint32_t timestampMs,
                                    bool buffered = false);
  void UpdateRGB16DataWithMetadataAndTimestamp(const uint16_t* pData, uint16_t width, uint16_t height,
                                               uint32_t timestampMs, const FrameContext& frameContext,
                                               bool buffered = false);
  void UpdateAlphaNumericData(AlphaNumericLayout layout, const uint16_t* pData1, const uint16_t* pData2, uint8_t r,
                              uint8_t g, uint8_t b);
  bool WaitForSerumColorizeCapture(uint64_t sourceOrdinal, SerumCapture& capture, uint32_t timeoutMs);
  void QueueUpdate(const std::shared_ptr<Update> dmdUpdate, bool buffered, bool hasTimestamp = false,
                   uint32_t timestampMs = 0, const FrameContext* frameContext = nullptr);
  bool QueueBuffer();

 private:
  Update* m_pUpdateBufferQueue[DMDUTIL_FRAME_BUFFER_SIZE];
  std::shared_ptr<Update> m_updateBuffered;
  uint32_t m_updateBufferQueueTimestamp[DMDUTIL_FRAME_BUFFER_SIZE] = {0};
  bool m_updateBufferQueueHasTimestamp[DMDUTIL_FRAME_BUFFER_SIZE] = {false};
  FrameContext m_updateBufferQueueFrameContext[DMDUTIL_FRAME_BUFFER_SIZE];
  uint32_t m_serumLastTimestampMs = 0;
  bool m_serumHasTimestamp = false;
  std::mutex m_serumCaptureMutex;
  std::condition_variable m_serumCaptureCv;
  std::map<uint64_t, SerumCapture> m_serumColorizeCaptures;
  uint64_t m_serumColorizeTimeTotalUs = 0;
  uint64_t m_serumColorizeCount = 0;
  std::mutex m_dumpPositionMutex;
  std::condition_variable m_dumpPositionCv;
  std::atomic<uint16_t> m_dumpTxtPosition{0};
  std::atomic<uint16_t> m_dumpLumPosition{0};
  std::atomic<uint16_t> m_dumpRawPosition{0};
  std::atomic<uint16_t> m_dump565Position{0};
  std::atomic<uint16_t> m_dump888Position{0};
  std::atomic<bool> m_dumpTxtActive{false};
  std::atomic<bool> m_dumpLumActive{false};
  std::atomic<bool> m_dumpRawActive{false};
  std::atomic<bool> m_dump565Active{false};
  std::atomic<bool> m_dump888Active{false};

  uint16_t GetNextBufferQueuePosition(uint16_t bufferPosition, const uint16_t updateBufferQueuePosition);
  bool ConnectDMDServer();
  bool GetQueueFrameContext(uint8_t bufferPositionMod, FrameContext& frameContext) const;
  bool UpdatePalette(uint8_t* pPalette, uint8_t depth, uint8_t r, uint8_t g, uint8_t b);
  void QueueFrame(Mode mode, const void* pData, int depth, uint16_t width, uint16_t height, uint8_t r, uint8_t g,
                  uint8_t b, bool buffered, bool hasTimestamp, uint32_t timestampMs, const FrameContext* pFrameContext);
  void AdjustRGB24Depth(const uint8_t* pData, uint8_t* pDstData, int length, const uint8_t* palette, uint8_t depth);
  bool ConvertColorUpdateToRgb24(const Update& update, uint8_t* pPalette, uint8_t* pRgb24);

  enum class DecodedKind
  {
    None,
    Indexed,
    Rgb24
  };
  struct OutputDecoder;
  using OutputHandler = std::function<void(uint8_t slot, uint16_t position, uint16_t skipped)>;
  void OutputLoop(bool everyFrame, uint32_t idleTimeoutMs, const std::function<void()>& onIdle,
                  const OutputHandler& onUpdate);
  bool PrefersSerumFrame(uint16_t targetWidth, Mode mode) const;
  bool ShouldRenderUpdate(Mode mode, bool excludeColorized, bool showNotColorized, uint16_t targetWidth);
  DecodedKind DecodeUpdate(const Update& update, OutputDecoder& decoder);
  std::string GetDumpFolder();
  FILE* OpenDumpFile(const char* name, const char* extension, std::string& outPath);
  void HandleTrigger(uint16_t id);
  // Collect the loaded colorization's changes for the next SPI effect trailer:
  // after a load its defaults (or, without speaker lights, the device's own setting), after a
  // colorize or rotation step the effects libserum started.
  void CollectSerumLightEffects(bool afterLoad);
  uint8_t m_serumLightPacket[192] = {};
  void QueueSerumFrames(Update* dmdUpdate, bool render32 = true, bool render64 = true, bool hasTimestamp = false,
                        uint32_t timestampMs = 0, std::shared_ptr<Update>* primaryOutput = nullptr);
  // Queues the images of one Serum step, followed by the SPI trailer, in one critical section.
  void PublishSerumUpdates(std::vector<std::shared_ptr<Update>>& batch, bool hasTimestamp, uint32_t timestampMs);
  void RecordSerumColorizeCapture(const FrameContext& frameContext, const std::shared_ptr<Update>& primaryOutput,
                                  bool hasTimestamp, uint32_t outputTimestampMs, bool isRotation, uint32_t serumResult,
                                  uint32_t serumVersion, uint32_t serumFrameId, uint32_t serumTriggerId,
                                  uint32_t serumRotationTimer, uint32_t serumFeatureFlags, uint32_t colorizeTimeUs,
                                  uint32_t averageColorizeTimeUs);
  void GenerateRandomSuffix(char* buffer, size_t length);
  bool DumpersReached(uint16_t targetPosition) const;

  void DmdFrameThread();
  void LevelDMDThread();
  void RGB24DMDThread();
  void ConsoleDMDThread();
  void ZeDMDThread();
  void DumpDMDTxtThread(bool lum);
  void DumpDMDRawThread();
  void DumpDMDColorThread(bool rgb888);
  bool GetDumpSuffix(const char* romName, char* outSuffix, size_t outSize);
  bool GetQueueTimestamp(uint8_t bufferPositionMod, uint32_t& timestampMs) const;
  void PupDMDThread();
  void SerumThread();
  void VniThread();

  char m_romName[DMDUTIL_MAX_NAME_SIZE] = {0};
  char m_altColorPath[DMDUTIL_MAX_PATH_SIZE] = {0};
  char m_pupVideosPath[DMDUTIL_MAX_PATH_SIZE] = {0};
  char m_dumpPath[DMDUTIL_MAX_PATH_SIZE] = {0};
  AlphaNumeric* m_pAlphaNumeric;
  SerumFrameStruct* m_pSerum;
  Vni_Context* m_pVni;
  ZeDMD* m_pZeDMD;
  PUPDMD::DMD* m_pPUPDMD;
  std::vector<LevelDMD*> m_levelDMDs;
  std::vector<RGB24DMD*> m_rgb24DMDs;
  std::vector<ConsoleDMD*> m_consoleDMDs;
  DMDServerConnector* m_pDMDServerConnector;
  bool m_dmdServerDisconnectOthers = false;
  struct DMDServerQueueEntry
  {
    std::shared_ptr<Update> update;
    bool buffered;
  };
  std::deque<DMDServerQueueEntry> m_dmdServerQueue;
  std::mutex m_dmdServerQueueMutex;
  std::condition_variable m_dmdServerQueueCv;
  std::thread* m_pDMDServerSenderThread;
  void DMDServerSenderThread();

  std::thread* m_pLevelDMDThread;
  std::thread* m_pRGB24DMDThread;
  std::thread* m_pConsoleDMDThread;
  std::thread* m_pZeDMDThread;
  std::thread* m_pDmdFrameThread;
  std::thread* m_pDumpDMDTxtThread;
  std::thread* m_pDumpDMDLumThread;
  std::thread* m_pDumpDMDRawThread;
  std::thread* m_pDumpDMDRgb565Thread;
  std::thread* m_pDumpDMDRgb888Thread;
  std::thread* m_pPupDMDThread;
  std::thread m_findDisplaysThread;
  std::thread* m_pSerumThread;
  std::thread* m_pVniThread;
  std::shared_mutex m_dmdSharedMutex;
  std::condition_variable_any m_dmdCV;
  std::atomic<bool> m_stopFlag;
  std::atomic<uint16_t> m_updateBufferQueuePosition;
  std::mutex m_dumpSuffixMutex;
  char m_dumpSuffixRom[DMDUTIL_MAX_NAME_SIZE] = {0};
  char m_dumpSuffix[9] = {0};
  bool m_dumpSuffixValid = false;

  bool m_hasUpdateBuffered = false;
  static std::atomic<bool> m_finding;

  void PixelcadeDMDThread();
  PixelcadeDMD* m_pPixelcadeDMD;
  std::thread* m_pPixelcadeDMDThread;
  void PinDMD2Thread();
  PinDMD2* m_pPinDMD2;
  std::thread* m_pPinDMD2Thread;
  void PinDMD3Thread();
  PinDMD3* m_pPinDMD3;
  std::thread* m_pPinDMD3Thread;
  void DMDExtStreamThread();
  DMDExtStream* m_pDMDExtStream;
  std::thread* m_pDMDExtStreamThread;
  void PIN2DMDThread();
  PIN2DMD* m_pPIN2DMD;
  std::thread* m_pPIN2DMDThread;
  std::atomic<bool> m_dmdServerConnectionLost{false};
};

}  // namespace DMDUtil
