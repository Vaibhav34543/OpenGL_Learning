#include <GL/glew.h>
#include <GLFW/glfw3.h>

// Open GL Mathematics Library
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

#include <iostream>

#include <fstream>
#include <sstream>
#include <string>

void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void keyboard_input(GLFWwindow *window);

const float CAM_SPEED = 0.05f;

const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);
const glm::vec3 ORIGIN(0.0f, 0.0f, 0.0f);

glm::vec3 cameraPos(0.0f, 0.0f, -3.0f);
glm::vec3 camLookat(0.0f, 0.0f, 0.0f);
glm::vec3 cameraDir = glm::normalize(camLookat - cameraPos);
glm::vec3 cameraRight = glm::cross(cameraDir, WORLD_UP);
glm::vec3 cameraUp = glm::cross(cameraRight, cameraDir);
glm::vec3 cameraFront = glm::cross(cameraUp, cameraRight);

float yaw = 90.0f;
float pitch = 0.0f;
float lastX = 350;
float lastY = 350;

static std::string loadVertexShader()
{
    std::ifstream file("vertexshader.txt");
    std::stringstream buffer;

    buffer << file.rdbuf();
    std::string out = buffer.str();

    return out;
}

static std::string loadFragmentShader()
{
    std::ifstream file("fragmentshader.txt");
    std::stringstream buffer;

    buffer << file.rdbuf();
    std::string out = buffer.str();

    return out;
}

void mathematicsOperations() 
{
    // Translation
    // For translation you need a 4x4 identity matrix with its right most column filled (x, y, z, w=1) 
    // These are the amounts by how much the vector will translate
    // Then we multiply this translation matrix (will be on the left side) to the vector to achieve translated vector

    glm::vec4 vector(1.0f, 0.0f, 0.0f, 1.0f);   // Creates a vector (1, 0, 0)
    glm::mat4 trans = glm::mat4(1.0f);          // Creates identity matrix I4
    trans = glm::translate(trans, glm::vec3(1.0f, 1.0f, 0.0f));
    // Turns the identity matrix into a translation matrix
    vector = trans * vector;    // Result: (2, 1, 0)

    trans = glm::mat4(1.0f);
    trans = glm::scale(trans, glm::vec3(2.0f, -1.0f, 0.0f));
    vector = trans * vector;    // Result (2, 0, 0)

    trans = glm::mat4(1.0f);
    trans = glm::rotate(trans, glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    vector = trans * vector;    // Result (Rotated 90 degrees around the z axis)
}

static unsigned int CompileShader(unsigned int type, const std::string& source)
{
    unsigned int id = glCreateShader(type); // Creates the shader of type (type)
    const char* src = source.c_str();
    // Open_GL Expects a C-style string rather than a C++ string, so here we need to change it
    // into a C-style string this is what this code does
    // "hello" -> converts into {'h' 'e' 'l' 'l' 'o' '\0'}
    glShaderSource(id, 1, &src, nullptr);
    // Replaces the source code in a shader object with the specified id of the shader provied
    // number of strings and length arrays, array of pointer strings (source), an array of string lengths

    glCompileShader(id); // Compile our shader

    // ERROR HANDLING
    int result;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result); // Basically what is the compilation status of shader id

    if (!result) {
        int length;   // Creating a variable for error message length
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);       // Returns how long the message is
        char* message = (char*)alloca(length * sizeof(char)); // Allocating memory for the error message
        glGetShaderInfoLog(id, length, &length, message);     // Getting the actual error message
        std::cout << "Failed to compile shader: " << (type == GL_VERTEX_SHADER ? "vertex" : "fragment" ) << "\n";
        std::cout << message << std::endl;
        glDeleteShader(id);
        return 0;
    }

    return id;
}

