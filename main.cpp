#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <windows.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <shaderclass.h>
#include <iostream>

// TODO: do as resize?

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void processInput(GLFWwindow *window);

#define IDM_1 1001
#define IDM_2 1002
#define IDM_3 1003
#define IDM_4 1004
WNDPROC g_prevWndProc;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
     if (msg == WM_COMMAND)
     {
          switch (LOWORD(wParam))
          {
          case IDM_1:
               break;
          case IDM_2:
               break;
          }
     }
     return CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
}

void attachMenu(HWND hwnd)
{
     HMENU menubar = CreateMenu();
     HMENU subMenu = CreatePopupMenu();

     AppendMenuW(menubar, MF_POPUP, IDM_1, L"Fog");
     AppendMenuW(menubar, MF_POPUP, IDM_1, L"Ambient Occlusion");
     AppendMenuW(menubar, MF_POPUP, (UINT_PTR)subMenu, L"Post-Processing");
     AppendMenuW(subMenu, MF_STRING, IDM_2, L"Vignette");
     AppendMenuW(subMenu, MF_STRING, IDM_3, L"Darkness Effects");
     AppendMenuW(subMenu, MF_STRING, IDM_3, L"Bloom");
     AppendMenuW(subMenu, MF_STRING, IDM_3, L"Chromatic Aberration");

     SetMenu(hwnd, menubar);

     // Subclass to receive WM_COMMAND
     g_prevWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
}

int main()
{
     glfwInit();
     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

     // glfw window creation
     GLFWwindow *window = glfwCreateWindow(1200, 1000, "OpenGL", NULL, NULL);
     if (window == NULL)
     {
          std::cout << "Failed to create GLFW window" << std::endl;
          glfwTerminate();
          return -1;
     }
     glfwMakeContextCurrent(window);
     glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

     // glad: load all OpenGL function pointers
     if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
     {
          std::cout << "Failed to initialize GLAD" << std::endl;
          return -1;
     }

     // menu
     HWND hwnd = glfwGetWin32Window(window);
     attachMenu(hwnd);

     Shader ourShader("shaders/vert.glsl", "shaders/frag.glsl");

     // set up vertex data (and buffer(s)) and configure vertex attributes
     float vertices[] = {
         0.5f, 0.5f, 0.0f,   // top right
         0.5f, -0.5f, 0.0f,  // bottom right
         -0.5f, -0.5f, 0.0f, // bottom left
         -0.5f, 0.5f, 0.0f   // top left
     };
     unsigned int indices[] = {
         0, 1, 3, // first triangle
         1, 2, 3  // second triangle
     };

     unsigned int VBO, VAO, EBO;
     glGenVertexArrays(1, &VAO);
     glGenBuffers(1, &VBO);

     glGenBuffers(1, &EBO);

     glBindVertexArray(VAO);

     glBindBuffer(GL_ARRAY_BUFFER, VBO);
     glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);

     // note that this is allowed, the call to glVertexAttribPointer registered VBO as the vertex attribute's bound vertex buffer object so afterwards we can safely unbind
     glBindBuffer(GL_ARRAY_BUFFER, 0);

     // You can unbind the VAO afterwards so other VAO calls won't accidentally modify this VAO, but this rarely happens. Modifying other
     // VAOs requires a call to glBindVertexArray anyways so we generally don't unbind VAOs (nor VBOs) when it's not directly necessary.
     glBindVertexArray(0);

     // wireframe
     glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

     // render loop
     while (!glfwWindowShouldClose(window))
     {
          // input
          processInput(window);

          // render
          glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
          glClear(GL_COLOR_BUFFER_BIT);

          ourShader.use();
          glBindVertexArray(VAO);
          glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
          // glBindVertexArray(0);

          // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
          glfwSwapBuffers(window);
          glfwPollEvents();
     }

     glDeleteVertexArrays(1, &VAO);
     glDeleteBuffers(1, &VBO);

     glfwTerminate();
     return 0;
}

// process all input
void processInput(GLFWwindow *window)
{
     if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
          glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
     glViewport(0, 0, width, height);
}