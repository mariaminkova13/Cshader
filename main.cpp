#include <iostream>
#include <string>
#include <fstream>

#include <glad.h>
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#include <tchar.h>

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <shaderclass.h>

// TODO: do as resize?
// TODO fix stretching
// TODO move window creation stuff to another .cpp or .h

void processInput(GLFWwindow *window);

#define IDM_wireframe 1000
#define IDM_fog 1001
#define IDM_vig 1002
#define IDM_bloom 1003
#define IDM_3 1004
#define IDM_4 1005

WNDPROC g_prevWndProc;

const float sensitivity = 0.1f;
bool firstMouse = true;
float lastX, lastY, yaw, pitch;
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f; // Time of last frame

// exepath
std::string getExecutableDir()
{
     char path[MAX_PATH];
     DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
     if (length == 0 || length == MAX_PATH)
     {
          throw std::runtime_error("Failed to get executable path.");
     }

     std::string exePath(path);
     size_t pos = exePath.find_last_of("\\/");
     if (pos != std::string::npos)
     {
          return exePath.substr(0, pos);
     }
     return exePath; // fallback
}
std::string exeDir = getExecutableDir();

INT_PTR CALLBACK DialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
     switch (uMsg)
     {
     case WM_COMMAND:
          if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
          {
               EndDialog(hwndDlg, LOWORD(wParam));
               return TRUE;
          }
          break;
     case WM_CLOSE:
          EndDialog(hwndDlg, IDCANCEL);
          return TRUE;
     }
     return FALSE;
}

// Entry point
int settingDialog(HINSTANCE hinstance, const wchar_t *title)
{
     // Define a dialog template in memory
     // This is a DLGTEMPLATE followed by controls
     BYTE dlgTemplate[1024] = {0};
     DLGTEMPLATE *pDlg = (DLGTEMPLATE *)dlgTemplate;

     pDlg->style = WS_POPUP | WS_BORDER | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | WS_CAPTION;
     pDlg->cdit = 1; // number of controls
     pDlg->x = 10;
     pDlg->y = 10;
     pDlg->cx = 100;
     pDlg->cy = 50;

     BYTE *p = (BYTE *)(pDlg + 1);

     // No menu
     *(WORD *)p = 0;
     p += sizeof(WORD);
     // Default dialog class
     *(WORD *)p = 0;
     p += sizeof(WORD);
     // Title
     wcscpy((wchar_t *)p, title);
     p += (wcslen(title) + 1) * sizeof(wchar_t);

     // Align to DWORD boundary
     p = (BYTE *)(((ULONG_PTR)p + 3) & ~3);

     // Add an OK button control
     DLGITEMTEMPLATE *pItem = (DLGITEMTEMPLATE *)p;
     pItem->style = WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON;
     pItem->x = 30;
     pItem->y = 20;
     pItem->cx = 40;
     pItem->cy = 14;
     pItem->id = IDOK;
     pItem->dwExtendedStyle = 0;
     p += sizeof(DLGITEMTEMPLATE);

     // Class: button
     *(WORD *)p = 0xFFFF;
     p += sizeof(WORD);
     *(WORD *)p = 0x0080;
     p += sizeof(WORD); // predefined button class

     // Text: "OK"
     const wchar_t okText[] = L"OK";
     wcscpy((wchar_t *)p, okText);
     p += (wcslen(okText) + 1) * sizeof(wchar_t);

     // No creation data
     *(WORD *)p = 0;
     p += sizeof(WORD);

     // Show the dialog
     DialogBoxIndirectParam(hinstance, (LPCDLGTEMPLATE)dlgTemplate, NULL, DialogProc, 0);

     return 0;
}

bool findMenuText(HMENU hMenu, UINT id, wchar_t *buf, int bufSize)
{
     int count = GetMenuItemCount(hMenu);
     for (int i = 0; i < count; i++)
     {
          HMENU sub = GetSubMenu(hMenu, i);
          if (sub)
          {
               if (findMenuText(sub, id, buf, bufSize))
                    return true;
          }
          else if (GetMenuItemID(hMenu, i) == id)
          {
               GetMenuStringW(hMenu, i, buf, bufSize, MF_BYPOSITION);
               return true;
          }
     }
     return false;
}

