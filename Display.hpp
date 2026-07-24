#pragma once

// clang-format off
/* === MODULE MANIFEST V2 ===
module_description: Basic display compositor stub that publishes a MONO vertical-tiled framebuffer.
constructor_args:
  - frame_topic_name: "display_frame"
  - refresh_interval_ms: 33
template_args: []
required_hardware: []
depends: []
=== END MANIFEST === */
// clang-format on

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "app_framework.hpp"
#include "message.hpp"
#include "timebase.hpp"
#include "timer.hpp"

class Display : public LibXR::Application {
public:
  static constexpr const char *DEFAULT_FRAME_TOPIC = "display_frame";
  static constexpr std::uint16_t WIDTH = 128;
  static constexpr std::uint16_t HEIGHT = 64;
  static constexpr std::uint16_t PAGES = HEIGHT / 8U;
  static constexpr std::size_t FRAMEBUFFER_SIZE =
      static_cast<std::size_t>(WIDTH) * PAGES;

  enum class PixelFormat : std::uint8_t {
    MONO_VTILED_LSB = 0,
  };

  struct Frame {
    const std::uint8_t *data = nullptr;
    std::uint32_t size = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::uint16_t pitch = 0;
    std::uint16_t x = 0;
    std::uint16_t y = 0;
    std::uint16_t dirty_width = 0;
    std::uint16_t dirty_height = 0;
    std::uint32_t sequence = 0;
    PixelFormat pixel_format = PixelFormat::MONO_VTILED_LSB;
    bool full_update = true;
  };

  Display(LibXR::HardwareContainer &hw, LibXR::ApplicationManager &app,
          const char *frame_topic_name = DEFAULT_FRAME_TOPIC,
          std::uint32_t refresh_interval_ms = 33)
      : frame_topic_(LibXR::Topic::CreateTopic<Frame>(frame_topic_name)),
        refresh_interval_ms_(refresh_interval_ms == 0U ? 1U
                                                       : refresh_interval_ms),
        refresh_timer_(LibXR::Timer::CreateTask<Display *>(
            OnRefreshTimer, this, refresh_interval_ms_)) {
    UNUSED(hw);
    RenderDemoFrame();
    PublishFullFrame();
    LibXR::Timer::Add(refresh_timer_);
    LibXR::Timer::Start(refresh_timer_);
    app.Register(*this);
  }

  void OnMonitor() override {}

private:
  static void OnRefreshTimer(Display *self) {
    if (self == nullptr) {
      return;
    }

    self->RenderDemoFrame();
    self->PublishFullFrame();
  }

  void PublishFullFrame() {
    frame_.data = framebuffer_.data();
    frame_.size = static_cast<std::uint32_t>(framebuffer_.size());
    frame_.width = WIDTH;
    frame_.height = HEIGHT;
    frame_.pitch = WIDTH;
    frame_.x = 0;
    frame_.y = 0;
    frame_.dirty_width = WIDTH;
    frame_.dirty_height = HEIGHT;
    frame_.sequence = sequence_++;
    frame_.pixel_format = PixelFormat::MONO_VTILED_LSB;
    frame_.full_update = true;
    frame_topic_.Publish(frame_);
  }

  void RenderDemoFrame() {
    std::memset(framebuffer_.data(), 0, framebuffer_.size());

    for (std::uint16_t x = 0; x < WIDTH; ++x) {
      SetPixel(x, 0, true);
      SetPixel(x, HEIGHT - 1U, true);
    }
    for (std::uint16_t y = 0; y < HEIGHT; ++y) {
      SetPixel(0, y, true);
      SetPixel(WIDTH - 1U, y, true);
    }

    const std::uint16_t bar_width =
        static_cast<std::uint16_t>((heartbeat_ % (WIDTH - 16U)) + 8U);
    for (std::uint16_t y = 8; y < 20; ++y) {
      for (std::uint16_t x = 8; x < bar_width; ++x) {
        SetPixel(x, y, true);
      }
    }

    for (std::uint16_t y = 28; y < 56; ++y) {
      for (std::uint16_t x = 8; x < 120; ++x) {
        const bool on = (((x / 8U) + (y / 8U) + heartbeat_) & 0x1U) == 0U;
        SetPixel(x, y, on);
      }
    }

    heartbeat_++;
  }

  void SetPixel(std::uint16_t x, std::uint16_t y, bool on) {
    if (x >= WIDTH || y >= HEIGHT) {
      return;
    }

    const std::size_t index = static_cast<std::size_t>(y >> 3U) * WIDTH + x;
    const auto mask = static_cast<std::uint8_t>(1U << (y & 0x7U));
    if (on) {
      framebuffer_[index] |= mask;
    } else {
      framebuffer_[index] &= static_cast<std::uint8_t>(~mask);
    }
  }

  std::array<std::uint8_t, FRAMEBUFFER_SIZE> framebuffer_{};
  Frame frame_{};
  LibXR::Topic frame_topic_;
  std::uint32_t refresh_interval_ms_ = 500;
  LibXR::Timer::TimerHandle refresh_timer_ = nullptr;
  std::uint32_t sequence_ = 0;
  std::uint16_t heartbeat_ = 0;
};
