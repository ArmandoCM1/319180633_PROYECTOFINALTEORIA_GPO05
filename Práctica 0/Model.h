#pragma once

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "SOIL2/SOIL2.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Mesh.h"
#include "Shader.h"

using namespace std;

// Prototipo de la función para cargar texturas desde archivo
GLint TextureFromFile(const char* path, const string& directory);

class Model
{
public:
    /* Funciones  */
    // Constructor, espera una ruta de archivo al modelo 3D.
    Model(const GLchar* path)
    {
        this->loadModel(string(path));
    }

    // Dibuja el modelo, y por ende todas sus mallas
    void Draw(Shader shader)
    {
        for (GLuint i = 0; i < this->meshes.size(); i++)
        {
            this->meshes[i].Draw(shader);
        }
    }

private:
    /* Datos del Modelo  */
    vector<Mesh> meshes;
    string directory;
    vector<Texture> textures_loaded; // Almacena todas las texturas cargadas para optimización

    /* Funciones Privadas  */

    // Carga un modelo soportado por ASSIMP desde un archivo y guarda las mallas resultantes en el vector meshes.
    void loadModel(const string& path)
    {
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals);

        // Comprobación de errores
        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
        {
            cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << " (archivo: " << path << ")" << endl;
            return;
        }

        // Recuperar el directorio de la ruta del archivo (maneja '/' y '\\' por si estás en Windows)
        size_t pos = path.find_last_of("/\\");
        if (pos != string::npos)
            this->directory = path.substr(0, pos);
        else
            this->directory = "."; // si no tiene directorio explícito, usar el actual

        std::cout << "[Model] Directorio del modelo: " << this->directory << std::endl;

        // Procesar el nodo raíz de ASSIMP recursivamente
        this->processNode(scene->mRootNode, scene);
    }

    // Procesa un nodo de manera recursiva
    void processNode(aiNode* node, const aiScene* scene)
    {
        // Procesar cada malla ubicada en el nodo actual
        for (GLuint i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            this->meshes.push_back(this->processMesh(mesh, scene));
        }

        // Después de procesar todas las mallas, procesamos recursivamente los nodos hijos
        for (GLuint i = 0; i < node->mNumChildren; i++)
        {
            this->processNode(node->mChildren[i], scene);
        }
    }

    Mesh processMesh(aiMesh* mesh, const aiScene* scene)
    {
        // Datos para llenar
        vector<Vertex> vertices;
        vector<GLuint> indices;
        vector<Texture> textures;

        // Recorrer cada vértice de la malla
        for (GLuint i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            glm::vec3 vector;

            // 1. Posiciones
            vector.x = mesh->mVertices[i].x;
            vector.y = mesh->mVertices[i].y;
            vector.z = mesh->mVertices[i].z;
            vertex.Position = vector;

            // 2. Normales
            if (mesh->HasNormals())
            {
                vector.x = mesh->mNormals[i].x;
                vector.y = mesh->mNormals[i].y;
                vector.z = mesh->mNormals[i].z;
                vertex.Normal = vector;
            }
            else
            {
                // Normal por defecto hacia arriba si no existen
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            }

            // 3. Coordenadas de Textura
            if (mesh->mTextureCoords[0]) // ¿La malla contiene coordenadas de textura?
            {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                vertex.TexCoords = vec;
            }
            else
            {
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            }

            vertices.push_back(vertex);
        }

        // Recorrer cada cara de la malla (triángulos) y recuperar los índices
        for (GLuint i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (GLuint j = 0; j < face.mNumIndices; j++)
            {
                indices.push_back(face.mIndices[j]);
            }
        }

        // Procesar materiales
        if (mesh->mMaterialIndex >= 0)
        {
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

            // 1. Mapas Difusos (Texture Diffuse) -> Se guardarán como "texture_diffuse"
            vector<Texture> diffuseMaps = this->loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

            // 2. Mapas Especulares (Texture Specular) -> Se guardarán como "texture_specular"
            vector<Texture> specularMaps = this->loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
        }

        return Mesh(vertices, indices, textures);
    }

    // Carga las texturas de un material
    vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, string typeName)
    {
        vector<Texture> textures;

        for (GLuint i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);

            // Convertir a std::string para trabajar más seguro
            string texPath = string(str.C_Str());

            // Detectar texturas embebidas (assimp usa "*0", "*1", ...)
            if (!texPath.empty() && texPath[0] == '*') {
                std::cout << "WARN: textura embebida detectada (" << texPath << "). Actualmente no se procesa; saltando." << std::endl;
                continue; // omitimos por ahora (podrías agregar soporte si necesitas)
            }

            // Verificar si la textura ya fue cargada antes para no duplicar
            bool skip = false;
            for (const auto& loaded : textures_loaded)
            {
                string loadedPath = string(loaded.path.C_Str());
                if (loadedPath == texPath)
                {
                    textures.push_back(loaded);
                    skip = true;
                    break;
                }
            }

            if (!skip)
            {   // Si la textura no ha sido cargada, cargarla
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), this->directory);
                texture.type = typeName; // Aquí asignamos el nombre (ej: texture_diffuse)
                texture.path = str;

                // Añadimos siempre al cache (incluso el fallback) para evitar intentos repetidos
                textures.push_back(texture);
                this->textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};

