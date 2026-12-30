// Used by catalog.py to capture actual hardware geometry for the offline demo.
#include "../firmware/dial_ui.h"
#include <iostream>

int main(int argc, char **argv) {
  if (argc != 3 && argc != 4) return 1;
  const auto g = dial_ui::Geometry::forPanel(std::stoi(argv[1]),std::stod(argv[2]));
  if (!g.valid()) return 1;
  if (argc == 4) {
    // Extra native masks are build metadata only, independent of HA.
    std::cout << R"({"camera_back_px":)" << g.cameraBackIcon() << R"(,"light_icons":[)";
    for(int n=3;n<=std::stoi(argv[3])+2;++n){
      const auto lights=g.forLights(n);
      if(n>3)std::cout << ",";
      std::cout << "[" << lights.lampIconSize() << "," << lights.lightActionSize() << "]";
    }
    std::cout << "]}";
    return 0;
  }
  std::cout << std::boolalpha << R"({"compact":)" << g.compact
            << R"(,"radius":)" << g.radius << R"(,"orbit":)" << g.orbit
            << R"(,"icon_px":)" << g.iconSize(false) << R"(,"home_icon_px":)" << g.iconSize(true)
            << R"(,"disk":)" << g.disk << R"(,"min_edge":)" << g.minEdge
            << R"(,"minimum_button_mm":)" << dial_ui::Geometry::minimumButtonMm
            << R"(,"max_buttons":)" << g.maxButtons() << "}";
}
