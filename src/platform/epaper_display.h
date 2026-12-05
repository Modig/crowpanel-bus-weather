// epaper_display — IDisplay on the 5.79" dual-SSD1683 panel via GxEPD2's
// GDEY0579T93 driver. The panel is powered (GPIO7) only during a refresh:
// e-paper keeps its image without power.
#pragma once

#include "app/interfaces.h"

namespace platform {

class EpaperDisplay : public app::IDisplay {
  public:
    void showFull(const ui::Canvas& next) override;
    void showPartial(const ui::Canvas& previous, const ui::Canvas& next) override;

  private:
    void powerOn();
    void powerOff();
};

}  // namespace platform
