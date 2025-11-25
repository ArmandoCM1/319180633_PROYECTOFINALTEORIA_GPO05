#pragma once

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <algorithm>

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Shader.h"

using namespace std;

struct Vertex
{
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

struct Texture
{
    GLuint id;
    string type;
    aiString path;
};

class Mesh
{
public:
    /* Mesh Data  */
    vector<Vertex> vertices;
    vector<GLuint> indices;
    vector<Texture> textures;

    /* Functions  */
    // Constructor
    Mesh(const vector<Vertex>& vertices, const vector<GLuint>& indices, const vector<Texture>& textures)
        : vertices(vertices), indices(indices), textures(textures),
        VAO(0), VBO(0), EBO(0)
    {
        this->setupMesh();
    }

    // Render the mesh
    void Draw(Shader shader)
    {
        // Si no hay VAO válido o no hay índices, no dibujar
        if (this->VAO == 0 || this->indices.empty()) return;

        // Bind appropriate textures
        GLuint diffuseNr = 1;
        GLuint specularNr = 1;

        // Query maximum texture units available to avoid overflow
        GLint maxUnits = 16;
        glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxUnits);
        // useCount = min(number of textures, available units)
        GLuint useCount = static_cast<GLuint>(std::min<size_t>(this->textures.size(), (size_t)maxUnits));

        for (GLuint i = 0; i < useCount; i++)
        {
            glActiveTexture(GL_TEXTURE0 + i); // Active proper texture unit before binding

            // Retrieve texture number (the N in texture_diffuseN)
            stringstream ss;
            string number;
            string name = this->textures[i].type;

            if (name == "texture_diffuse")
                ss << diffuseNr++;
            else if (name == "texture_specular")
                ss << specularNr++;
            else
                ss << "1";

            number = ss.str();

            // Set uniform if exists (evita crash si el uniform no está en el shader)
            string uniformName = "material." + name + number;
            GLint loc = glGetUniformLocation(shader.Program, uniformName.c_str());
            if (loc != -1)
                glUniform1i(loc, i);

            // Bind texture (si id == 0, glBindTexture hace nada pero es seguro)
            glBindTexture(GL_TEXTURE_2D, this->textures[i].id);
        }

        // Also set each mesh's shininess property to a default value (si existe)
        GLint shinLoc = glGetUniformLocation(shader.Program, "material.shininess");
        if (shinLoc != -1)
            glUniform1f(shinLoc, 16.0f);

        // Draw mesh
        glBindVertexArray(this->VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(this->indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        // Reset texture state
        for (GLuint i = 0; i < useCount; i++)
        {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        glActiveTexture(GL_TEXTURE0);
    }

private:
    /* Render data  */
    GLuint VAO, VBO, EBO;

    /* Functions    */
    // Initializes all the buffer objects/arrays
    void setupMesh()
    {
        // Si no hay datos válidos, dejamos VAO==0 y salimos de forma segura.
        if (this->vertices.empty() || this->indices.empty())
        {
            // opcional: imprimir para depuración
            std::cout << "[Mesh] Advertencia: malla vacía (vertices=" << this->vertices.size()
                << " indices=" << this->indices.size() << "). Se omite setup y draw." << std::endl;
            this->VAO = 0;
            this->VBO = 0;
            this->EBO = 0;
            return;
        }

        // Create buffers/arrays
        glGenVertexArrays(1, &this->VAO);
        glGenBuffers(1, &this->VBO);
        glGenBuffers(1, &this->EBO);

        glBindVertexArray(this->VAO);

        // Load data into vertex buffer
        glBindBuffer(GL_ARRAY_BUFFER, this->VBO);
        glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex),
            this->vertices.data(), GL_STATIC_DRAW);

        // Element buffer
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint),
            this->indices.data(), GL_STATIC_DRAW);

        // Set the vertex attribute pointers
        // Vertex Positions
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);
        // Vertex Normals
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));
        // Vertex Texture Coords
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

        // Unbind for safety
        glBindVertexArray(0);
    }
};
