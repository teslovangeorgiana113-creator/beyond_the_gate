#include "Model3D.hpp"
#include <map>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace gps {

	void Model3D::LoadModel(std::string fileName) {

        std::string basePath = fileName.substr(0, fileName.find_last_of('/')) + "/";
		ReadOBJ(fileName, basePath);
	}

    void Model3D::LoadModel(std::string fileName, std::string basePath)	{

		ReadOBJ(fileName, basePath);
	}

    void Model3D::LoadModel(std::string fileName, std::string basePath,
                            const std::vector<std::string>& excludedObjects) {
        ReadOBJ(fileName, basePath, excludedObjects);
    }

	// Draw each mesh from the model
	void Model3D::Draw(gps::Shader shaderProgram) {

		for (int i = 0; i < meshes.size(); i++)
			meshes[i].Draw(shaderProgram);
	}

	void Model3D::DrawGlass(
		gps::Shader shaderProgram,
		const glm::mat4& modelMatrix,
		const glm::mat4& viewMatrix
	)
	{
		//pentru sortarea suprafetelor geamurilor
		struct GlassTriangle {
			size_t meshIndex;//mesh-ul din care provine triunghiul
			size_t firstIndex;//pozitia primului indice in index buffer
			float depth;//coordonata z, in spatiul camera
		};

		std::vector<GlassTriangle> triangles;

		glm::mat4 modelView = viewMatrix * modelMatrix;

		// Construim lista triunghiurilor de sticla
		for (size_t m = 0; m < glassMeshes.size(); m++) {
			const auto& mesh = glassMeshes[m];
			//Calculam centru pentru fiecare triunghi
			//Si il transformam in coordonatele camerei
			for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
				glm::vec3 a =
					mesh.vertices[mesh.indices[i]].Position;

				glm::vec3 b =
					mesh.vertices[mesh.indices[i + 1]].Position;

				glm::vec3 c =
					mesh.vertices[mesh.indices[i + 2]].Position;

				glm::vec3 center = (a + b + c) / 3.0f;

				glm::vec4 centerInView =
					modelView * glm::vec4(center, 1.0f);

				triangles.push_back({
					m,
					i,
					centerInView.z
					});
			}
		}

		// In coordonatele camerei, obiectele din fata au Z negativ
		// Mai negativ inseamna mai indepartat
		std::stable_sort(
			triangles.begin(),
			triangles.end(),
			[](const GlassTriangle& a, const GlassTriangle& b) {
				return a.depth < b.depth;
			}
		);

		shaderProgram.useShaderProgram();

		for (const auto& triangle : triangles) {
			glBindVertexArray(
				glassMeshes[triangle.meshIndex].getBuffers().VAO
			);

			//Selectam inceputul triunghiului in index buffer
			std::uintptr_t offset =
				triangle.firstIndex * sizeof(GLuint);

			glDrawElements(
				GL_TRIANGLES,
				3,
				GL_UNSIGNED_INT,
				reinterpret_cast<const void*>(offset)
			);
		}

		glBindVertexArray(0);
	}

	// Deseneaza geometria fara sa schimbe materialele sau texturile
	void Model3D::DrawGeometry(gps::Shader shaderProgram) {
		shaderProgram.useShaderProgram();

		for (size_t i = 0; i < meshes.size(); i++) {
			glBindVertexArray(meshes[i].getBuffers().VAO);

			glDrawElements(
				GL_TRIANGLES,
				static_cast<GLsizei>(meshes[i].indices.size()),
				GL_UNSIGNED_INT,
				0
			);
		}

		glBindVertexArray(0);
	}

	bool Model3D::getHeightAt(
		float x,
		float z,
		float& height
	) const
	{
		bool found = false;

		for (const auto& mesh : meshes) {
			for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
				const glm::vec3& a =
					mesh.vertices[mesh.indices[i]].Position;

				const glm::vec3& b =
					mesh.vertices[mesh.indices[i + 1]].Position;

				const glm::vec3& c =
					mesh.vertices[mesh.indices[i + 2]].Position;

				//Verificare rapida a dreptunghiului triunghiului
				float minX = std::min(a.x, std::min(b.x, c.x));
				float maxX = std::max(a.x, std::max(b.x, c.x));

				float minZ = std::min(a.z, std::min(b.z, c.z));
				float maxZ = std::max(a.z, std::max(b.z, c.z));

				if (x < minX || x > maxX ||
					z < minZ || z > maxZ) {
					continue;
				}

				//Coordonate baricentrice in planul XZ
				float denominator =
					(b.z - c.z) * (a.x - c.x)
					+ (c.x - b.x) * (a.z - c.z);

				//Ignoram triunghiurile cu proiectie degenerata
				if (std::abs(denominator) < 0.00000001f) {
					continue;
				}

				//Calculam ponderile celor 3 vf pentru punctul cautat
				float wa = (
					(b.z - c.z) * (x - c.x)
					+ (c.x - b.x) * (z - c.z)
					) / denominator;

				float wb = (
					(c.z - a.z) * (x - c.x)
					+ (a.x - c.x) * (z - c.z)
					) / denominator;

				float wc = 1.0f - wa - wb;

				const float epsilon = 0.00001f;

				//Punctul trebuie sa fie in interiorul triunghiului
				if (wa < -epsilon ||
					wb < -epsilon ||
					wc < -epsilon) {
					continue;
				}

				//Calculam inaltimea
				float triangleHeight =
					wa * a.y + wb * b.y + wc * c.y;

				//Daca exista suprafete suprapuse, alegem cea de sus
				if (!found || triangleHeight > height) {
					height = triangleHeight;
					found = true;
				}
			}
		}

		return found;
	}

	// Does the parsing of the .obj file and fills in the data structure
	void Model3D::ReadOBJ(std::string fileName, std::string basePath,
                           const std::vector<std::string>& excludedObjects) {

        std::cout << "Loading : " << fileName << std::endl;
		//Variabilele primesc:
		tinyobj::attrib_t attrib;//tablourile de pozitii, normalele si UV-uri
		std::vector<tinyobj::shape_t> shapes;//gruparile de geometrie citite din OBJ
		std::vector<tinyobj::material_t> materials;//materialele citite din MTL
		int materialId;//Mesajele produse la citire

		std::string err;
		bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &err, fileName.c_str(), basePath.c_str(), GL_TRUE);

		if (!err.empty()) {

			// `err` may contain warning message.
			std::cerr << err << std::endl;
		}

		if (!ret) {

			exit(1);
		}

		std::cout << "#Objects    : " << shapes.size() << std::endl;
		std::cout << "#Materials : " << materials.size() << std::endl;

		// -1 reprezinta fetele fara material
		std::vector<int> materialIds;
		materialIds.push_back(-1);

		for (size_t i = 0; i < materials.size(); i++) {
			materialIds.push_back(static_cast<int>(i));
		}

        if (!excludedObjects.empty()) {
            bool found = false;
            for (const auto& shape : shapes) {
                if (std::find(excludedObjects.begin(), excludedObjects.end(),
                              shape.name) != excludedObjects.end()) {
                    found = true;
                }
            }
            if (!found) {
                std::cerr << "NOTE: old Ground not found by exact name. "
                          << "If Casa.obj contains it under another name, add "
                          << "that exact name to the exclusions in initObjects()."
                          << std::endl;
            }
        }
        // Loop over shapes
        for (size_t s = 0; s < shapes.size(); s++) {
            if (std::find(excludedObjects.begin(), excludedObjects.end(),
                          shapes[s].name) != excludedObjects.end()) {
                std::cout << "Omit OBJ object: " << shapes[s].name << std::endl;
                continue;
            }
			//Loop peste materiale (fetele sunt grupate dupa material)
			for (int currentMaterialId : materialIds) {

				std::vector<gps::Vertex> vertices;
				std::vector<GLuint> indices;
				std::vector<gps::Texture> textures;
				gps::Material currentMaterial;

				// Loop over faces(polygon)
				size_t index_offset = 0;
				for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++) {

					int fv = shapes[s].mesh.num_face_vertices[f];

					int faceMaterialId = -1;

					if (f < shapes[s].mesh.material_ids.size()) {
						faceMaterialId = shapes[s].mesh.material_ids[f];
					}

					if (faceMaterialId < 0 ||
						faceMaterialId >= static_cast<int>(materials.size())) {
						faceMaterialId = -1;
					}

					//In aceasta trecere prelucram doar fetele materialului curent
					if (faceMaterialId != currentMaterialId) {
						index_offset += fv;
						continue;
					}

					//gps::Texture currentTexture = LoadTexture("index1.png", "ambientTexture");
					//textures.push_back(currentTexture);

					// Loop over vertices in the face.
					for (size_t v = 0; v < fv; v++) {

						// access to vertex
						tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];

						//indici
						float vx = attrib.vertices[3 * idx.vertex_index + 0];
						float vy = attrib.vertices[3 * idx.vertex_index + 1];
						float vz = attrib.vertices[3 * idx.vertex_index + 2];
						float nx = attrib.normals[3 * idx.normal_index + 0];
						float ny = attrib.normals[3 * idx.normal_index + 1];
						float nz = attrib.normals[3 * idx.normal_index + 2];
						//texturi
						float tx = 0.0f;
						float ty = 0.0f;

						if (idx.texcoord_index != -1) {

							tx = attrib.texcoords[2 * idx.texcoord_index + 0];
							ty = attrib.texcoords[2 * idx.texcoord_index + 1];
						}

						glm::vec3 vertexPosition(vx, vy, vz);
						glm::vec3 vertexNormal(nx, ny, nz);
						glm::vec2 vertexTexCoords(tx, ty);

						gps::Vertex currentVertex;
						currentVertex.Position = vertexPosition;
						currentVertex.Normal = vertexNormal;
						currentVertex.TexCoords = vertexTexCoords;

						vertices.push_back(currentVertex);

						indices.push_back(static_cast<GLuint>(vertices.size() - 1));
					}

					index_offset += fv;
				}

				// get material id
				// Nu facem mesh-uri pentru materialele nefolosite de acest obiect
				if (vertices.empty()) {
					continue;
				}

				//material
				materialId = currentMaterialId;

				if (materialId != -1) {

						currentMaterial.ambient = glm::vec3(materials[materialId].ambient[0], materials[materialId].ambient[1], materials[materialId].ambient[2]);
						currentMaterial.diffuse = glm::vec3(materials[materialId].diffuse[0], materials[materialId].diffuse[1], materials[materialId].diffuse[2]);
						currentMaterial.specular = glm::vec3(materials[materialId].specular[0], materials[materialId].specular[1], materials[materialId].specular[2]);

						//shininess
						currentMaterial.shininess = materials[materialId].shininess;
						//limitam inferior exponentul
						if (currentMaterial.shininess < 1.0f) {
							currentMaterial.shininess = 1.0f;
						}

						//ambient texture
						std::string ambientTexturePath = materials[materialId].ambient_texname;

						if (!ambientTexturePath.empty()) {

							gps::Texture currentTexture;
							currentTexture = LoadTexture(basePath + ambientTexturePath, "ambientTexture");
							textures.push_back(currentTexture);
						}

						//diffuse texture
						std::string diffuseTexturePath = materials[materialId].diffuse_texname;

						if (!diffuseTexturePath.empty()) {

							gps::Texture currentTexture;
							currentTexture = LoadTexture(basePath + diffuseTexturePath, "diffuseTexture");
							textures.push_back(currentTexture);
						}

						//specular texture
						std::string specularTexturePath = materials[materialId].specular_texname;

						if (!specularTexturePath.empty()) {

							gps::Texture currentTexture;
							currentTexture = LoadTexture(basePath + specularTexturePath, "specularTexture");
							textures.push_back(currentTexture);
						}
				} // close if (materialId != -1)

				const std::string& objectName = shapes[s].name;

				// Incepem doar cu ferestrele de la cele trei niveluri.
				bool isWindow =
					objectName.find("WIndows_Glass") == 0;

				bool hasGlassMaterial = false;

				if (materialId >= 0) {
					hasGlassMaterial =
						materials[materialId].name == "Glass";
				}

				if (isWindow && hasGlassMaterial) {
					glassMeshes.push_back(
						gps::Mesh(vertices, indices, textures, currentMaterial)
					);
				}
				else {
					meshes.push_back(
						gps::Mesh(vertices, indices, textures, currentMaterial)
					);
				}

			}
		}

		std::cout << "Model: " << fileName
			<< "\nMesh-uri opace: " << meshes.size()
			<< " | Mesh-uri sticla: " << glassMeshes.size()
			<< std::endl;
	}

	// Retrieves a texture associated with the object - by its name and type
	gps::Texture Model3D::LoadTexture(std::string path, std::string type) {

			for (int i = 0; i < loadedTextures.size(); i++) {

				if (loadedTextures[i].path == path)	{

					//already loaded texture
					gps::Texture cachedTexture = loadedTextures[i];
					cachedTexture.type = type;
					return cachedTexture;
				}
			}

			gps::Texture currentTexture;
			currentTexture.id = ReadTextureFromFile(path.c_str());
			currentTexture.type = std::string(type);
			currentTexture.path = path;

			loadedTextures.push_back(currentTexture);

			return currentTexture;
		}

	// Reads the pixel data from an image file and loads it into the video memory
	GLuint Model3D::ReadTextureFromFile(const char* file_name) {

		int x, y, n;
		int force_channels = 4;
		unsigned char* image_data = stbi_load(file_name, &x, &y, &n, force_channels);

		if (!image_data) {
			fprintf(stderr, "ERROR: could not load %s\n", file_name);
			return false;
		}
		// NPOT check
		if ((x & (x - 1)) != 0 || (y & (y - 1)) != 0) {
			fprintf(
				stderr, "WARNING: texture %s is not power-of-2 dimensions\n", file_name
			);
		}

		int width_in_bytes = x * 4;
		unsigned char *top = NULL;
		unsigned char *bottom = NULL;
		unsigned char temp = 0;
		int half_height = y / 2;

		for (int row = 0; row < half_height; row++) {

			top = image_data + row * width_in_bytes;
			bottom = image_data + (y - row - 1) * width_in_bytes;

			for (int col = 0; col < width_in_bytes; col++) {

				temp = *top;
				*top = *bottom;
				*bottom = temp;
				top++;
				bottom++;
			}
		}

		GLuint textureID;
		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexImage2D(
			GL_TEXTURE_2D,
			0,
			GL_SRGB8_ALPHA8, //GL_SRGB,//GL_RGBA,
			x,
			y,
			0,
			GL_RGBA,
			GL_UNSIGNED_BYTE,
			image_data
		);
		//mipmap -> versiune redusa a texturii (pentru distantiere)
		glGenerateMipmap(GL_TEXTURE_2D);

		//S, T sunt denumirile folosite de OpenGL pentru cele 2 directii alte texturii: U si V.
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glBindTexture(GL_TEXTURE_2D, 0);

		stbi_image_free(image_data);

		return textureID;
	}

	void Model3D::Cleanup()
	{
		// Bufferele geometriei opace.
		for (auto& mesh : meshes) {
			Buffers buffers = mesh.getBuffers();

			glDeleteVertexArrays(1, &buffers.VAO);
			glDeleteBuffers(1, &buffers.VBO);
			glDeleteBuffers(1, &buffers.EBO);
		}

		// Bufferele geometriei de sticla.
		for (auto& mesh : glassMeshes) {
			Buffers buffers = mesh.getBuffers();

			glDeleteVertexArrays(1, &buffers.VAO);
			glDeleteBuffers(1, &buffers.VBO);
			glDeleteBuffers(1, &buffers.EBO);
		}

		// Texturile sunt detinute de model si pastrate in cache.
		for (auto& texture : loadedTextures) {
			glDeleteTextures(1, &texture.id);
		}

		meshes.clear();
		glassMeshes.clear();
		loadedTextures.clear();
	}

	Model3D::~Model3D()
	{
		Cleanup();
	}
}