// Función robusta para cargar la imagen
GLint TextureFromFile(const char* path, const string& directory)
{
    string filename = string(path);

    // Si la ruta es absoluta, usarla tal cual; si es relativa, intentar con directory
    bool looksAbsolute = false;
    if (!filename.empty()) {
        // Windows absolute (C:\...) o Unix (/...)
        if (filename.size() > 1 && filename[1] == ':') looksAbsolute = true;
        if (filename.size() > 0 && filename[0] == '/') looksAbsolute = true;
    }

    vector<string> tries;
    if (looksAbsolute) {
        tries.push_back(filename);
    }
    else {
        // primer intento: directory + '/' + filename
        tries.push_back(directory + "/" + filename);
        // segundo intento: directory + '\' + filename (Windows)
        tries.push_back(directory + "\\" + filename);
        // tercero: solo filename (si la textura está junto al ejecutable)
        tries.push_back(filename);
    }

    // --- IMPRIMIR RUTAS QUE ESTÁN INTENTANDOSE ---
    std::cout << "[Texture] Intentando cargar textura: " << path << " desde directorio: " << directory << std::endl;
    for (size_t i = 0; i < tries.size(); ++i) {
        std::cout << "  intento " << i + 1 << ": " << tries[i] << std::endl;
    }
    // ------------------------------------------------

    GLuint textureID = 0;
    glGenTextures(1, &textureID);

    int width = 0, height = 0, nrChannels = 0;
    unsigned char* image = nullptr;
    string successPath;

    for (const auto& attempt : tries) {
        image = SOIL_load_image(attempt.c_str(), &width, &height, &nrChannels, SOIL_LOAD_AUTO);
        if (image) {
            successPath = attempt;
            break;
        }
    }

    if (image)
    {
        std::cout << "  -> EXITO! Imagen cargada: " << successPath << " Dimensiones: " << width << "x" << height << " Canales: " << nrChannels << std::endl;
        GLenum format = GL_RGB;
        if (nrChannels == 1) format = GL_RED;
        else if (nrChannels == 3) format = GL_RGB;
        else if (nrChannels == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, image);
        glGenerateMipmap(GL_TEXTURE_2D);

        // Parámetros de textura (Repetir y Filtros)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        SOIL_free_image_data(image);
    }
    else
    {
        // No se pudo cargar la imagen: creamos un fallback 1x1 magenta para que no provoque crash
        std::cout << "TEXTURE ERROR: No se pudo cargar la imagen. Intentos fallidos. Creando textura fallback 1x1 magenta." << std::endl;

        glBindTexture(GL_TEXTURE_2D, textureID);

        // Pixel magenta brillante (255, 0, 255)
        unsigned char fallback[4] = { 255, 0, 255, 255 };
        // Usamos RGBA por defecto
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        // No llamar a SOIL_free_image_data(image) porque image == nullptr
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    // Retornamos el textureID (siempre válido: la textura cargada o el fallback)
    return textureID;
}
