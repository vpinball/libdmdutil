/*
 * Portions of this code was derived from DMDExt
 *
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/PinDmd3/PinDmd3.cs
 */

#pragma once

#include <cstdint>
#include <mutex>

#include "libserialport.h"

#define PINDMD3_WIDTH 128
#define PINDMD3_HEIGHT 32
#define PINDMD3_BAUD_RATE 8176000
#define PINDMD3_COMMAND_RGB24 0x02
#define PINDMD3_COMMAND_COLORED_GRAY4 0x32
#define PINDMD3_COLORED_GRAY4_MIN_REVISION 1014
#define PINDMD3_COLORED_GRAY4_SIZE (1 + 16 * 3 + PINDMD3_WIDTH * PINDMD3_HEIGHT / 2 + 1)
#define PINDMD3_COMMAND_READ_TIMEOUT 100
#define PINDMD3_COMMAND_WRITE_TIMEOUT 100
#define PINDMD3_MAX_NO_RESPONSE 20

namespace DMDUtil
{

class PinDMD3
{
 public:
  PinDMD3(struct sp_port* pSerialPort, const char* pFirmware);
  ~PinDMD3();

  static PinDMD3* Connect(const char* pDevice = nullptr);
  void UpdateRGB24(const uint8_t* pData);

  int GetWidth() const { return PINDMD3_WIDTH; }
  int GetHeight() const { return PINDMD3_HEIGHT; }
  const char* GetFirmware() const { return m_firmware; }

  // Encodes an RGB24 frame as a 16 color palette and 4 bitplanes, about 6 times smaller than RGB24. Frames with up to
  // 16 colors are exact, shades of a single tint are reduced to 16 levels. Returns false if the frame needs RGB24.
  static bool EncodeColoredGray4(const uint8_t* pData, uint8_t* pBuffer);

 private:
  static PinDMD3* Open(const char* pDevice, bool checkFirmware);
  static bool IsValidFirmware(const char* pFirmware);
  void Close();
  static int ParseRevision(const char* pFirmware);

  struct sp_port* m_pSerialPort;
  char m_firmware[64];
  uint8_t m_frameBuffer[PINDMD3_WIDTH * PINDMD3_HEIGHT * 3 + 2];
  uint8_t m_coloredGray4Buffer[PINDMD3_COLORED_GRAY4_SIZE];
  bool m_supportsColoredGray4;
  std::mutex m_mutex;
  int m_errors;
};

}  // namespace DMDUtil
