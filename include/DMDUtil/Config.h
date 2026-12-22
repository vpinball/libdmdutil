#pragma once

#ifdef _MSC_VER
#define DMDUTILAPI __declspec(dllexport)
#define DMDUTILCALLBACK __stdcall
#else
#define DMDUTILAPI __attribute__((visibility("default")))
#define DMDUTILCALLBACK
#endif

#include <cstdarg>
#include <cstdint>
#include <string>

typedef enum
{
  DMDUtil_LogLevel_DEBUG = 0,
  DMDUtil_LogLevel_INFO = 1,
  DMDUtil_LogLevel_ERROR = 2
} DMDUtil_LogLevel;

typedef void(DMDUTILCALLBACK* DMDUtil_LogCallback)(DMDUtil_LogLevel logLevel, const char* format, va_list args);

typedef void(DMDUTILCALLBACK* DMDUtil_PUPTriggerCallback)(uint16_t id, void* userData);

struct DMDUtil_PUPTriggerCallbackContext
{
  DMDUtil_PUPTriggerCallback callback;
  void* pUserData;
};

namespace DMDUtil
{

class DMDUTILAPI Config
{
 public:
  static Config* GetInstance();
  static void SetInstance(Config* pInstance);
  virtual void parseConfigFile(const char* path);
  bool IsAltColor() const { return m_altColor; }
  void SetAltColor(bool altColor) { m_altColor = altColor; }
  void SetAltColorPath(const char* path) { m_altColorPath = path; }
  const char* GetAltColorPath() const { return m_altColorPath.c_str(); }
  bool IsPUPCapture() const { return m_pupCapture; }
  void SetPUPCapture(bool pupCapture) { m_pupCapture = pupCapture; }
  bool IsSerumPUPTriggers() const { return m_serumPupTriggers; }
  void SetSerumPUPTriggers(bool serumPupTriggers) { m_serumPupTriggers = serumPupTriggers; }
  void SetVniKey(const char* key) { m_vniKey = key ? key : ""; }
  const char* GetVniKey() const { return m_vniKey.c_str(); }
  void SetPUPVideosPath(const char* path) { m_pupVideosPath = path; }
  const char* GetPUPVideosPath() const { return m_pupVideosPath.c_str(); }
  bool IsPUPExactColorMatch() const { return m_pupExactColorMatch; }
  void SetPUPExactColorMatch(bool exactColorMatch) { m_pupExactColorMatch = exactColorMatch; }
  void SetIgnoreUnknownFramesTimeout(int framesTimeout) { m_framesTimeout = framesTimeout; }
  void SetMaximumUnknownFramesToSkip(int framesToSkip) { m_framesToSkip = framesToSkip; }
  int GetIgnoreUnknownFramesTimeout() { return m_framesTimeout; }
  int GetMaximumUnknownFramesToSkip() { return m_framesToSkip; }
  bool IsShowNotColorizedFrames() const { return m_showNotColorizedFrames; }
  void SetShowNotColorizedFrames(bool showNotColorizedFrames) { m_showNotColorizedFrames = showNotColorizedFrames; }
  bool IsExcludeColorizedFramesForZeDMD() const { return m_excludeColorizedFramesForZeDMD; }
  void SetExcludeColorizedFramesForZeDMD(bool excludeColorizedFramesForZeDMD)
  {
    m_excludeColorizedFramesForZeDMD = excludeColorizedFramesForZeDMD;
  }
  bool IsExcludeColorizedFramesForRGB24DMD() const { return m_excludeColorizedFramesForRGB24DMD; }
  void SetExcludeColorizedFramesForRGB24DMD(bool excludeColorizedFramesForRGB24DMD)
  {
    m_excludeColorizedFramesForRGB24DMD = excludeColorizedFramesForRGB24DMD;
  }
  bool IsExcludeColorizedFramesForPIN2DMD() const { return m_excludeColorizedFramesForPIN2DMD; }
  void SetExcludeColorizedFramesForPIN2DMD(bool excludeColorizedFramesForPIN2DMD)
  {
    m_excludeColorizedFramesForPIN2DMD = excludeColorizedFramesForPIN2DMD;
  }
  bool IsExcludeColorizedFramesForPixelcade() const { return m_excludeColorizedFramesForPixelcade; }
  void SetExcludeColorizedFramesForPixelcade(bool excludeColorizedFramesForPixelcade)
  {
    m_excludeColorizedFramesForPixelcade = excludeColorizedFramesForPixelcade;
  }
  bool IsExcludeColorizedFramesForPinDMD2() const { return m_excludeColorizedFramesForPinDMD2; }
  void SetExcludeColorizedFramesForPinDMD2(bool excludeColorizedFramesForPinDMD2)
  {
    m_excludeColorizedFramesForPinDMD2 = excludeColorizedFramesForPinDMD2;
  }
  bool IsExcludeColorizedFramesForPinDMD3() const { return m_excludeColorizedFramesForPinDMD3; }
  void SetExcludeColorizedFramesForPinDMD3(bool excludeColorizedFramesForPinDMD3)
  {
    m_excludeColorizedFramesForPinDMD3 = excludeColorizedFramesForPinDMD3;
  }
  bool IsExcludeColorizedFramesForDMDExtStream() const { return m_excludeColorizedFramesForDMDExtStream; }
  void SetExcludeColorizedFramesForDMDExtStream(bool excludeColorizedFramesForDMDExtStream)
  {
    m_excludeColorizedFramesForDMDExtStream = excludeColorizedFramesForDMDExtStream;
  }
  bool IsDumpNotColorizedFrames() const { return m_dumpNotColorizedFrames; }
  void SetDumpNotColorizedFrames(bool dumpNotColorizedFrames) { m_dumpNotColorizedFrames = dumpNotColorizedFrames; }
  bool IsDumpFrames() const { return m_dumpFrames; }
  void SetDumpFrames(bool dumpFrames) { m_dumpFrames = dumpFrames; }
  void SetDumpPath(const char* path) { m_dumpPath = path; }
  const char* GetDumpPath() const { return m_dumpPath.c_str(); }
  bool IsDumpZip() const { return m_dumpZip; }
  void SetDumpZip(bool dumpZip) { m_dumpZip = dumpZip; }
  bool IsFilterTransitionalFrames() const { return m_filterTransitionalFrames; }
  void SetFilterTransitionalFrames(bool filterTransitionalFrames)
  {
    m_filterTransitionalFrames = filterTransitionalFrames;
  }
  int GetRoundedCorners() const { return m_roundedCorners; }
  void SetRoundedCorners(int roundedCorners) { m_roundedCorners = roundedCorners; }
  bool IsZeDMD() const { return m_zedmd; }
  void SetZeDMD(bool zedmd) { m_zedmd = zedmd; }
  const char* GetZeDMDDevice() const { return m_zedmdDevice.c_str(); }
  void SetZeDMDDevice(const char* port) { m_zedmdDevice = port; }
  bool IsZeDMDDebug() const { return m_zedmdDebug; }
  void SetZeDMDDebug(bool debug) { m_zedmdDebug = debug; }
  int GetZeDMDBrightness() const { return m_zedmdBrightness; }
  void SetZeDMDBrightness(int brightness) { m_zedmdBrightness = brightness; }
  bool IsZeDMDWiFiEnabled() const { return m_zedmdWiFiEnabled; }
  void SetZeDMDWiFiEnabled(bool WiFiEnabled) { m_zedmdWiFiEnabled = WiFiEnabled; }
  const char* GetZeDMDWiFiAddr() const { return m_zedmdWiFiAddr.c_str(); }
  void SetZeDMDWiFiAddr(const char* ipaddr) { m_zedmdWiFiAddr = ipaddr; }
  bool IsZeDMDSpiEnabled() const { return m_zedmdSpiEnabled; }
  void SetZeDMDSpiEnabled(bool SpiEnabled) { m_zedmdSpiEnabled = SpiEnabled; }
  int GetZeDMDSpiSpeed() const { return m_zedmdSpiSpeed; }
  void SetZeDMDSpiSpeed(int speed) { m_zedmdSpiSpeed = speed; }
  int GetZeDMDSpiFramePause() const { return m_zedmdSpiFramePause; }
  void SetZeDMDSpiFramePause(int framePause) { m_zedmdSpiFramePause = framePause; }
  bool IsZeDMDSpiInterleavedLines() const { return m_zedmdSpiInterleavedLines; }
  void SetZeDMDSpiInterleavedLines(bool interleaved) { m_zedmdSpiInterleavedLines = interleaved; }
  int GetZeDMDWidth() const { return m_zedmdWidth; }
  void SetZeDMDWidth(int width) { m_zedmdWidth = width; }
  int GetZeDMDHeight() const { return m_zedmdHeight; }
  void SetZeDMDHeight(int height) { m_zedmdHeight = height; }
  bool IsPixelcade() const { return m_pixelcade; }
  void SetPixelcade(bool pixelcade) { m_pixelcade = pixelcade; }
  void SetPixelcadeDevice(const char* port) { m_pixelcadeDevice = port; }
  const char* GetPixelcadeDevice() const { return m_pixelcadeDevice.c_str(); }
  bool IsPIN2DMD() const { return m_PIN2DMD; }
  void SetPIN2DMD(bool PIN2DMD) { m_PIN2DMD = PIN2DMD; }
  bool IsPinDMD2() const { return m_pinDMD2; }
  void SetPinDMD2(bool pinDMD2) { m_pinDMD2 = pinDMD2; }
  bool IsPinDMD3() const { return m_pinDMD3; }
  void SetPinDMD3(bool pinDMD3) { m_pinDMD3 = pinDMD3; }
  void SetPinDMD3Device(const char* port) { m_pinDMD3Device = port; }
  const char* GetPinDMD3Device() const { return m_pinDMD3Device.c_str(); }
  bool IsDMDExtStream() const { return m_dmdExtStream; }
  void SetDMDExtStream(bool dmdExtStream) { m_dmdExtStream = dmdExtStream; }
  void SetDMDExtStreamUrl(const char* url) { m_dmdExtStreamUrl = url; }
  const char* GetDMDExtStreamUrl() const { return m_dmdExtStreamUrl.c_str(); }
  bool IsDMDExtStreamRetry() const { return m_dmdExtStreamRetry; }
  void SetDMDExtStreamRetry(bool retry) { m_dmdExtStreamRetry = retry; }
  int GetDMDExtStreamRetryInterval() const { return m_dmdExtStreamRetryInterval; }
  void SetDMDExtStreamRetryInterval(int seconds) { m_dmdExtStreamRetryInterval = seconds; }
  void SetDMDServer(bool dmdServer)
  {
    m_dmdServer = dmdServer;
    // backward compatibility, use SetLocalDisplaysActive() afterwards to use both.
    m_localDisplaysActive = !dmdServer;
  }
  bool IsDmdServer() { return m_dmdServer; }
  void SetDMDServerAddr(const char* addr) { m_dmdServerAddr = addr; }
  const char* GetDMDServerAddr() const { return m_dmdServerAddr.c_str(); }
  void SetDMDServerPort(int port) { m_dmdServerPort = port; }
  int GetDMDServerPort() const { return m_dmdServerPort; }
  void SetLocalDisplaysActive(bool localDisplaysActive) { m_localDisplaysActive = localDisplaysActive; }
  bool IsLocalDisplaysActive() { return m_localDisplaysActive; }
  DMDUtil_LogLevel GetLogLevel() const { return m_logLevel; }
  void SetLogLevel(DMDUtil_LogLevel logLevel) { m_logLevel = logLevel; }
  DMDUtil_LogCallback GetLogCallback() const { return m_logCallback; }
  void SetLogCallback(DMDUtil_LogCallback callback) { m_logCallback = callback; }
  DMDUtil_PUPTriggerCallbackContext GetPUPTriggerCallbackContext() const { return m_pupTriggerCallbackContext; }
  void SetPUPTriggerCallback(DMDUtil_PUPTriggerCallback callback, void* pUserData)
  {
    m_pupTriggerCallbackContext.callback = callback;
    m_pupTriggerCallbackContext.pUserData = pUserData;
  }

