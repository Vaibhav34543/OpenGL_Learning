#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>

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
    window = glfwCreateWindow(640, 480, "Hello World", NULL, NULL);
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

    float positions[] = {
        -0.5f, -0.5f,
         0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f,  0.5f
    };

    unsigned int indices[] = {
        0, 1, 2,
        2, 3, 0
    };

    unsigned int buffer;          // We don't Initialize with a value because the function WILL write a value for it.
    glGenBuffers(1, &buffer);     // Generates buffer object IDs for you for multiple buffers you can use an array of buffer[]
    glBindBuffer(GL_ARRAY_BUFFER, buffer);    // Select this buffer FOR NOW to use or perform this partifcular task
    glBufferData(GL_ARRAY_BUFFER, 12 * sizeof(float), positions, GL_STATIC_DRAW);
    // Initiliazes the data to the buffer you just "Binded". Docs.gl documentation has all the uses for STATIC DYNAMIC DRAW etc.

    // OPEN_GL Calls things like position, color, textures etc as vertex attributes
    glEnableVertexAttribArray(0); // Enable a vertex attrib array slot "0", its like index in lists
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, 0);
    // Defines data for the vertex attribute provided
    // The first one is the vertex attrib index, second being the number of values per attrib, data type
    // is it normalized or not, strides (like the step in range functions) in bytes, offset or starting index) 

    glBindBuffer(GL_ARRAY_BUFFER, 0); // Unbinds whatever buffer is currently binded (like deselect a selection)

    // Index buffer
    unsigned int ibo;
    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), indices, GL_STATIC_DRAW);
    // We don't need to know how data is to be specified in index buffers because
    // Open_GL Already knows it and it is in the for of triangles

    const std::string vertexShader = "#version 330 core\n\nlayout(location = 0) in vec4 position;\n\nvoid main () {\n    gl_Position = position;\n};\n";
    const std::string fragmentShader = "#version 330 core\nlayout(location = 0) out vec4 color;\nuniform vec4 u_color;\nvoid main() {\n    color = u_color;\n};\n";

    unsigned int shader = CreateShader(vertexShader, fragmentShader);
    glUseProgram(shader);

    // You can use uniforms only after the shaders have been binded
    int location = glGetUniformLocation(shader, "u_color");
    glUniform4f(location, 1.0f, 1.0f, 1.0f, 1.0f);

    float red = 0.0f;
    float increment = 0.01f;

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {
        /* Render here */
        glClear(GL_COLOR_BUFFER_BIT);

        if (red < 0.0f) increment =  0.01f;
        if (red > 1.0f) increment = -0.01f;

        glUniform4f(location, red, 1.0f, 1.0f, 1.0f);
        red += increment;

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        // the last parameter is like an offset

        /* Swap front and back buffers */
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
