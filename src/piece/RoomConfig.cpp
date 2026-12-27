#include "RoomConfig.h"

#include <fstream>
#include <sstream>
#include <string>

namespace chambre {

bool LoadRoomConfig(const char *path, RoomConfig &out) {
	if (path == nullptr) {
		return false;
	}

	std::ifstream input(path);
	if (!input.is_open()) {
		return false;
	}

	RoomConfig loaded;
	std::string line;
	while (std::getline(input, line)) {
		std::istringstream entry(line);
		std::string key;
		float value = 0.0f;
		if (!(entry >> key >> value)) {
			return false;
		}
		if (key == "length_m") {
			loaded.lengthMeters = value;
		} else if (key == "width_m") {
			loaded.widthMeters = value;
		} else if (key == "height_m") {
			loaded.heightMeters = value;
		} else {
			return false;
		}
	}

	if (loaded.lengthMeters <= 0.0f ||
		loaded.widthMeters <= 0.0f ||
		loaded.heightMeters <= 0.0f) {
		return false;
	}

	out = loaded;
	return true;
}

} // namespace chambre
