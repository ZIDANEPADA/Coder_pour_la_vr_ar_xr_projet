#pragma once

namespace chambre {

struct RoomConfig {
	float lengthMeters = 0.0f;
	float widthMeters = 0.0f;
	float heightMeters = 0.0f;
};

bool LoadRoomConfig(const char *path, RoomConfig &out);

} // namespace chambre
