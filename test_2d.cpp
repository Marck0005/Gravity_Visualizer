#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void processInput(GLFWwindow *window, glm::vec2 position, glm::vec2 velocity, float &gravity);
std::string loadShaderSource(const char *filePath);
std::vector<float> generateCircle(float radio, float cx, float cy, float steps);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

float aspect;

unsigned int shaderProgram; // tu shader
GLint projLoc;              // ubicación del uniform "projection"

float viewHeight;
float viewWidth;

float leftBound;
float rightBound;
float bottomBound;
float topBound;

float lastPressTime_R = 0.0f; // momento de la última pulsación
float pressCooldown_R = 0.3f; // 0.3 segundos de tiempo de cortesía

int main()
{

    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // glfw window creation
    // --------------------
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Prueba2D", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    float aspect = (float)fbWidth / (float)fbHeight;

    viewHeight = 2.0f;
    viewWidth = viewHeight * aspect;

    leftBound = -viewWidth / 2.0f;
    rightBound = viewWidth / 2.0f;
    bottomBound = -viewHeight / 2.0f;
    topBound = viewHeight / 2.0f;

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // build and compile our shader program
    // ------------------------------------
    // vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    std::string vertexShaderSource = loadShaderSource("vertexShader.vert");
    const char *vertexSource = vertexShaderSource.c_str();
    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);

    // check for shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    // fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    std::string fragmentShaderSource = loadShaderSource("fragmentShader.frag");
    const char *fragmentSource = fragmentShaderSource.c_str();
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);
    // check for shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    // link shaders
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glViewport(0, 0, fbWidth, fbHeight);

    // Obtener ubicación del uniform para la matriz projection
    projLoc = glGetUniformLocation(shaderProgram, "projection");

    // Calcular la matriz ortográfica según la ventana
    // float aspect = (float)SCR_WIDTH / (float)SCR_HEIGHT;
    glm::mat4 projection = glm::ortho(leftBound, rightBound, bottomBound, topBound, -1.0f, 1.0f);

    // Subir la matriz projection al shader
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // Obtener ubicación del uniform para la matriz model
    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");

    float radius = 0.2f;
    glm::vec2 position(0.0f, 0.0f);    // posición inicial
    glm::mat4 model = glm::mat4(1.0f); // identidad
    model = glm::translate(model, glm::vec3(position.x, position.y, 0.0f));

    // subir al shader
    // glUseProgram(shaderProgram);
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    // check for linking errors
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n"
                  << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    std::vector<float> vertices_circle = generateCircle(radius, 0.0f, 0.0f, 0.01f);

    // Buffers
    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices_circle.size() * sizeof(float), vertices_circle.data(), GL_STATIC_DRAW);

    // Aquí: cada vértice tiene 2 componentes (x,y)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // está bien desbindear VBO si quieres
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    float deltaTime = 0.0;
    float lastFrame = 0.0;
    glm::vec2 velocity(1.0f, 0.0f); // velocidad inicial
    float gravity = -9.8f;

    position.y = 1.5f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        processInput(window, position, velocity, gravity);

        // std:: cout << "Gravedad:" << gravity << std::endl;

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Actualizar física
        velocity.y += gravity * deltaTime;    // aplica gravedad
        position.y += velocity.y * deltaTime; // mueve la bola

        // velocity.x += gravity * deltaTime;
        position.x += velocity.x * deltaTime; // mueve la bola

        if (position.x + radius > rightBound)
        {
            position.x = rightBound - radius;
            velocity.x *= -0.5;
        }
        if (position.x - radius < leftBound)
        {
            position.x = leftBound + radius;
            velocity.x *= -0.5;
        }
        if (position.y + radius > topBound)
        {
            position.y = topBound - radius;
            velocity.y *= -0.7;
        }
        if (position.y - radius < bottomBound)
        {
            position.y = bottomBound + radius;
            velocity.y *= -0.7;
        }

        glm::mat4 model = glm::mat4(1.0f); // matriz identidad
        model = glm::translate(model, glm::vec3(position.x, position.y, 0.0f));

        // Enviar la matriz 'model' al shader
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

        glBindVertexArray(VAO);

        // Dibujar el círculo
        glDrawArrays(GL_TRIANGLE_FAN, 0, static_cast<GLsizei>(vertices_circle.size() / 2));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // optional: de-allocate all resources once they've outlived their purpose:
    // ------------------------------------------------------------------------
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    // glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window, glm::vec2 position, glm::vec2 velocity, float &gravity)
{
    float currentTime = glfwGetTime(); // tiempo desde que empezó el programa
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
    {
        if (currentTime - lastPressTime_R > pressCooldown_R)
        {
            lastPressTime_R = currentTime; // actualizar tiempo de la última pulsación
            gravity = -gravity;
            std::cout << "Cambio gravedad:" << gravity << std::endl;
        }
    }
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);

    float aspect = (float)width / (float)height;

    // Mantén un alto fijo de 2.0, ajusta ancho según aspect
    float viewHeight = 2.0f;
    float viewWidth = viewHeight * aspect;

    leftBound = -viewWidth / 2.0f;
    rightBound = viewWidth / 2.0f;
    bottomBound = -viewHeight / 2.0f;
    topBound = viewHeight / 2.0f;

    glm::mat4 projection = glm::ortho(leftBound, rightBound, bottomBound, topBound, -1.0f, 1.0f);

    glUseProgram(shaderProgram);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
}

std::string loadShaderSource(const char *filePath)
{
    std::ifstream shaderFile(filePath);
    if (!shaderFile.is_open())
    {
        std::cerr << "ERROR: Could not open shader file: " << filePath << std::endl;
        return "";
    }

    std::stringstream buffer;
    buffer << shaderFile.rdbuf(); // leer todo el archivo
    return buffer.str();
}

std::vector<float> generateCircle(float radio, float cx, float cy, float steps)
{
    // float aspect = (float)SCR_WIDTH / (float)SCR_HEIGHT;

    std::vector<float> vertices;

    for (float i = 0; i <= 2 * glm::pi<float>(); i = i + steps)
    {

        // std::cout << "Valor de i:" << i << std::endl;
        float x = cx + radio * glm::cos(i);
        float y = cy + radio * glm::sin(i);
        vertices.push_back(x);
        vertices.push_back(y);
        // std::cout << "Valor de x:" << x << std::endl;
        // std::cout << "Valor de y:" << y << std::endl;
    }
    return vertices;
}