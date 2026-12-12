/*
 * Portions of this code was derived from DMDExt
 *
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/Pin2Dmd/Pin2DmdBase.cs
 * https://github.com/freezy/dmd-extensions/blob/master/LibDmd/Output/Pin2Dmd/Pin2DmdHd.cs
 */

#include "PIN2DMD.h"

#include <libusb-1.0/libusb.h>

#include <chrono>
#include <cstring>
#include <thread>

#include "DMDUtil/Logger.h"

namespace DMDUtil
{

namespace
{

struct Model
{
  const char* product;
  uint16_t width;
  uint16_t height;
};

const Model models[] = {{"PIN2DMD", 128, 32}, {"PIN2DMD XL", 192, 64}, {"PIN2DMD HD", 256, 64}};

const uint8_t rgbSequences[6][3] = {{0, 2, 1}, {0, 1, 2}, {1, 2, 0}, {1, 0, 2}, {2, 1, 0}, {2, 0, 1}};

const uint8_t gammaTable[256] = {
    0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,
    1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,
    4,  4,  4,  4,  5,  5,  5,  5,  5,  5,  5,  5,  6,  6,  6,  6,  6,  6,  6,  7,  7,  7,  7,  7,  7,  7,  8,  8,  8,
    8,  8,  9,  9,  9,  9,  9,  9,  10, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 13, 13, 14, 14, 14,
    14, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18, 18, 19, 19, 19, 20, 20, 20, 21, 21, 21, 22, 22, 22, 23, 23,
    23, 24, 24, 24, 25, 25, 25, 26, 26, 27, 27, 27, 28, 28, 29, 29, 29, 30, 30, 31, 31, 31, 32, 32, 33, 33, 34, 34, 35,
    35, 35, 36, 36, 37, 37, 38, 38, 39, 39, 40, 40, 41, 41, 42, 42, 43, 43, 44, 44, 45, 45, 46, 47, 47, 48, 48, 49, 49,
    50, 50, 51, 52, 52, 53, 53, 54, 55, 55, 56, 56, 57, 58, 58, 59, 60, 60, 61, 62, 62, 63, 63, 63};

}  // namespace

PIN2DMD::PIN2DMD(libusb_context* pContext, libusb_device_handle* pHandle, uint16_t width, uint16_t height)
{
  m_pContext = pContext;
  m_pHandle = pHandle;
  m_width = width;
  m_height = height;
  m_rgbSequence = 0;
  m_bufferMode = 0;
  m_resend = true;
  m_errors = 0;

  const size_t planesSize = (size_t)width * height / 2 * PIN2DMD_PLANES;
  m_planes.assign(planesSize, 0);
  m_frameBuffer.assign(planesSize + PIN2DMD_HEADER_SIZE, 0);
  m_frameBuffer[0] = 0x81;
  m_frameBuffer[1] = 0xc3;
  m_frameBuffer[2] = 0xe9;
  m_frameBuffer[3] = 0x00;
  m_nextFrameBuffer = m_frameBuffer;
}

PIN2DMD::~PIN2DMD()
{
  if (m_pHandle)
  {
    memset(m_frameBuffer.data() + PIN2DMD_HEADER_SIZE, 0, m_frameBuffer.size() - PIN2DMD_HEADER_SIZE);
    if (Write(m_frameBuffer.data(), (int)m_frameBuffer.size()))
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(PIN2DMD_DELAY));
      SendCommand(PIN2DMD_COMMAND_RESET);
      std::this_thread::sleep_for(std::chrono::milliseconds(PIN2DMD_DELAY));
    }
  }

  Close();
}

void PIN2DMD::Close()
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

