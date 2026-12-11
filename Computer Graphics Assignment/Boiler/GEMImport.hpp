#pragma once

#include "Math.h"
#include "GEMLoader.h"
#include "Mesh.hpp"

namespace GEMLoader {
	static void GetMeshData(const std::vector<GEMMesh>& meshes, const GEMAnimation& gemAnimation, std::vector<AnimatedVertex>& vertices, std::vector<unsigned int>& indices, AnimationInstance& animationInstance, std::vector <std::string>& textureFilenames, std::vector <std::string>& normalTextureFilenames) {
		for (GEMMesh mesh : meshes) {
			unsigned int indexBase = (unsigned int)vertices.size();

			for (unsigned int i = 0; i < mesh.verticesAnimated.size(); i++) {
				AnimatedVertex vertex;
				memcpy(&vertex, &mesh.verticesAnimated[i], sizeof(GEMAnimatedVertex));
				vertex.textureIndex = 0;

				vertices.push_back(vertex);
			}

			for (unsigned int index : mesh.indices) {
				indices.push_back(indexBase + index);
			}

			textureFilenames.push_back(mesh.material.find("albedo").getValue());
			normalTextureFilenames.push_back(mesh.material.find("nh").getValue());
		}

		animationInstance.Init();
		Animation* animation = animationInstance.GetAnimation();

		for (GEMBone gemBone : gemAnimation.bones) {
			Bone bone;
			bone.name = gemBone.name;
			memcpy(&bone.offset, &gemBone.offset, 16 * sizeof(float));
			bone.parentIndex = gemBone.parentIndex;
			animation->AddBone(bone);
		}

		for (GEMAnimationSequence animSequence : gemAnimation.animations) {
			std::string name = animSequence.name;
			AnimationSequence aseq;
			aseq.SetTicksPerSecond(animSequence.ticksPerSecond);

			for (GEMAnimationFrame& gemFrame : animSequence.frames) {
				AnimationFrame animationFrame;
				for (int index = 0; index < gemFrame.positions.size(); index++) {
					Vec3 p;
					Quaternion q;
					Vec3 s;
					memcpy(&p, &gemFrame.positions[index], sizeof(Vec3));
					animationFrame.positions.push_back(p);
					memcpy(&q, &gemFrame.rotations[index], sizeof(Quaternion));
					animationFrame.rotations.push_back(q);
					memcpy(&s, &gemFrame.scales[index], sizeof(Vec3));
					animationFrame.scales.push_back(s);
				}
				aseq.AddFrame(animationFrame);
			}

			animation->AddAnimationSequence(name, aseq);
		}
	}

	static void GetMeshData(const std::vector<GEMMesh> meshes, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, std::vector <std::string>& textureFilenames, std::vector <std::string>& normalTextureFilenames) {
		for (GEMMesh mesh : meshes) {
			unsigned int indexBase = (unsigned int)vertices.size();

			for (unsigned int i = 0; i < mesh.verticesStatic.size(); i++) {
				Vertex vertex;
				memcpy(&vertex, &mesh.verticesStatic[i], sizeof(GEMStaticVertex));
				vertex.textureIndex = 0;

				vertices.push_back(vertex);

			}

			for (unsigned int index : mesh.indices) {
				indices.push_back(indexBase + index);
			}

			textureFilenames.push_back(mesh.material.find("albedo").getValue());
			normalTextureFilenames.push_back(mesh.material.find("nh").getValue());
		}
	}
}