#include "Block.hpp"

void Block::Init(BlockType type_) {
	type = type_;
}

std::vector<CollisionBox> Block::GetCollisionBoxes() const {
	if (type == BlockType::Air) return {};

	return collisionBoxes[GetModel()];
}

unsigned int Block::GetTexture(unsigned int faceIndex) const {
	if (faceIndex >= blockTextureCount[type])
		return blockTextures[type][0];

	return blockTextures[type][faceIndex];
}

bool Block::IsSolid() const {
	return blockSolidState[type];
}

bool Block::IsTransparent() const {
	return blockTransparentState[type];
}

BlockType Block::GetType() const {
	return type;
}

BlockModel Block::GetModel() const {
	return blockModel[type];
}