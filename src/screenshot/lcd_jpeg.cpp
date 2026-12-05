#include "openosc/screenshot/bmp.hpp"
#include "stm32h7xx_hal.h"

namespace {
using openosc::BmpImage;
constexpr unsigned TilesAcross = BmpImage::Width / 8;
constexpr unsigned Tiles = TilesAcross * (BmpImage::Height / 8);
struct Encoder {
    const uint16_t *pixels;
    unsigned tile = 0, bytes = 0;
    bool complete = false, failed = false;
    uint8_t mcu[192]{};
    void fill() {
        const auto *source = pixels + (tile / TilesAcross * BmpImage::Width + tile % TilesAcross) * 8;
        ++tile;
        for (unsigned y=0; y<8; ++y)
            for (unsigned x=0; x<8; ++x) {
                const unsigned pixel = source[y*BmpImage::Width+x];
                const int r = int(pixel >> 11) * 255 / 31;
                const int g = int(pixel >> 5 & 63) * 255 / 63;
                const int b = int(pixel & 31) * 255 / 31;
                const unsigned i = y*8+x;
                mcu[i] = (77*r+150*g+29*b+128) >> 8;
                mcu[64+i] = (32768-43*r-85*g+128*b) >> 8;
                mcu[128+i] = (32768+128*r-107*g-21*b) >> 8;
            }
    }
};
Encoder *active = nullptr;
}
extern "C" void HAL_JPEG_GetDataCallback(JPEG_HandleTypeDef *handle, uint32_t) {
    if (active->tile == Tiles) {
        HAL_JPEG_ConfigInputBuffer(handle, nullptr, 0);
        return;
    }
    active->fill();
    HAL_JPEG_ConfigInputBuffer(handle, active->mcu, sizeof active->mcu);
}
extern "C" void HAL_JPEG_DataReadyCallback(JPEG_HandleTypeDef *, uint8_t *, uint32_t bytes) { active->bytes = bytes; }
extern "C" void HAL_JPEG_EncodeCpltCallback(JPEG_HandleTypeDef *) { active->complete = true; }
extern "C" void HAL_JPEG_ErrorCallback(JPEG_HandleTypeDef *) { active->failed = true; }

namespace openosc::screenshot {
uint32_t encodeLcdJpeg(const uint16_t *pixels, uint8_t *output, unsigned capacity) {
    Encoder state{pixels};
    active = &state;
    SET_BIT(RCC->AHB3ENR, RCC_AHB3ENR_JPGDECEN);
    (void)RCC->AHB3ENR;
    SET_BIT(RCC->AHB3RSTR, RCC_AHB3RSTR_JPGDECRST);
    CLEAR_BIT(RCC->AHB3RSTR, RCC_AHB3RSTR_JPGDECRST);
    JPEG_HandleTypeDef handle{};
    handle.Instance = JPEG;
    JPEG_ConfTypeDef config{JPEG_YCBCR_COLORSPACE, JPEG_444_SUBSAMPLING, BmpImage::Height, BmpImage::Width, 85};
    state.fill();
    if (HAL_JPEG_Init(&handle) == HAL_OK && HAL_JPEG_ConfigEncoding(&handle, &config) == HAL_OK &&
        HAL_JPEG_Encode_IT(&handle, state.mcu, sizeof state.mcu, output, capacity & ~3u) == HAL_OK) {
        // Service the codec from this bounded foreground operation; no NVIC handler or DMA ownership.
        const uint32_t start = HAL_GetTick();
        while (!state.complete && !state.failed && !state.bytes && HAL_GetTick() - start < 80)
            HAL_JPEG_IRQHandler(&handle);
    }
    SET_BIT(RCC->AHB3RSTR, RCC_AHB3RSTR_JPGDECRST);
    CLEAR_BIT(RCC->AHB3RSTR, RCC_AHB3RSTR_JPGDECRST);
    CLEAR_BIT(RCC->AHB3ENR, RCC_AHB3ENR_JPGDECEN);
    active = nullptr;
    if (!state.complete || state.failed || state.bytes < 4 || state.bytes >= (capacity & ~3u) ||
        output[0] != 0xff || output[1] != 0xd8) return 0;
    unsigned end = state.bytes;
    while (end > 3 && state.bytes - end < 4) {
        if (output[end-2] == 0xff && output[end-1] == 0xd9) return end;
        --end;
    }
    return 0;
}
}