LRESULT CALLBACK
WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
     if (msg == WM_COMMAND)
     {
          HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtr(hwnd, GWLP_HINSTANCE));
          UINT id = LOWORD(wParam);
          switch (id)
          {
          case IDM_wireframe:
               GLint mode[2];
               glGetIntegerv(GL_POLYGON_MODE, mode);
               if (mode[0] == GL_LINE)
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
               else
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
               break;
          case IDM_fog:
          case IDM_bloom:
          case IDM_vig:
          {
               wchar_t menuText[256] = L"Settings";
               findMenuText(GetMenu(hwnd), id, menuText, 256);
               wchar_t title[256];
               swprintf(title, 256, L"%ls Settings", menuText);
               settingDialog(hInstance, title);
               break;
          }
          }
     }
     return CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
}

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
     glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
     if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
     {
          firstMouse = true; // reset so there's no jump when re-locking
          return;
     }

     if (firstMouse) // initially set to true
     {
          lastX = xpos;
          lastY = ypos;
          firstMouse = false;
     }

     float xoffset = xpos - lastX;
     float yoffset = lastY - ypos; // reversed since y-coordinates range from bottom to top
     lastX = xpos;
     lastY = ypos;

     xoffset *= sensitivity;
     yoffset *= sensitivity;

     yaw += xoffset;
     pitch += yoffset;

     if (pitch > 89.0f)
          pitch = 89.0f;
     if (pitch < -89.0f)
          pitch = -89.0f;

     glm::vec3 direction;
     direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
     direction.y = sin(glm::radians(pitch));
     direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
     cameraFront = glm::normalize(direction);
};

void attachMenu(HWND hwnd)
{
     HMENU menubar = CreateMenu();
     HMENU subMenu = CreatePopupMenu();

     AppendMenuW(menubar, MF_STRING, IDM_wireframe, L"Toggle wireframe");
     AppendMenuW(menubar, MF_POPUP, IDM_fog, L"Fog");
     AppendMenuW(menubar, MF_POPUP, (UINT_PTR)subMenu, L"Post-Processing");
     AppendMenuW(subMenu, MF_STRING, IDM_vig, L"Vignette");
     AppendMenuW(subMenu, MF_STRING, IDM_3, L"Darkness Effects");
     AppendMenuW(subMenu, MF_STRING, IDM_bloom, L"Bloom");
     AppendMenuW(subMenu, MF_STRING, IDM_3, L"Chromatic Aberration");

     SetMenu(hwnd, menubar);

     // Subclass to receive WM_COMMAND
     g_prevWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
}

void makeTexture(const char *path)
{
     int width, height, nrChannels;
     unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 0);
     if (data)
     {
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
          glGenerateMipmap(GL_TEXTURE_2D);
     }
     else
     {
          std::cout << "Failed to load texture" << std::endl;
     }
     stbi_image_free(data);
}

