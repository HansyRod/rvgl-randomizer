

#include "GameUtils.h"
#include "Platform.h"
#include "RVGLStructs.h"
#include <cstring>
#include <vector>
#include <string>
#include <cstdint>
#include <algorithm> // Required for std::clamp

namespace Randomizer {

static const char* stockCars[28] = {
  "rc",    "mite",    "phat",   "moss",
  "mud",   "beatall", "volken", "tc6",
  "dino",  "candy",   "gencar", "tc4",
  "mouse", "flag",    "tc2",    "r5",
  "tc5",   "sgt",     "tc3",    "adeon",
  "fone",  "tc1",     "rotor",  "cougar",
  "sugo",  "toyeca",  "amw",    "panga"
};

std::string GetCarFolderName(const std::string& path) {
  if (Platform::CaseInsensitiveNCompare(path.c_str(), "cars/", 5) == 0 ||
      Platform::CaseInsensitiveNCompare(path.c_str(), "cars\\", 5) == 0) {
    return path.substr(5);
  }
  return path;
}

std::string GetCarFolderName(const CarInfo& car) {
  const void* nul = std::memchr(car.internalName, '\0', sizeof(car.internalName));
  const size_t length = nul != nullptr
      ? static_cast<size_t>(static_cast<const char*>(nul) - car.internalName)
      : sizeof(car.internalName);
  return GetCarFolderName(std::string(car.internalName, length));
}

bool IsSameCarFolder(const std::string& left, const char* right) {
  if (right == nullptr) {
    return false;
  }

  const std::string normalizedLeft = GetCarFolderName(left);
  const std::string normalizedRight = GetCarFolderName(right);
  return Platform::CaseInsensitiveCompare(normalizedLeft.c_str(), normalizedRight.c_str()) == 0;
}

bool IsStockCar(const std::string internalName) {

  for (int i = 0; i < 28; ++i) {
    if (internalName == stockCars[i]) {
      return true;
    }
  }
  return false;
}


}