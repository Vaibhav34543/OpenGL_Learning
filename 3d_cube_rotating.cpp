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
    window = glfwCreateWindow(640, 640, "Hello World", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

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
        0, 1, 2,
        2, 3, 0,
        1, 6, 5,
        0, 5, 1,
        4, 5, 6,
        7, 4, 6,
        2, 3, 4,
        4, 7, 2,
        2, 7, 6,
        1, 2, 6,
        0, 3, 4,
        3, 4, 5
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

    // const std::string vertexShader = "#version 330 core\n\nlayout(location = 0) in vec4 position;\nlayout(location = 1) in vec4 color;\nout vec4 o_color;\n\nvoid main () {\n\n    gl_Position = position;\no_color = color;\n\n};\n";
    // const std::string fragmentShader = "#version 330 core\n\nin vec4 o_color;;\n\nout vec4 color;\n\nvoid main() {\n\n    color = o_color;\n\n};\n";

    const std::string vertexShader = loadVertexShader();
    const std::string fragmentShader = loadFragmentShader();

    unsigned int shader = CreateShader(vertexShader, fragmentShader);
    glUseProgram(shader);


    // Perspective and coordinate system
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);

    projection = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 100.0f);
    model = glm::rotate(model, glm::radians(55.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -3.0f));

    unsigned int u_model = glGetUniformLocation(shader, "model");
    unsigned int u_view = glGetUniformLocation(shader, "view");
    unsigned int u_projection = glGetUniformLocation(shader, "projection");

    glUniformMatrix4fv(u_model, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(u_view, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(u_projection, 1, GL_FALSE, glm::value_ptr(projection));

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {
        /* Render here */
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glBindVertexArray(VAO);

        glDrawElements(GL_TRIANGLES, sizeof(indices)/sizeof(int), GL_UNSIGNED_INT, nullptr);

        model = glm::rotate(model, glm::radians(0.5f), glm::vec3(1.0f, 0.5f, 0.0f));
        glUniformMatrix4fv(u_model, 1, GL_FALSE, glm::value_ptr(model));

        /* Swap front and back buffers */
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
