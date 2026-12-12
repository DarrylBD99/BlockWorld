#include "Animation.hpp"

void AnimationSequence::SetTicksPerSecond(float ticksPerSecond_) {
	ticksPerSecond = ticksPerSecond_;
}

void AnimationSequence::AddFrame(AnimationFrame frame) {
	frames.push_back(frame);
}

Vec3 AnimationSequence::Interpolate(Vec3 p1, Vec3 p2, float t) {
	return lerp(p1, p2, t);
}

Quaternion AnimationSequence::Interpolate(Quaternion q1, Quaternion q2, float t) {
	return Slerp(q1, q2, t);
}

float AnimationSequence::Duration() {
	return ((float)frames.size() / ticksPerSecond);
}

void AnimationSequence::CalcFrame(float t, int& frame, float& interpolationFact) {
	interpolationFact = t * ticksPerSecond;
	frame = (int)floorf(interpolationFact);
	interpolationFact = interpolationFact - (float)frame;
	frame = std::min(frame, (int)frames.size() - 1);
}

int AnimationSequence::NextFrame(int frame) {
	return std::min(frame + 1, (int)frames.size() - 1);
}

Matrix AnimationSequence::InterpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact, Skeleton* skeleton, int boneIndex) {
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

void Animation::AddAnimationSequence(const std::string& name, const AnimationSequence& animationSequence) {
	animations.insert({ name, animationSequence });
}

void Animation::AddBone(Bone bone) {
	skeleton.bones.push_back(bone);
}

unsigned int Animation::GetBoneSize() const {
	return (unsigned int)skeleton.bones.size();
}

void Animation::CalcFrame(std::string name, float t, int& frame, float& interpolationFact) {
	animations[name].CalcFrame(t, frame, interpolationFact);
}

void Animation::CalcFinalTransforms(Matrix* matrices) {
	for (unsigned int i = 0; i < GetBoneSize(); i++) {
		matrices[i] = matrices[i] * skeleton.bones[i].offset * skeleton.globalInverse;
	}
}

void Animation::UpdateAnimation(const std::string& name, const float t, Matrix* matrices) {
	AnimationSequence& sequence = animations[name];
	int frame = 0;
	float interpolationFact = 0.0f;
	sequence.CalcFrame(t, frame, interpolationFact);

	for (unsigned int i = 0; i < GetBoneSize(); i++) {
		matrices[i] = sequence.InterpolateBoneToGlobal(matrices, frame, interpolationFact, &skeleton, i);
	}
	CalcFinalTransforms(matrices);
}

AnimationSequence& Animation::GetAnimationSequence(const std::string& animName) {
	return animations[animName];
}

void AnimationInstance::Init() {
	animation = new Animation();
}

Animation* AnimationInstance::GetAnimation() const {
	return animation;
}

void AnimationInstance::SetCurrentAnimation(const std::string& currentAnimation_) {
	currentAnimation = currentAnimation_;
}

void AnimationInstance::ResetAnimationTime() {
	t = 0;
}

float AnimationInstance::GetAnimationDuration() const {
	return animation->GetAnimationSequence(currentAnimation).Duration();
}

bool AnimationInstance::AnimationFinished() const {
	return t > GetAnimationDuration();
}

void AnimationInstance::Update(const std::string& name, const float dt) {
	if (name != currentAnimation) {
		currentAnimation = name;
		ResetAnimationTime();
	}
	else {
		t += dt;
	}

	if (AnimationFinished()) {
		ResetAnimationTime();
	}

	animation->UpdateAnimation(name, t, matrices);
}