int main()
{
     glfwInit();
     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

     // glfw window creation
     GLFWwindow *window = glfwCreateWindow(1200, 1000, "sadgrl_07's beautiful stylized shader", NULL, NULL);
     if (window == NULL)
     {
          std::cout << "Failed to create GLFW window" << std::endl;
          glfwTerminate();
          return -1;
     }

     glfwMakeContextCurrent(window);
     glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
     glfwSetCursorPosCallback(window, mouse_callback);
     glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

     // glad: load all OpenGL function pointers
     if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
     {
          std::cout << "Failed to initialize GLAD" << std::endl;
          return -1;
     }

     // menu
     HWND hwnd = glfwGetWin32Window(window);
     attachMenu(hwnd);
     HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtr(hwnd, GWLP_HINSTANCE));

     glEnable(GL_DEPTH_TEST);

     Shader ourShader((exeDir + "/shaders/vert.glsl").c_str(), (exeDir + "/shaders/frag.glsl").c_str());

     // set up vertex data (and buffer(s)) and configure vertex attributes
     float vertices[] = {
         -0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
         0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
         0.5f, 0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
         0.5f, 0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
         -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
         -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,

         -0.5f, -0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
         0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
         0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
         0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
         -0.5f, 0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
         -0.5f, -0.5f, 0.5f, 0.0f, 0.0f, 1.0f, .0f, 0.0f,

         -0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
         -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
         -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f,
         -0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
         -0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f,

         0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
         0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
         0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f,
         0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
         0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f,

         -0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
         0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
         0.5f, -0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f,
         0.5f, -0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
         -0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f,

         -0.5f, 0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
         0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
         0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f,
         0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
         -0.5f, 0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         -0.5f, 0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f};
     unsigned int indices[] = {
         //     0, 1, 3, // first triangle
         //     1, 2, 3  // second triangle
     };

     glm::vec3 cubePositions[] = {
         glm::vec3(0.0f, 0.0f, 0.0f),
         glm::vec3(2.0f, 5.0f, -15.0f),
         glm::vec3(-1.5f, -2.2f, -2.5f),
         glm::vec3(-3.8f, -2.0f, -12.3f),
         glm::vec3(2.4f, -0.4f, -3.5f),
         glm::vec3(-1.7f, 3.0f, -7.5f),
         glm::vec3(1.3f, -2.0f, -2.5f),
         glm::vec3(1.5f, 2.0f, -2.5f),
         glm::vec3(1.5f, 0.2f, -1.5f),
         glm::vec3(-1.3f, 1.0f, -1.5f)};

     unsigned int VBO, VAO, EBO;
     glGenVertexArrays(1, &VAO);
     glGenBuffers(1, &VBO);
     glGenBuffers(1, &EBO);

     glBindVertexArray(VAO);

     glBindBuffer(GL_ARRAY_BUFFER, VBO);
     glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

     // pos attrib
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);

     // color attribute
     glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
     glEnableVertexAttribArray(1);

     // texture coord attrib
     glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));
     glEnableVertexAttribArray(2);

     glBindBuffer(GL_ARRAY_BUFFER, 0);
     glBindVertexArray(0);

     // texture
     unsigned int texture1, texture2;
     // texture 1
     // ---------
     glGenTextures(1, &texture1);
     glBindTexture(GL_TEXTURE_2D, texture1);
     // set the texture wrapping parameters
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // set texture wrapping to GL_REPEAT (default wrapping method)
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
     // set texture filtering parameters
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     // load image, create texture and generate mipmaps
     int width, height, nrChannels;
     stbi_set_flip_vertically_on_load(true); // tell stb_image.h to flip loaded texture's on the y-axis.
     // The FileSystem::getPath(...) is part of the GitHub repository so we can find files on any IDE/platform; replace it with your own image path.
     unsigned char *data = stbi_load((exeDir + "/textures/container.jpg").c_str(), &width, &height, &nrChannels, 0);
     if (data)
     {
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
          glGenerateMipmap(GL_TEXTURE_2D);
     }
     else
     {
          std::cout << "Failed to load texture" << std::endl;
     }
     stbi_image_free(data);
     // texture 2
     // ---------
     glGenTextures(1, &texture2);
     glBindTexture(GL_TEXTURE_2D, texture2);
     // set the texture wrapping parameters
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // set texture wrapping to GL_REPEAT (default wrapping method)
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
     // set texture filtering parameters
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     // load image, create texture and generate mipmaps
     data = stbi_load((exeDir + "/textures/awesomeface.png").c_str(), &width, &height, &nrChannels, 0);
     if (data)
     {
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
          glGenerateMipmap(GL_TEXTURE_2D);
     }
     else
     {
          std::cout << "Failed to load texture" << std::endl;
     }
     stbi_image_free(data);

     ourShader.use();

     glUniform1i(glGetUniformLocation(ourShader.ID, "texture1"), 0);
     ourShader.setInt("texture2", 1);

     // render loop
     while (!glfwWindowShouldClose(window))
     {
          processInput(window);

          // render
          glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
          glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, texture1);
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, texture2);

          ourShader.use();
          // glm::ortho(0.0f, 800.0f, 0.0f, 600.0f, 0.1f, 100.0f);
          glm::mat4 view = glm::mat4(1.0f);
          glm::mat4 model = glm::mat4(1.0f);
          const float radius = 10.0f;
          float camX = sin(glfwGetTime()) * radius;
          float camZ = cos(glfwGetTime()) * radius;
          view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
          ourShader.setMat4("view", view);

          model = glm::rotate(model, glm::radians(-55.0f), glm::vec3(1.0f, 0.0f, 0.0f));
          // note that we're translating the scene in the reverse direction of where we want to move
          // view = glm::translate(view, glm::vec3(0.0f, 0.0f, -3.0f));
          glm::mat4 projection;
          projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);

          int modelLoc = glGetUniformLocation(ourShader.ID, "model");
          glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
          int viewLoc = glGetUniformLocation(ourShader.ID, "view");
          glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
          int projectionLoc = glGetUniformLocation(ourShader.ID, "projection");
          glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

          // camera tilt
          yaw = -90.0f;
          glm::vec3 direction;
          direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
          direction.y = sin(glm::radians(pitch));
          direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

          glBindVertexArray(VAO);
          for (unsigned int i = 0; i < 10; i++)
          {
               glm::mat4 model = glm::mat4(1.0f);
               model = glm::translate(model, cubePositions[i]);
               float angle = 20.0f * i + (float)glfwGetTime() * 50.0f;
               model = glm::rotate(model, glm::radians(angle), glm::vec3(1.0f, 0.3f, 0.5f));
               ourShader.setMat4("model", model);

               glDrawArrays(GL_TRIANGLES, 0, 36);
          }
          // glBindVertexArray(0);

          float currentFrame = glfwGetTime();
          deltaTime = currentFrame - lastFrame;
          lastFrame = currentFrame;

          // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
          glfwSwapBuffers(window);
          glfwPollEvents();
     }

     glDeleteVertexArrays(1, &VAO);
     glDeleteBuffers(1, &VBO);
     glDeleteBuffers(1, &EBO);

     glfwTerminate();
     return 0;
}

// process all input
void processInput(GLFWwindow *window)
{
     bool escIsPressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
     int mouseState = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
     bool locked = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
     if (escIsPressed && GLFW_CURSOR_DISABLED)
     {
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
     }
     if (mouseState == GLFW_PRESS)
     {
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
     }

     float cameraSpeed = 2.5f * deltaTime;
     if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
          cameraPos += cameraSpeed * cameraFront;
     if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
          cameraPos -= cameraSpeed * cameraFront;
     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
          cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
          cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
}