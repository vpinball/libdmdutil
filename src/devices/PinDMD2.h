/*
 * Portions of this code was derived from DMDExt
 *
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/PinDmd2/PinDmd2.cs
 */

#pragma once

#include <cstdint>

struct libusb_context;
struct libusb_device_handle;

#define PINDMD2_VENDOR_ID 0x0314
#define PINDMD2_PRODUCT_ID 0xe457
#define PINDMD2_PRODUCT "pinDMD V2"
#define PINDMD2_ENDPOINT_OUT 0x01
#define PINDMD2_TIMEOUT 2000
#define PINDMD2_WIDTH 128
#define PINDMD2_HEIGHT 32
#define PINDMD2_PLANES 4
#define PINDMD2_PLANE_SIZE (PINDMD2_WIDTH * PINDMD2_HEIGHT / 8)
#define PINDMD2_HEADER_SIZE 4

namespace DMDUtil
{

class PinDMD2
{
 public:
  ~PinDMD2();

  static PinDMD2* Connect();
  void UpdateGray4(const uint8_t* pData);

  uint16_t GetWidth() const { return PINDMD2_WIDTH; }
  uint16_t GetHeight() const { return PINDMD2_HEIGHT; }

 private:
  PinDMD2(libusb_context* pContext, libusb_device_handle* pHandle);

  bool Write(uint8_t* pData, int length);
  void Close();

  libusb_context* m_pContext;
  libusb_device_handle* m_pHandle;
  bool m_resend;
  int m_errors;
  uint8_t m_frameBuffer[PINDMD2_HEADER_SIZE + PINDMD2_PLANES * PINDMD2_PLANE_SIZE];
  uint8_t m_nextFrameBuffer[PINDMD2_HEADER_SIZE + PINDMD2_PLANES * PINDMD2_PLANE_SIZE];
};

}  // namespace DMDUtil