static unsigned int CreateShader(const std::string& vertexShader, const std::string& fragmentShader) 
{
    unsigned int program = glCreateProgram(); // Returns a uint object called program, a program essentially 
                                              // is like an object that can link shader programs
    unsigned int vs = CompileShader(GL_VERTEX_SHADER, vertexShader);
    unsigned int fs = CompileShader(GL_FRAGMENT_SHADER, fragmentShader);

    glAttachShader(program, vs); // Attaches the shader to the provided program pbject
    glAttachShader(program, fs); // Attaches the shader to the provided program pbject
    glLinkProgram(program);      // Links the program object with the shaders
    glValidateProgram(program);  // Validates if the given program object can run 

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

int main(void)
{
    GLFWwindow* window;
    
    /* Initialize the library */
    if (!glfwInit())
        return -1;

    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(700, 700, "Hello World", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwSwapInterval(1); // Enable VSync

    // This must be called after the GLFW Window has been initialized, and only after initiliazation
    // you can use the GL functions
    glewInit();

    glEnable(GL_DEPTH_TEST);

    float positions[] = {
        -0.5f, -0.5f, -0.5f,        0.3f, 0.5f, 0.12f,
         0.5f, -0.5f, -0.5f,        0.7f, 0.12f, 0.01f, 
         0.5f,  0.5f, -0.5f,        1.0f, 0.0f, 0.7f, 
        -0.5f,  0.5f, -0.5f,        0.0f, 1.0f, 0.9f, 
        -0.5f,  0.5f,  0.5f,        0.7f, 0.7f, 0.6f,
        -0.5f, -0.5f,  0.5f,        0.9f, 0.4f, 0.0f,
         0.5f, -0.5f,  0.5f,        0.4f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,        1.0f, 1.0f, 1.0f
    };

    unsigned int indices[] = {
        // Front (-Z)
        0, 1, 2,
        2, 3, 0,

        // Right (+X)
        1, 6, 7,
        7, 2, 1,

        // Back (+Z)
        5, 4, 7,
        7, 6, 5,

        // Left (-X)
        0, 3, 4,
        4, 5, 0,

        // Bottom (-Y)
        0, 5, 6,
        6, 1, 0,

        // Top (+Y)
        3, 2, 7,
        7, 4, 3
    };

    unsigned int VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    unsigned int VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, (sizeof(positions)/sizeof(float))*sizeof(float), positions, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3*sizeof(float)));

    unsigned int IBO;
    glGenBuffers(1, &IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices)/sizeof(int) * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    const std::string vertexShader = loadVertexShader();
    const std::string fragmentShader = loadFragmentShader();

    unsigned int shader = CreateShader(vertexShader, fragmentShader);
    glUseProgram(shader);


    // Perspective and coordinate system
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);

    projection = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 100.0f);
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -5.0f));

    unsigned int u_model = glGetUniformLocation(shader, "model");
    unsigned int u_view = glGetUniformLocation(shader, "view");
    unsigned int u_projection = glGetUniformLocation(shader, "projection");

    view = glm::lookAt(cameraPos, cameraPos + cameraFront, WORLD_UP);

    glUniformMatrix4fv(u_model, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(u_view, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(u_projection, 1, GL_FALSE, glm::value_ptr(projection));

    glfwSetCursorPosCallback(window, mouse_callback);
    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {

        /* Render here */
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glBindVertexArray(VAO);

        keyboard_input(window);
        
        view = glm::lookAt(cameraPos, cameraPos + cameraFront, WORLD_UP);
        glUniformMatrix4fv(u_view, 1, GL_FALSE, glm::value_ptr(view));

        glDrawElements(GL_TRIANGLES, sizeof(indices)/sizeof(int), GL_UNSIGNED_INT, nullptr);

        /* Swap front and back buffers */
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

bool firstMouse = true;
void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    const float SENSTIVITY = 0.1f;
    yoffset *= SENSTIVITY;
    xoffset *= SENSTIVITY;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));

    direction = glm::normalize(direction);
    cameraFront = direction;
    cameraDir = glm::normalize(cameraFront - cameraPos);
    cameraRight = glm::normalize(glm::cross(cameraDir, WORLD_UP));
}

void keyboard_input(GLFWwindow *window)
{

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        cameraPos += CAM_SPEED*cameraFront;
        camLookat += CAM_SPEED*cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        cameraPos -= CAM_SPEED*cameraFront;
        camLookat -= CAM_SPEED*cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        cameraPos -= CAM_SPEED*cameraRight;
        camLookat -= CAM_SPEED*cameraRight;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        cameraPos += CAM_SPEED*cameraRight;
        camLookat += CAM_SPEED*cameraRight;
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        cameraPos += CAM_SPEED*WORLD_UP;
        camLookat += CAM_SPEED*WORLD_UP;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    {
        cameraPos -= CAM_SPEED*WORLD_UP;
        camLookat -= CAM_SPEED*WORLD_UP;
    }

}