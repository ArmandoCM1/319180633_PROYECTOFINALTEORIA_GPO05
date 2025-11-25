#include <iostream>
#include <cmath>

// GLEW
#include <GL/glew.h>
// GLFW
#include <GLFW/glfw3.h>
// GLM Libraries
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Tus archivos
#include "Shader.h"
#include "Camera.h"
#include "Model.h"

// --- VARIABLES GLOBALES ---
const GLuint WIDTH = 800, HEIGHT = 600;
int SCREEN_WIDTH, SCREEN_HEIGHT;

// Cámara
Camera camera(glm::vec3(0.0f, 5.0f, 15.0f));
GLfloat lastX = WIDTH / 2.0;
GLfloat lastY = HEIGHT / 2.0;
bool keys[1024];
bool firstMouse = true;

GLfloat deltaTime = 0.0f;
GLfloat lastFrame = 0.0f;

// Funciones
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mode);
void MouseCallback(GLFWwindow* window, double xPos, double yPos);
void DoMovement();

int main()
{
    // 1. GLFW
    glfwInit();
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Zoologico - Muros Agregados", nullptr, nullptr);
    if (window == nullptr) {
        std::cout << "Error window" << std::endl;
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwGetFramebufferSize(window, &SCREEN_WIDTH, &SCREEN_HEIGHT);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetCursorPosCallback(window, MouseCallback);

    // 2. GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cout << "Error GLEW" << std::endl;
        return EXIT_FAILURE;
    }
    glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    glEnable(GL_DEPTH_TEST);

    // 3. Shader
    Shader lightingShader("Shader/lighting.vs", "Shader/lighting.frag");

    // ============================================================
    // 4. CARGA DE MODELOS
    // ============================================================

    // MODELO 1: Piso
    // Asegúrate de que 'PisoZoo.obj' esté en 'Models/PisoZoo/'
    Model PisoZoo((char*)"Models/PisoZoo/PisoZoo.obj");

    // MODELO 2: Muros 
    // Asegúrate de que 'Muros.obj' y 'Ladrilo.jpg' estén en 'Models/Muros/'
    Model MurosModel((char*)"Models/Muros/Muros.obj");
	// MODELO 3: Desierto 
    Model DesiertoModel((char*)"Models/Desierto/DesiertoPiso.obj");
    Model DesiertoCactus((char*)"Models/Desierto/DesiertoCactus.obj");
    Model DesiertoCactus2((char*)"Models/Desierto/DesiertoCactus2.obj");
    Model DesiertoCactus3((char*)"Models/Desierto/DesiertoCactus3.obj");
    Model DesiertoRoca((char*)"Models/Desierto/DesiertoRoca.obj");
    Model DesiertoTronco((char*)"Models/Desierto/DesiertoTronco.obj");
    Model VallaModel((char*)"Models/Valla/Valla.obj");

    // --- ZONA ZOOTIQUE (Rutas corregidas a carpeta Zootique) ---
    //Model ZootiqueSuelo((char*)"Models/Zootique/suelo.obj");
    //Model ZootiqueBase((char*)"Models/Zootique/ZootiqueBase.obj");
    //Model ZootiquePuerta((char*)"Models/Zootique/ZootiquePuerta.obj");
    //Model ZootiqueTecho((char*)"Models/Zootique/ZootiqueTecho.obj");
    // ============================================================
    // 5. LOOP
    // ============================================================
    while (!glfwWindowShouldClose(window))
    {
        GLfloat currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glfwPollEvents();
        DoMovement();

        // Fondo azul cielo para ver contraste
        glClearColor(0.5f, 0.7f, 0.9f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lightingShader.Use();

        // Configuración de Luz
        glUniform3f(glGetUniformLocation(lightingShader.Program, "viewPos"), camera.GetPosition().x, camera.GetPosition().y, camera.GetPosition().z);
        glUniform1f(glGetUniformLocation(lightingShader.Program, "material.shininess"), 32.0f);

        // Iluminación fuerte para ver texturas
        glUniform3f(glGetUniformLocation(lightingShader.Program, "dirLight.direction"), -0.2f, -1.0f, -0.3f);
        glUniform3f(glGetUniformLocation(lightingShader.Program, "dirLight.ambient"), 0.8f, 0.8f, 0.8f);
        glUniform3f(glGetUniformLocation(lightingShader.Program, "dirLight.diffuse"), 0.5f, 0.5f, 0.5f);
        glUniform3f(glGetUniformLocation(lightingShader.Program, "dirLight.specular"), 0.1f, 0.1f, 0.1f);

        // Matrices
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 projection = glm::perspective(camera.GetZoom(), (GLfloat)SCREEN_WIDTH / (GLfloat)SCREEN_HEIGHT, 0.1f, 100.0f);
        glUniformMatrix4fv(glGetUniformLocation(lightingShader.Program, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(lightingShader.Program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        // --- DIBUJAR PISO (Escala 2.0) ---
        glm::mat4 modelPiso(1.0f);
        modelPiso = glm::translate(modelPiso, glm::vec3(15.0f, -0.05f, -30.0f));
        // Escala ajustada a (2, 1, 2) como pediste
        modelPiso = glm::scale(modelPiso, glm::vec3(2.0f, 2.0f, 2.0f));

        glUniformMatrix4fv(glGetUniformLocation(lightingShader.Program, "model"), 1, GL_FALSE, glm::value_ptr(modelPiso));
        PisoZoo.Draw(lightingShader);

        // --- DIBUJAR MUROS (NUEVO) ---
        glm::mat4 modelMuros(1.0f);
        // Lo colocamos en el origen (0,0,0). Si necesitas moverlo, cambia el translate.
        modelMuros = glm::translate(modelMuros, glm::vec3(0.0f, 0.0f, -5.0f));
        // Escala 1.0 original (Si necesitas que coincida con el piso escalado, cámbialo a 2.0f)
        modelMuros = glm::scale(modelMuros, glm::vec3(1.7f));

        glUniformMatrix4fv(glGetUniformLocation(lightingShader.Program, "model"), 1, GL_FALSE, glm::value_ptr(modelMuros));
        MurosModel.Draw(lightingShader);

        // 1. Definimos la Transformación Maestra (La misma para TODOS los objetos del desierto)
        glm::mat4 modelDesierto(1.0f);

        // AQUI PON LAS COORDENADAS QUE YA AJUSTASTE Y TE GUSTARON:
        // (Por ejemplo, si moviste el piso a 15.0, -0.05, -27.0, pon eso aquí)
        modelDesierto = glm::translate(modelDesierto, glm::vec3(-3.0f, -0.05f, -30.0f));

        // LA MISMA ESCALA PARA TODOS:
        modelDesierto = glm::scale(modelDesierto, glm::vec3(1.0f, 1.0f, 1.0f));

        // 2. Enviamos la matriz al Shader UNA VEZ (porque es la misma para todos)
        glUniformMatrix4fv(glGetUniformLocation(lightingShader.Program, "model"), 1, GL_FALSE, glm::value_ptr(modelDesierto));

         //3. Dibujamos todos los objetos del grupo
         //(Como ya seteamos la matriz "model", se dibujarán en la misma posición relativa)

         //Piso
        // DesiertoPiso.Draw(lightingShader); // <--- Descomenta si tu variable se llama así
        DesiertoModel.Draw(lightingShader);   // <--- O si se llama así

        // Cactus
        DesiertoCactus.Draw(lightingShader);
        DesiertoCactus2.Draw(lightingShader);
        DesiertoCactus3.Draw(lightingShader);

        // Decoración
        DesiertoRoca.Draw(lightingShader);
        DesiertoTronco.Draw(lightingShader);
        //Valla de limite
        VallaModel.Draw(lightingShader);

        // 7. ZONA ZOOTIQUE (TIENDA)
        // ---------------------------------------------------------
        glm::mat4 modelZootique(1.0f);

        // POSICIÓN: Lado derecho del mapa (X = 15.0)
        modelZootique = glm::translate(modelZootique, glm::vec3(15.0f, 0.0f, -10.0f));

        // ESCALA: 1.0f original
        modelZootique = glm::scale(modelZootique, glm::vec3(1.0f));

        // Enviamos la matriz maestra al shader
        glUniformMatrix4fv(glGetUniformLocation(lightingShader.Program, "model"), 1, GL_FALSE, glm::value_ptr(modelZootique));

        // Dibujamos las partes
        //ZootiqueSuelo.Draw(lightingShader);
        //ZootiqueBase.Draw(lightingShader);
        //ZootiquePuerta.Draw(lightingShader);
        //ZootiqueTecho.Draw(lightingShader);

        // ---------------------------------------------------------

        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}

// ... (Funciones DoMovement, KeyCallback, MouseCallback siguen igual abajo) ...
void DoMovement() {
    if (keys[GLFW_KEY_W]) camera.ProcessKeyboard(FORWARD, deltaTime);
    if (keys[GLFW_KEY_S]) camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (keys[GLFW_KEY_A]) camera.ProcessKeyboard(LEFT, deltaTime);
    if (keys[GLFW_KEY_D]) camera.ProcessKeyboard(RIGHT, deltaTime);
}

void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) glfwSetWindowShouldClose(window, GL_TRUE);
    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) keys[key] = true;
        else if (action == GLFW_RELEASE) keys[key] = false;
    }
}

void MouseCallback(GLFWwindow* window, double xPos, double yPos) {
    if (firstMouse) { lastX = xPos; lastY = yPos; firstMouse = false; }
    GLfloat xOffset = xPos - lastX;
    GLfloat yOffset = lastY - yPos;
    lastX = xPos; lastY = yPos;
    camera.ProcessMouseMovement(xOffset, yOffset);
}