#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"


const glm::vec3 ORIGIN(0.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

class Shader
{
private:
    static std::string loadShaderFile(const std::string& filepath)
    {
        std::ifstream file(filepath);
        std::stringstream buffer;

        buffer << file.rdbuf();
        std::string out = buffer.str();

        return out;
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
public:
    unsigned int shader;

    Shader(const std::string& vertexFilePath, const std::string& fragmentFilePath)
    {
        const std::string vertexCode = loadShaderFile(vertexFilePath);
        const std::string fragmentCode = loadShaderFile(fragmentFilePath);

        shader = CreateShader(vertexCode, fragmentCode);
    }

    void setM4(const std::string& uniform_name, glm::mat4& value)
    {
        unsigned int uniID = glGetUniformLocation(shader, uniform_name.c_str());
        glUniformMatrix4fv(uniID, 1, GL_FALSE, glm::value_ptr(value));
    }

    void use()
    {
        glUseProgram(shader);
    }
    void unuse()
    {
        glUseProgram(0);
    }

};

class Mesh
{
public:
    unsigned int VAO;
    unsigned int VBO;
    unsigned int IBO;

    Mesh(const std::vector<float>& vertexData, const std::vector<unsigned int>& indicesData)
    {
        glGenVertexArrays(1, &VAO);
        glBindVertexArray(VAO);

        glGenBuffers(1, &VBO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(float), vertexData.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &IBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indicesData.size() * sizeof(unsigned int), indicesData.data(), GL_STATIC_DRAW);

        glBindVertexArray(0);
    }

    void SetData(unsigned int index, unsigned int size, unsigned int stride, unsigned int offset = 0, GLboolean normalized = GL_FALSE)
    {
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        
        glEnableVertexAttribArray(index);
        glVertexAttribPointer(index, size, GL_FLOAT, normalized, stride * sizeof(float), (void*)(offset * sizeof(float)));

        glBindVertexArray(0);
    }

    void use()
    {
        glBindVertexArray(VAO);
    }

    void unuse()
    {
        glBindVertexArray(0);
    }
};

class Camera
{
public:
    float speed = 0.05f;
    float senstivity = 0.1f;

    glm::vec3 cameraPos;
    glm::vec3 camLookat = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraDir = glm::normalize(camLookat - cameraPos);
    glm::vec3 cameraRight = glm::cross(cameraDir, WORLD_UP);
    glm::vec3 cameraUp = glm::cross(cameraRight, cameraDir);
    glm::vec3 cameraFront = glm::cross(cameraUp, cameraRight);

    float lastX = 350;
    float lastY = 350;

    float yaw = 90.0f;
    float pitch = 0.0f;

    bool firstMouse = true;

    Camera(glm::vec3 coords)
    {
        cameraPos = coords;
    }

    glm::mat4 lookat(glm::vec3 position, glm::vec3 front)
    {
        glm::mat4 view = glm::mat4(1.0f);
        view = glm::lookAt(position, position + front, WORLD_UP);
        return view;
    }

    void KeyInputs(GLFWwindow *window)
    {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        {
            cameraPos += speed*cameraFront;
            camLookat += speed*cameraFront;
        }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        {
            cameraPos -= speed*cameraFront;
            camLookat -= speed*cameraFront;
        }
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        {
            cameraPos -= speed*cameraRight;
            camLookat -= speed*cameraRight;
        }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        {
            cameraPos += speed*cameraRight;
            camLookat += speed*cameraRight;
        }
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        {
            cameraPos += speed*WORLD_UP;
            camLookat += speed*WORLD_UP;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        {
            cameraPos -= speed*WORLD_UP;
            camLookat -= speed*WORLD_UP;
        }
    }

    void MouseInputs(GLFWwindow *window, double xpos, double ypos)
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

        yoffset *= senstivity;
        xoffset *= senstivity;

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
};

Camera cam(glm::vec3(0.0f, 0.0f, -5.0f));
void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    cam.MouseInputs(window, xpos, ypos);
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
    glfwSwapInterval(1);

    glewInit();

    glEnable(GL_DEPTH_TEST);

    std::vector<float> positions = {
        -0.5f, -0.5f, -0.5f,        0.3f, 0.5f, 0.12f,
         0.5f, -0.5f, -0.5f,        0.7f, 0.12f, 0.01f, 
         0.5f,  0.5f, -0.5f,        1.0f, 0.0f, 0.7f, 
        -0.5f,  0.5f, -0.5f,        0.0f, 1.0f, 0.9f, 
        -0.5f,  0.5f,  0.5f,        0.7f, 0.7f, 0.6f,
        -0.5f, -0.5f,  0.5f,        0.9f, 0.4f, 0.0f,
         0.5f, -0.5f,  0.5f,        0.4f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,        1.0f, 1.0f, 1.0f
    };

    std::vector<unsigned int> indices = {
        0, 1, 2,
        2, 3, 0,
        1, 6, 7,
        7, 2, 1,
        5, 4, 7,
        7, 6, 5,
        0, 3, 4,
        4, 5, 0,
        0, 5, 6,
        6, 1, 0,
        3, 2, 7,
        7, 4, 3  
    };

    Mesh Cube(positions, indices);
    Cube.SetData(0, 3, 6);
    Cube.SetData(1, 3, 6, 3);

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);
    glm::mat4 view = cam.lookat(cam.cameraPos, cam.cameraFront);

    projection = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 100.0f);

    Shader shader("vertexshader.txt", "fragmentshader.txt");
    shader.use();
    shader.setM4("model", model);
    shader.setM4("view", view);
    shader.setM4("projection", projection);

    glfwSetCursorPosCallback(window, mouseCallback);
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Cube.use();

        view = cam.lookat(cam.cameraPos, cam.cameraFront); 
        shader.setM4("view", view);

        cam.KeyInputs(window);

        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, nullptr);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
