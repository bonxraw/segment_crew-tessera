#include "segment_crew.h"

#include <stdio.h>

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "render.h"

namespace esphome::segment_crew {

static const char *const TAG = "segment_crew";

class CrewSaver final : public tessera::Saver {
 public:
  explicit CrewSaver(SegmentCrew &owner) : owner_(owner) {}
  ~CrewSaver() override {
    if (owner_.saver_ == this) owner_.set_saver(nullptr);
    if (image_) lv_obj_delete(image_);
    if (canvas_) alloc_.deallocate(canvas_, W * H);
    if (scaled_) alloc_.deallocate(scaled_, size_t(width_) * height_);
  }

  void show(const tessera::SaverContext &context) override {
    // groesstmoegliches 4:3-Bild, z. B. 480x360 auf einem 480x480-Display
    width_ = context.width;
    height_ = width_ * H / W;
    if (height_ > context.height) {
      height_ = context.height;
      width_ = height_ * W / H;
    }
    // Auswahl aus den Einstellungen des Bildschirmschoners
    heroes_ = context.options["figures"] == "heroes";
    canvas_ = alloc_.allocate(W * H);
    scaled_ = alloc_.allocate(size_t(width_) * height_);
    if (!canvas_ || !scaled_) {
      ESP_LOGW(TAG, "Zu wenig PSRAM");
      return;
    }
    render(lv_tick_get());

    descriptor_.header.magic = LV_IMAGE_HEADER_MAGIC;
    descriptor_.header.cf = LV_COLOR_FORMAT_RGB565;
    descriptor_.header.w = width_;
    descriptor_.header.h = height_;
    descriptor_.header.stride = width_ * sizeof(uint16_t);
    descriptor_.data_size = size_t(width_) * height_ * sizeof(uint16_t);
    descriptor_.data = reinterpret_cast<const uint8_t *>(scaled_);
    image_ = lv_image_create(context.parent);
    lv_obj_set_clickable(image_, false);  // Antippen weckt den Bildschirm
    lv_obj_set_scrollable(image_, false);
    lv_obj_add_event_cb(
        image_, [](lv_event_t *e) { static_cast<CrewSaver *>(lv_event_get_user_data(e))->image_ = nullptr; },
        LV_EVENT_DELETE, this);
    lv_image_set_src(image_, &descriptor_);
    lv_obj_center(image_);
    owner_.set_saver(this);
  }

  void animate(uint32_t now) {
    if (image_ && render(now)) lv_obj_invalidate(image_);
  }

 private:
  // true, wenn neu gezeichnet wurde
  bool render(uint32_t now) {
    const uint32_t epoch = tessera::epoch();
    if (!epoch) {
      if (drawn_ != 0 || first_) {
        first_ = false;
        drawn_ = 0;
        draw(canvas_, scene::format(0, 0), true, nullptr, 0, "--:--:--", "--.--.----", heroes_);
        scale();
        return true;
      }
      return false;
    }
    // Millisekunden innerhalb der Sekunde aus dem Sekundenwechsel ableiten
    if (epoch != second_) {
      second_ = epoch;
      mark_ = now;
    }
    const uint32_t ms = std::min<uint32_t>(now - mark_, 999);
    const uint32_t minute = epoch - epoch % 60;
    const int phase = int(epoch % 60) * 1000 + int(ms);
    const int normal = 60000 - crew::boundary;

    if (phase >= normal - crew::lead && prepared_ != minute + 60) {
      prepared_ = minute + 60;
      plan_.make(face_at(minute), face_at(prepared_), random_uint32());
    }
    const bool approaching = prepared_ == minute + 60 && phase >= normal + plan_.first;
    const bool active = approaching || (deadline_ == minute && phase + crew::boundary < plan_.finish);
    if (approaching) deadline_ = minute + 60;

    if (active) {
      if (drawn_ == epoch && now - last_ < 55) return false;
    } else if (drawn_ == epoch) {
      return false;
    }
    drawn_ = epoch;
    last_ = now;

    const auto t = tessera::local_time(epoch);
    char clock[16], date[16];
    snprintf(clock, sizeof(clock), "%02d:%02d:%02d", t.hour, t.minute, t.second);
    snprintf(date, sizeof(date), "%02d.%02d.%04d", t.day, t.month, t.year);
    const int at = approaching ? phase - normal : phase + crew::boundary;
    draw(canvas_, active ? plan_.stationary(at) : face_at(minute), epoch % 2 == 0, active ? &plan_ : nullptr, at, clock,
         date, heroes_);
    scale();
    return true;
  }

  static scene::Face face_at(uint32_t epoch) {
    const auto t = tessera::local_time(epoch);
    return scene::format(t.hour, t.minute);
  }

  void scale() {
    for (int y = 0; y < height_; ++y) {
      const uint16_t *src = canvas_ + (y * H / height_) * W;
      uint16_t *dst = scaled_ + y * width_;
      for (int x = 0; x < width_; ++x) dst[x] = src[x * W / width_];
    }
  }

  SegmentCrew &owner_;
  RAMAllocator<uint16_t> alloc_{RAMAllocator<uint16_t>::ALLOC_EXTERNAL};
  uint16_t *canvas_ = nullptr;
  uint16_t *scaled_ = nullptr;
  int width_ = 0, height_ = 0;
  lv_image_dsc_t descriptor_{};
  lv_obj_t *image_ = nullptr;
  crew::Plan plan_{};
  bool first_ = true;
  bool heroes_ = false;
  uint32_t second_ = 0, mark_ = 0, drawn_ = 0, last_ = 0, prepared_ = 0, deadline_ = 0;
};

void SegmentCrew::setup() {
  add_saver("clock", tessera::SaverStep::OWN, [this] { return new CrewSaver(*this); });
  disable_loop();
}

void SegmentCrew::set_saver(CrewSaver *saver) {
  saver_ = saver;
  if (saver_) enable_loop();
  else disable_loop();
}

void SegmentCrew::loop() {
  if (saver_) saver_->animate(lv_tick_get());
}

}  // namespace esphome::segment_crew
