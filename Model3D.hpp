#ifndef Model3D_hpp
#define Model3D_hpp

#include "Mesh.hpp"

#include "tiny_obj_loader.h"
#include "stb_image.h"

#include <iostream>
#include <string>
#include <vector>

namespace gps {

    class Model3D {

    public:
        ~Model3D();

		void Cleanup();

		void LoadModel(std::string fileName);

		void LoadModel(std::string fileName, std::string basePath);

        // Optional: omit exact OBJ object names from a model (e.g. old Ground).
        void LoadModel(std::string fileName, std::string basePath,
                       const std::vector<std::string>& excludedObjects);

		void Draw(gps::Shader shaderProgram);

		//Functia primeste transformarile pentru a afla cat de departea
		//e fiecare triunghi in directia privirii camerei
		void DrawGlass(
			gps::Shader shaderProgram,
			const glm::mat4& modelMatrix,
			const glm::mat4& viewMatrix
		);

		void DrawGeometry(gps::Shader shaderProgram);
		// true daca gasim teren sub pozitia ceruta, pune in height inaltimea calculata, false daca pozitia nu e acoperita de teren
		bool getHeightAt(float x, float z, float& height) const;

    private:
		// Component meshes - group of objects
        std::vector<gps::Mesh> meshes;
		//Sticla ferestrelor, desenata separat de obiectele opace
		std::vector<gps::Mesh> glassMeshes;
		// Associated textures
        std::vector<gps::Texture> loadedTextures;

		// Does the parsing of the .obj file and fills in the data structure
		void ReadOBJ(std::string fileName, std::string basePath,
                     const std::vector<std::string>& excludedObjects = {});

		// Retrieves a texture associated with the object - by its name and type
		gps::Texture LoadTexture(std::string path, std::string type);

		// Reads the pixel data from an image file and loads it into the video memory
		GLuint ReadTextureFromFile(const char* file_name);
    };
}

#endif /* Model3D_hpp */