PIN2DMD* PIN2DMD::Connect()
{
  Log(DMDUtil_LogLevel_INFO, "Searching for PIN2DMD...");

  libusb_context* pContext = nullptr;
  int result = libusb_init(&pContext);
  if (result != LIBUSB_SUCCESS)
  {
    Log(DMDUtil_LogLevel_INFO, "Unable to initialize libusb: %s", libusb_error_name(result));
    return nullptr;
  }

  libusb_device** ppDevices = nullptr;
  const ssize_t count = libusb_get_device_list(pContext, &ppDevices);
  PIN2DMD* pPIN2DMD = nullptr;

  for (ssize_t i = 0; i < count && !pPIN2DMD; i++)
  {
    libusb_device_descriptor descriptor;
    if (libusb_get_device_descriptor(ppDevices[i], &descriptor) != LIBUSB_SUCCESS) continue;
    if (descriptor.idVendor != PIN2DMD_VENDOR_ID || descriptor.idProduct != PIN2DMD_PRODUCT_ID) continue;

    libusb_device_handle* pHandle = nullptr;
    result = libusb_open(ppDevices[i], &pHandle);
    if (result != LIBUSB_SUCCESS)
    {
      Log(DMDUtil_LogLevel_INFO, "PIN2DMD found but unable to open it: %s", libusb_error_name(result));
      continue;
    }

    char product[256] = {0};
    libusb_get_string_descriptor_ascii(pHandle, descriptor.iProduct, (unsigned char*)product, sizeof(product) - 1);

    const Model* pModel = nullptr;
    for (const Model& model : models)
    {
      if (strcmp(product, model.product) == 0) pModel = &model;
    }

    if (!pModel)
    {
      Log(DMDUtil_LogLevel_INFO, "PIN2DMD found but product \"%s\" is not supported", product);
      libusb_close(pHandle);
      continue;
    }

    int configuration = 0;
    if (libusb_get_configuration(pHandle, &configuration) != LIBUSB_SUCCESS || configuration != 1)
      libusb_set_configuration(pHandle, 1);

    result = libusb_claim_interface(pHandle, 0);
    if (result != LIBUSB_SUCCESS)
    {
      Log(DMDUtil_LogLevel_INFO, "%s found but unable to claim its interface: %s", product, libusb_error_name(result));
      libusb_close(pHandle);
      continue;
    }

    pPIN2DMD = new PIN2DMD(pContext, pHandle, pModel->width, pModel->height);
    pPIN2DMD->ReadConfig();

    Log(DMDUtil_LogLevel_INFO, "%s found: Size=%dx%d, RGB sequence=%d, Buffer mode=%d", product, pModel->width,
        pModel->height, pPIN2DMD->m_rgbSequence, pPIN2DMD->m_bufferMode);
  }

  if (ppDevices) libusb_free_device_list(ppDevices, 1);

  if (!pPIN2DMD)
  {
    Log(DMDUtil_LogLevel_INFO, "Unable to find PIN2DMD");
    libusb_exit(pContext);
  }

  return pPIN2DMD;
}

void PIN2DMD::SendCommand(uint8_t command)
{
  uint8_t buffer[PIN2DMD_COMMAND_SIZE] = {0};
  buffer[0] = 0x81;
  buffer[1] = 0xc3;
  buffer[2] = 0xe7;
  buffer[3] = 0xff;
  buffer[4] = command;
  Write(buffer, sizeof(buffer));
}

void PIN2DMD::ReadConfig()
{
  SendCommand(PIN2DMD_COMMAND_READ_CONFIG);
  if (!m_pHandle) return;

  uint8_t config[PIN2DMD_CONFIG_SIZE] = {0};
  int transferred = 0;
  const int result =
      libusb_bulk_transfer(m_pHandle, PIN2DMD_ENDPOINT_IN, config, sizeof(config), &transferred, PIN2DMD_TIMEOUT);
  if (result != LIBUSB_SUCCESS || transferred <= PIN2DMD_CONFIG_RGB_SEQUENCE)
  {
    Log(DMDUtil_LogLevel_INFO, "Unable to read PIN2DMD config, using defaults: %s", libusb_error_name(result));
    return;
  }

  m_bufferMode = config[PIN2DMD_CONFIG_BUFFER_MODE];
  m_rgbSequence = config[PIN2DMD_CONFIG_RGB_SEQUENCE];
}

