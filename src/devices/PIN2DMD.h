/*
 * Portions of this code was derived from DMDExt
 *
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/Pin2Dmd/Pin2DmdBase.cs
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/Pin2Dmd/Pin2DmdHd.cs
 */

#pragma once

#include <cstdint>
#include <vector>

struct libusb_context;
struct libusb_device_handle;

#define PIN2DMD_VENDOR_ID 0x0314
#define PIN2DMD_PRODUCT_ID 0xe457
#define PIN2DMD_ENDPOINT_IN 0x81
#define PIN2DMD_ENDPOINT_OUT 0x01
#define PIN2DMD_TIMEOUT 2000
#define PIN2DMD_DELAY 25
#define PIN2DMD_HEADER_SIZE 4
#define PIN2DMD_COMMAND_SIZE 2052
#define PIN2DMD_COMMAND_RESET 0x07
#define PIN2DMD_COMMAND_READ_CONFIG 0x10
#define PIN2DMD_CONFIG_SIZE 64
#define PIN2DMD_CONFIG_BUFFER_MODE 26
#define PIN2DMD_CONFIG_RGB_SEQUENCE 30
#define PIN2DMD_PLANES 6

namespace DMDUtil
{

class PIN2DMD
{
 public:
  ~PIN2DMD();

  static PIN2DMD* Connect();
  void UpdateRGB24(const uint8_t* pData);

  uint16_t GetWidth() const { return m_width; }
  uint16_t GetHeight() const { return m_height; }

 private:
  PIN2DMD(libusb_context* pContext, libusb_device_handle* pHandle, uint16_t width, uint16_t height);

  void ReadConfig();
  void SendCommand(uint8_t command);
  bool Write(uint8_t* pData, int length);
  void CreatePlanes(const uint8_t* pData, uint8_t* pPlanes) const;
  void CreateHDPlanes(const uint8_t* pPlanes, uint8_t* pOutput) const;
  void Close();

  libusb_context* m_pContext;
  libusb_device_handle* m_pHandle;
  uint16_t m_width;
  uint16_t m_height;
  uint8_t m_rgbSequence;
  uint8_t m_bufferMode;
  bool m_resend;
  int m_errors;
  std::vector<uint8_t> m_frameBuffer;
  std::vector<uint8_t> m_nextFrameBuffer;
  std::vector<uint8_t> m_planes;
};

}  // namespace DMDUtil
