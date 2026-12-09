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
	void SetTicksPerSecond(float ticksPerSecond_) {
		ticksPerSecond = ticksPerSecond_;
	}

	void AddFrame(AnimationFrame frame) {
		frames.push_back(frame);
	}

	Vec3 Interpolate(Vec3 p1, Vec3 p2, float t) {
		return ((p1 * (1.0f - t)) + (p2 * t));
	}
	
	Quaternion Interpolate(Quaternion q1, Quaternion q2, float t) {
		return Slerp(q1, q2, t);
	}

	float Duration() {
		return ((float)frames.size() / ticksPerSecond);
	}

	void CalcFrame(float t, int& frame, float& interpolationFact) {
		interpolationFact = t * ticksPerSecond;
		frame = (int)floorf(interpolationFact);
		interpolationFact = interpolationFact - (float)frame;
		frame = std::min(frame, (int)frames.size() - 1);
	}

	int NextFrame(int frame) {
		return std::min(frame + 1, (int)frames.size() - 1);
	}

	Matrix InterpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact, Skeleton* skeleton, int boneIndex) {
		Matrix scale = Matrix::Scale(Interpolate(frames[baseFrame].scales[boneIndex], frames[NextFrame(baseFrame)].scales[boneIndex], interpolationFact));
		Matrix rotation = Interpolate(frames[baseFrame].rotations[boneIndex], frames[NextFrame(baseFrame)].rotations[boneIndex], interpolationFact).ToMatrix();
		Matrix translation = Matrix::Translate(Interpolate(frames[baseFrame].positions[boneIndex], frames[NextFrame(baseFrame)].positions[boneIndex], interpolationFact));
		Matrix local = translation * rotation * scale;

		if (skeleton->bones[boneIndex].parentIndex > -1) {
			Matrix global = matrices[skeleton->bones[boneIndex].parentIndex] * local;
			return global;
		}

		return local;
	}
};

class Animation {
private:
	std::map<std::string, AnimationSequence> animations;
	Skeleton skeleton;

public:
	void AddAnimationSequence(const std::string& name, const AnimationSequence& animationSequence) {
		animations.insert({ name, animationSequence });
	}

	void AddBone(Bone bone) {
		skeleton.bones.push_back(bone);
	}

	unsigned int GetBoneSize() const {
		return (unsigned int)skeleton.bones.size();
	}

	void CalcFrame(std::string name, float t, int& frame, float& interpolationFact) {
		animations[name].CalcFrame(t, frame, interpolationFact);
	}

	Matrix InterpolateBoneToGlobal(std::string name, Matrix* matrices, int baseFrame, float
		interpolationFact, int boneIndex) {
		return animations[name].InterpolateBoneToGlobal(matrices, baseFrame,
			interpolationFact, &skeleton, boneIndex);
	}

	void CalcFinalTransforms(Matrix* matrices) {
		for (unsigned int i = 0; i < GetBoneSize(); i++) {
			matrices[i] = matrices[i] * skeleton.bones[i].offset * skeleton.globalInverse;
		}
	}

	AnimationSequence GetAnimationSequence(const std::string& animName) {
		return animations[animName];
	}
};

class AnimationInstance {
private:
	Animation* animation = nullptr;
	std::string currentAnimation;
	float t = 0.0f;
public:
	Matrix matrices[256];

	void Init() {
		animation = new Animation();
	}

	Animation* GetAnimation() const {
		return animation;
	}

	void SetCurrentAnimation(const std::string& currentAnimation_) {
		currentAnimation = currentAnimation_;
	}

	void ResetAnimationTime() {
		t = 0;
	}

	bool AnimationFinished() {
		return t > animation->GetAnimationSequence(currentAnimation).Duration();
	}

	void Update(std::string name, float dt) {
		if (name == currentAnimation) {
			t += dt;
		} else {
			currentAnimation = name;
			t = 0;
		}

		if (AnimationFinished() == true) { ResetAnimationTime(); }
		
		int frame = 0;
		float interpolationFact = 0;
		animation->CalcFrame(name, t, frame, interpolationFact);
		for (unsigned int i = 0; i < animation->GetBoneSize(); i++) {
			matrices[i] = animation->InterpolateBoneToGlobal(name, matrices, frame, interpolationFact, i);
		}
		animation->CalcFinalTransforms(matrices);
	}
};