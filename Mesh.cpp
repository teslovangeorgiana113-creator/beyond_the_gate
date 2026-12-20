#include "Mesh.hpp"
namespace gps {

    //Un Mesh -> contine geometria, indici, texturi si material
	/* Mesh Constructor */
	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures, Material material) {

		this->vertices = vertices;
		this->indices = indices;
		this->textures = textures;
		this->material = material;

		this->setupMesh();
	}

	Buffers Mesh::getBuffers() {
	    return this->buffers;
	}

	/* Mesh drawing function - also applies associated textures */
    void Mesh::Draw(gps::Shader shader) {
        shader.useShaderProgram();//activam programul

        GLuint program = shader.shaderProgram;//pastram ID-ul, pentru apelurile viitoare

        //Transmitem culorile si stralucirea materialului
        glUniform3f(
            glGetUniformLocation(program, "materialDiffuse"),
            material.diffuse.r,
            material.diffuse.g,
            material.diffuse.b
        );

        glUniform3f(
            glGetUniformLocation(program, "materialSpecular"),
            material.specular.r,
            material.specular.g,
            material.specular.b
        );

        glUniform1f(
            glGetUniformLocation(program, "materialShininess"),
            material.shininess
        );

        //evitam mostenirea texturii mesh-ului precedent
        bool hasDiffuseTexture = false;
        bool hasSpecularTexture = false;

        // Folosim unitati fixe:
        // 0 pentru textura difuza, 1 pentru textura speculara

        //deselectam textura 2D, pentru a nu le pastra pe cele din starea anterioara
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);

        for (GLuint i = 0; i < textures.size(); i++) {
            if (textures[i].type == "diffuseTexture" &&
                textures[i].id != 0) {

                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, textures[i].id);

                hasDiffuseTexture = true;
            }

            if (textures[i].type == "specularTexture" &&
                textures[i].id != 0) {

                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_2D, textures[i].id);

                hasSpecularTexture = true;
            }
        }

        //Citeste textura de pe unitatea 0
        glUniform1i(
            glGetUniformLocation(program, "diffuseTexture"), 0
        );

        glUniform1i(
            glGetUniformLocation(program, "specularTexture"), 1
        );

        glUniform1i(
            glGetUniformLocation(program, "hasDiffuseTexture"),
            hasDiffuseTexture
        );

        glUniform1i(
            glGetUniformLocation(program, "hasSpecularTexture"),
            hasSpecularTexture
        );

        //Desenam
        glBindVertexArray(this->buffers.VAO);

        glDrawElements(
            GL_TRIANGLES,
            static_cast<GLsizei>(this->indices.size()),
            GL_UNSIGNED_INT,
            0
        );

        //deselectam VAO si texturile 2D de pe cele 2 unitati
        glBindVertexArray(0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

	// Initializes all the buffer objects/arrays
	void Mesh::setupMesh() {

		// Create buffers/arrays
        //La fiecare: cerem 1 nume numeric, & ofera adresa unde e scris id-ul
		glGenVertexArrays(1, &this->buffers.VAO);
		glGenBuffers(1, &this->buffers.VBO);
		glGenBuffers(1, &this->buffers.EBO);
        //Selectam VAO-ul: configurarea atributelor pe care o facem in continuare, e memorata aici
		glBindVertexArray(this->buffers.VAO);
		// Load data into vertex buffers
        //Varfurile
		glBindBuffer(GL_ARRAY_BUFFER, this->buffers.VBO);
		glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex), &this->vertices[0], GL_STATIC_DRAW);
        //Indicii (EBO -> pastreaza indicii varfurilor, in acest fel ele nu se mai repeta inutil)
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->buffers.EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint), &this->indices[0], GL_STATIC_DRAW);

        //Ii spunem OpenGL cum sa interpreteze datele din VBO
		// Set the vertex attribute pointers
		// Vertex Positions
		glEnableVertexAttribArray(0);
        //atributul de la locatia 0| componentele x,y,z | de tip float | fara conversie normalizata a val. intregi | pasul dintre 2 vf. consecutive | atributl incepe de la offset 0
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);
		// Vertex Normals
		glEnableVertexAttribArray(1);
        //offsetof -> calculeaza deplasarea campului in interiorul structurii, in octeti
        //Datele sunt organizate Position, Normal, TexCoords
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));
		// Vertex Texture Coords
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

        //VAO-ul memoreaza cum sa gaseasca fiecare atribut si din ce buffer sa citeasca
        //In vertex shader, locatiile corespund declaratiilor layout(location = ...)

        //Deselectam VAO-ul, iar configuratia lui ramane memorata pentru desenarile viitoare
		glBindVertexArray(0);
	}
}
