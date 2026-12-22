/*
 * Portions of this code was derived from DMDExt
 *
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/PinDmd2/PinDmd2.cs
 */

#include "PinDMD2.h"

#include <libusb-1.0/libusb.h>

#include <cstring>

#include "DMDUtil/Logger.h"

namespace DMDUtil
{

PinDMD2::PinDMD2(libusb_context* pContext, libusb_device_handle* pHandle)
{
  m_pContext = pContext;
  m_pHandle = pHandle;
  m_resend = true;
  m_errors = 0;

  memset(m_frameBuffer, 0, sizeof(m_frameBuffer));
  m_frameBuffer[0] = 0x81;
  m_frameBuffer[1] = 0xc3;
  m_frameBuffer[2] = 0xe7;
  m_frameBuffer[3] = 0x00;
  memcpy(m_nextFrameBuffer, m_frameBuffer, sizeof(m_frameBuffer));
}

PinDMD2::~PinDMD2()
{
  if (m_pHandle)
  {
    memset(m_frameBuffer + PINDMD2_HEADER_SIZE, 0, sizeof(m_frameBuffer) - PINDMD2_HEADER_SIZE);
    Write(m_frameBuffer, (int)sizeof(m_frameBuffer));
  }

  Close();
}

void PinDMD2::Close()
{
  if (m_pHandle)
  {
    libusb_release_interface(m_pHandle, 0);
    libusb_close(m_pHandle);
    m_pHandle = nullptr;
  }

  if (m_pContext)
  {
    libusb_exit(m_pContext);
    m_pContext = nullptr;
  }
}

PinDMD2* PinDMD2::Connect()
{
  Log(DMDUtil_LogLevel_INFO, "Searching for PinDMD2...");

  libusb_context* pContext = nullptr;
  int result = libusb_init(&pContext);
  if (result != LIBUSB_SUCCESS)
  {
    Log(DMDUtil_LogLevel_INFO, "Unable to initialize libusb: %s", libusb_error_name(result));
    return nullptr;
  }

  libusb_device** ppDevices = nullptr;
  const ssize_t count = libusb_get_device_list(pContext, &ppDevices);
  PinDMD2* pPinDMD2 = nullptr;

  for (ssize_t i = 0; i < count && !pPinDMD2; i++)
  {
    libusb_device_descriptor descriptor;
    if (libusb_get_device_descriptor(ppDevices[i], &descriptor) != LIBUSB_SUCCESS) continue;
    if (descriptor.idVendor != PINDMD2_VENDOR_ID || descriptor.idProduct != PINDMD2_PRODUCT_ID) continue;

    libusb_device_handle* pHandle = nullptr;
    result = libusb_open(ppDevices[i], &pHandle);
    if (result != LIBUSB_SUCCESS)
    {
      Log(DMDUtil_LogLevel_INFO, "PinDMD2 found but unable to open it: %s", libusb_error_name(result));
      continue;
    }

    char product[256] = {0};
    libusb_get_string_descriptor_ascii(pHandle, descriptor.iProduct, (unsigned char*)product, sizeof(product) - 1);

    if (!strstr(product, PINDMD2_PRODUCT))
    {
      libusb_close(pHandle);
      continue;
    }

    int configuration = 0;
    if (libusb_get_configuration(pHandle, &configuration) != LIBUSB_SUCCESS || configuration != 1)
      libusb_set_configuration(pHandle, 1);

    result = libusb_claim_interface(pHandle, 0);
    if (result != LIBUSB_SUCCESS)
    {
      Log(DMDUtil_LogLevel_INFO, "PinDMD2 found but unable to claim its interface: %s", libusb_error_name(result));
      libusb_close(pHandle);
      continue;
    }

    pPinDMD2 = new PinDMD2(pContext, pHandle);

    Log(DMDUtil_LogLevel_INFO, "PinDMD2 found: Product=%s, Size=%dx%d", product, PINDMD2_WIDTH, PINDMD2_HEIGHT);
  }

  if (ppDevices) libusb_free_device_list(ppDevices, 1);

  if (!pPinDMD2)
  {
    Log(DMDUtil_LogLevel_INFO, "Unable to find PinDMD2");
    libusb_exit(pContext);
  }

  return pPinDMD2;
}

bool PinDMD2::Write(uint8_t* pData, int length)
{
  if (!m_pHandle) return false;

  int transferred = 0;
  const int result =
      libusb_bulk_transfer(m_pHandle, PINDMD2_ENDPOINT_OUT, pData, length, &transferred, PINDMD2_TIMEOUT);

  if (result == LIBUSB_SUCCESS && transferred == length)
  {
    if (m_errors > 0)
    {
      Log(DMDUtil_LogLevel_INFO, "Communication to PinDMD2 restored after %d failed transfers", m_errors);
      m_errors = 0;
    }
    return true;
  }

  if (result == LIBUSB_ERROR_NO_DEVICE)
  {
    Log(DMDUtil_LogLevel_INFO, "PinDMD2 disconnected");
    Close();
    return false;
  }

  if (result == LIBUSB_ERROR_PIPE) libusb_clear_halt(m_pHandle, PINDMD2_ENDPOINT_OUT);

  if (m_errors++ == 0)
  {
    Log(DMDUtil_LogLevel_INFO, "Error while transmitting to PinDMD2: %s, sent %d of %d bytes",
        libusb_error_name(result), transferred, length);
  }

  return false;
}

void PinDMD2::UpdateGray4(const uint8_t* pData)
{
  if (!m_pHandle) return;

  uint8_t* const pOutput = m_nextFrameBuffer + PINDMD2_HEADER_SIZE;
  for (int plane = 0; plane < PINDMD2_PLANES; plane++)
  {
    for (int i = 0; i < PINDMD2_PLANE_SIZE; i++)
    {
      uint8_t packed = 0;
      for (int bit = 0; bit < 8; bit++) packed |= (uint8_t)(((pData[i * 8 + bit] >> plane) & 1) << bit);
      pOutput[plane * PINDMD2_PLANE_SIZE + i] = packed;
    }
  }

  if (!m_resend && memcmp(m_nextFrameBuffer, m_frameBuffer, sizeof(m_frameBuffer)) == 0) return;

  memcpy(m_frameBuffer, m_nextFrameBuffer, sizeof(m_frameBuffer));
  m_resend = !Write(m_frameBuffer, (int)sizeof(m_frameBuffer));
}

}  // namespace DMDUtil