bool PIN2DMD::Write(uint8_t* pData, int length)
{
  if (!m_pHandle) return false;

  int transferred = 0;
  const int result =
      libusb_bulk_transfer(m_pHandle, PIN2DMD_ENDPOINT_OUT, pData, length, &transferred, PIN2DMD_TIMEOUT);

  if (result == LIBUSB_SUCCESS && transferred == length)
  {
    if (m_errors > 0)
    {
      Log(DMDUtil_LogLevel_INFO, "Communication to PIN2DMD restored after %d failed transfers", m_errors);
      m_errors = 0;
    }
    return true;
  }

  if (result == LIBUSB_ERROR_NO_DEVICE)
  {
    Log(DMDUtil_LogLevel_INFO, "PIN2DMD disconnected");
    Close();
    return false;
  }

  if (result == LIBUSB_ERROR_PIPE) libusb_clear_halt(m_pHandle, PIN2DMD_ENDPOINT_OUT);

  if (m_errors++ == 0)
  {
    Log(DMDUtil_LogLevel_INFO, "Error while transmitting to PIN2DMD: %s, sent %d of %d bytes",
        libusb_error_name(result), transferred, length);
  }

  return false;
}

void PIN2DMD::CreatePlanes(const uint8_t* pData, uint8_t* pPlanes) const
{
  const int elements = m_width * m_height / 2;
  const uint8_t* const pSequence = rgbSequences[(m_rgbSequence & 0x0f) <= 5 ? (m_rgbSequence & 0x0f) : 0];
  const uint8_t r = pSequence[0];
  const uint8_t g = pSequence[1];
  const uint8_t b = pSequence[2];

  for (int i = 0; i < elements; i++)
  {
    const uint8_t* const pUpper = pData + i * 3;
    const uint8_t* const pLower = pUpper + elements * 3;

    uint8_t pixelR = gammaTable[pUpper[r]];
    uint8_t pixelG = gammaTable[pUpper[g]];
    uint8_t pixelB = gammaTable[pUpper[b]];
    uint8_t pixelRL = gammaTable[pLower[r]];
    uint8_t pixelGL = gammaTable[pLower[g]];
    uint8_t pixelBL = gammaTable[pLower[b]];

    uint8_t* pTarget = pPlanes + i;
    for (int plane = 0; plane < PIN2DMD_PLANES; plane++)
    {
      *pTarget = (uint8_t)(((pixelGL & 1) << 5) | ((pixelBL & 1) << 4) | ((pixelRL & 1) << 3) | ((pixelG & 1) << 2) |
                           ((pixelB & 1) << 1) | (pixelR & 1));
      pixelR >>= 1;
      pixelG >>= 1;
      pixelB >>= 1;
      pixelRL >>= 1;
      pixelGL >>= 1;
      pixelBL >>= 1;
      pTarget += elements;
    }
  }
}

void PIN2DMD::CreateHDPlanes(const uint8_t* pPlanes, uint8_t* pOutput) const
{
  const int elements = m_width * m_height / 2;
  const int halfWidth = m_width / 2;
  int output = 0;

  if (m_bufferMode == 0)
  {
    const int length = elements * PIN2DMD_PLANES;
    int source = 0;
    while (output < length)
    {
      pOutput[output++] = pPlanes[source + halfWidth];
      pOutput[output++] = (uint8_t)(pPlanes[source] << 1);
      source++;
      if (output % m_width == 0) source += halfWidth;
    }
    return;
  }

  for (int row = 0; row < m_height / 2; row++)
  {
    for (int channel = 0; channel < 16; channel++)
    {
      for (int driver = 0; driver < halfWidth / 16; driver++)
      {
        for (int plane = PIN2DMD_PLANES - 1; plane >= 0; plane--)
        {
          const int source = driver * 16 + channel + row * m_width + elements * plane;
          pOutput[output++] = pPlanes[source + halfWidth];
          pOutput[output++] = (uint8_t)(pPlanes[source] << 1);
        }
      }
    }
  }
}

void PIN2DMD::UpdateRGB24(const uint8_t* pData)
{
  if (!m_pHandle) return;

  uint8_t* const pOutput = m_nextFrameBuffer.data() + PIN2DMD_HEADER_SIZE;
  if (m_width == 256)
  {
    CreatePlanes(pData, m_planes.data());
    CreateHDPlanes(m_planes.data(), pOutput);
  }
  else
  {
    CreatePlanes(pData, pOutput);
  }

  if (!m_resend && m_nextFrameBuffer == m_frameBuffer) return;

  m_frameBuffer.swap(m_nextFrameBuffer);
  m_resend = !Write(m_frameBuffer.data(), (int)m_frameBuffer.size());
}

}  // namespace DMDUtil
