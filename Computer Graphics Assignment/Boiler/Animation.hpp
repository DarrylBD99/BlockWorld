#pragma once

#include "Math.h"

#include <vector>
#include <string>
#include <cmath>
#include <map>

struct Bone {
	std::string name;
	Matrix offset;
	int parentIndex = 0;
};

struct Skeleton {
	std::vector <Bone> bones;
	Matrix globalInverse;
};

struct AnimationFrame {
	std::vector <Vec3> positions;
	std::vector <Quaternion> rotations;
	std::vector <Vec3> scales;
};

class AnimationSequence {
private:
	std::vector<AnimationFrame> frames;
	float ticksPerSecond = 0;

public:
	void SetTicksPerSecond(float ticksPerSecond_);
	void AddFrame(AnimationFrame frame);

	Vec3 Interpolate(Vec3 p1, Vec3 p2, float t);
	Quaternion Interpolate(Quaternion q1, Quaternion q2, float t);
	
	float Duration();
	void CalcFrame(float t, int& frame, float& interpolationFact);
	int NextFrame(int frame);

	Matrix InterpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact, Skeleton* skeleton, int boneIndex);
};

class Animation {
private:
	std::map<std::string, AnimationSequence> animations;
	Skeleton skeleton;

public:
	void AddBone(Bone bone);
	unsigned int GetBoneSize() const;

	void CalcFrame(std::string name, float t, int& frame, float& interpolationFact);
	void CalcFinalTransforms(Matrix* matrices);

	void AddAnimationSequence(const std::string& name, const AnimationSequence& animationSequence);
	void UpdateAnimation(const std::string& name, const float t, Matrix* matrices);
	AnimationSequence& GetAnimationSequence(const std::string& animName);
};

class AnimationInstance {
private:
	Animation* animation = nullptr;
	std::string currentAnimation;
	float t = 0.0f;

public:
	Matrix matrices[256];

	void Init();
	Animation* GetAnimation() const;

	void SetCurrentAnimation(const std::string& currentAnimation_);
	void ResetAnimationTime();
	float GetAnimationDuration() const;
	bool AnimationFinished() const;

	void Update(const std::string& name, const float dt);
};