 protected:
  Config();
  virtual ~Config() {}

 private:
  static Config* m_pInstance;
  bool m_altColor;
  std::string m_altColorPath;
  bool m_pupCapture;
  bool m_serumPupTriggers;
  std::string m_vniKey;
  std::string m_pupVideosPath;
  bool m_pupExactColorMatch;
  int m_framesTimeout;
  int m_framesToSkip;
  bool m_showNotColorizedFrames;
  bool m_excludeColorizedFramesForZeDMD;
  bool m_excludeColorizedFramesForRGB24DMD;
  bool m_excludeColorizedFramesForPIN2DMD;
  bool m_excludeColorizedFramesForPixelcade;
  bool m_excludeColorizedFramesForPinDMD2;
  bool m_excludeColorizedFramesForPinDMD3;
  bool m_excludeColorizedFramesForDMDExtStream;
  bool m_dumpNotColorizedFrames;
  bool m_dumpFrames;
  std::string m_dumpPath;
  bool m_dumpZip;
  bool m_filterTransitionalFrames;
  int m_roundedCorners;
  bool m_zedmd;
  std::string m_zedmdDevice;
  bool m_zedmdDebug;
  int m_zedmdBrightness;
  bool m_zedmdWiFiEnabled;
  std::string m_zedmdWiFiAddr;
  bool m_zedmdSpiEnabled;
  int m_zedmdSpiSpeed;
  int m_zedmdSpiFramePause;
  bool m_zedmdSpiInterleavedLines;
  int m_zedmdWidth;
  int m_zedmdHeight;
  bool m_dmdServer;
  bool m_localDisplaysActive;
  std::string m_dmdServerAddr;
  int m_dmdServerPort;
  bool m_pixelcade;
  std::string m_pixelcadeDevice;
  bool m_PIN2DMD;
  bool m_pinDMD2;
  bool m_pinDMD3;
  std::string m_pinDMD3Device;
  bool m_dmdExtStream;
  std::string m_dmdExtStreamUrl;
  bool m_dmdExtStreamRetry;
  int m_dmdExtStreamRetryInterval;
  DMDUtil_LogLevel m_logLevel;
  DMDUtil_LogCallback m_logCallback;
  DMDUtil_PUPTriggerCallbackContext m_pupTriggerCallbackContext;
};

}  // namespace DMDUtil
