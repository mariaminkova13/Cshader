#include <iostream>
#include <string>
#include <fstream>
#include <cstdio>
#include <algorithm>
#include <thread>
#include <chrono>
#include <functional>
#include <vector>
#include <filesystem>

#include <string>
// using namespace std

#include <glad.h>
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#include <tchar.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdlib>
#include <ctime>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>

// Enum is not in older SDKs, so define the constant manually if missing.
// The DWM_WINDOW_CORNER_PREFERENCE enum type itself is already declared by dwmapi.h.
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

//config
unsigned int bloomBlurIterations = 10; //TODO affects performance so much
float sceneExposureMultiplier = 1.0;
unsigned int adjSpeed = 1.0;
glm::vec2 sceneExposureRange(0.2, 1.5);
float sceneExposure = 1.1;
float ambientBrightness = 0.2;
glm::vec3 fogColor(0.5f, 0.5f, 0.6f);
float fogDistance = 20.0;
float outlineWidthPixels = 1.5f;
float pixelScale = 2.5;
bool sharpUpscaleEnabled = false;

unsigned int SCR_WIDTH, SCR_HEIGHT, lowResWidth, lowResHeight, pixelFBO, pixelColorTexture, pixelRBO;
unsigned int pingpongFBO[2];
unsigned int pingpongBuffer[2];
unsigned int hdrFBO;
unsigned int colorBuffers[2];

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

#include <shaderclass.h>
#include <camera.h>
#include <shapes.h>

// TODO fix stretching
// TODO move window creation stuff to another .cpp or .h?

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void processInput(GLFWwindow *window);

unsigned int quadVAO;
void RenderQuad()
{
     glBindVertexArray(quadVAO);
     glDrawArrays(GL_TRIANGLES, 0, 6);
}

#define IDM_wireframe 1000
#define IDM_fog 1001
#define IDM_vig 1002
#define IDM_bloom 1003
#define IDM_pixel 1004
#define IDM_4 1005
#define IDM_lighting 1006

WNDPROC g_prevWndProc;
GLFWwindow *g_window = nullptr;
// Renders and presents one frame; assigned once GL setup finishes so WM_SIZE can force a redraw
std::function<void()> g_renderFrame;
bool showImGuiDemo = false;

Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
const float sensitivity = 0.1f;
bool firstMouse = true;
float lastX, lastY, yaw, pitch, currentFrame;
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f; // Time of last frame

glm::vec3 lightPos(1.2f, 1.0f, 2.0f);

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
     pDlg->cx = 300;
     pDlg->cy = 200;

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
     pItem->x = 120;
     pItem->y = 175;
     pItem->cx = 60;
     pItem->cy = 14;
     pItem->id = IDOK;
     pItem->dwExtendedStyle = 0;
     p += sizeof(DLGITEMTEMPLATE);

     // Class: button
     *(WORD *)p = 0xFFFF;
     p += sizeof(WORD);
     *(WORD *)p = 0x0080;
     p += sizeof(WORD); // predefined button class

     const wchar_t applyText[] = L"Apply";
     wcscpy((wchar_t *)p, applyText);
     p += (wcslen(applyText) + 1) * sizeof(wchar_t);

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

HWND hwnd;

std::string songsLocation = "/sound/";

// get all songs in folder with UTF-16
std::vector<std::filesystem::path> listSoundFiles(const std::string &dir)
{
     std::vector<std::filesystem::path> files;
     for (const auto &entry : std::filesystem::directory_iterator(dir))
     {
          if (entry.is_regular_file())
               files.push_back(entry.path());
     }
     return files;
}

std::vector<std::filesystem::path> songPaths = listSoundFiles(exeDir + songsLocation);

std::filesystem::path currentSongPath, prevSongPath;

void playRandomSongNow()
{
     if (prevSongPath.empty()) {
          currentSongPath = songPaths[rand() % songPaths.size()];
     }
     else {
          // songPaths but without the previously played song
          std::vector<std::filesystem::path> songPathsOptions = songPaths;
          auto new_end = std::remove(songPathsOptions.begin(), songPathsOptions.end(), prevSongPath);
          songPathsOptions.erase(new_end, songPathsOptions.end());

          currentSongPath = songPathsOptions[rand() % songPathsOptions.size()];
     }

     mciSendStringW(L"close bgmusic", NULL, 0, NULL);

     // use the wide MCI API with the path's native wstring so non-ASCII filenames
     // reach MCI unmodified instead of being downgraded to the ANSI codepage
     std::wstring openCommand = L"open \"" + currentSongPath.wstring() + L"\" type mpegvideo alias bgmusic";
     DWORD openResult = mciSendStringW(openCommand.c_str(), NULL, 0, NULL);
     std::wcerr << L"Now playing: " << currentSongPath.filename().wstring() << std::endl;
     if (openResult != 0)
     {
          wchar_t mciError[256];
          mciGetErrorStringW(openResult, mciError, 256);
          std::wcerr << L"Error: Could not open sound: " << mciError << std::endl;
          return;
     }

     DWORD playResult = mciSendStringW(L"play bgmusic notify", NULL, 0, hwnd);
     if (playResult != 0)
     {
          wchar_t mciError[256];
          mciGetErrorStringW(playResult, mciError, 256);
          std::wcerr << L"Error: Could not play sound: " << mciError << std::endl;
     }
     prevSongPath = currentSongPath;
}

void playRandomSong()
{
     int delaySeconds = (rand() % 5) + 1;
     std::thread([delaySeconds]() {
          srand(time(0));
          std::this_thread::sleep_for(std::chrono::seconds(delaySeconds));
          playRandomSongNow();
     }).detach();
}

LRESULT CALLBACK
WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
     switch (msg)
     {
     case WM_GETMINMAXINFO: // minimum window size
     {
          MINMAXINFO *mmi = (MINMAXINFO *)lParam;
          mmi->ptMinTrackSize.x = 1200;
          mmi->ptMinTrackSize.y = 1000;
          return 0;
     }
     case WM_SIZE:
     {
          // forward first so GLFW's own wndproc runs and fires framebuffer_size_callback
          LRESULT result = CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
          if (wParam != SIZE_MINIMIZED && g_renderFrame)
          {
               g_renderFrame();
               glfwSwapBuffers(g_window);
          }
          return result;
     }
     case MM_MCINOTIFY:
          if (wParam == MCI_NOTIFY_SUCCESSFUL)
          {
               playRandomSong();
          }
          break;
     }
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
          case IDM_lighting:
          case IDM_pixel:
          {
               // wchar_t menuText[256] = L"Settings";
               // findMenuText(GetMenu(hwnd), id, menuText, 256);
               // wchar_t title[256];
               // swprintf(title, 256, L"%ls settings...", menuText);
               // settingDialog(hInstance, title);
               showImGuiDemo = true;
               if (g_renderFrame)
               {
                    g_renderFrame();
                    glfwSwapBuffers(g_window);
               }
               break;
          }
          }
     }
     return CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
     glViewport(0, 0, width, height);
     SCR_WIDTH = width;
     SCR_HEIGHT = height;
     lowResWidth = SCR_WIDTH / pixelScale;
     lowResHeight = SCR_HEIGHT / pixelScale;

     // resize color buffer
     glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
     }

     //resize pixel buffer
     glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);
     glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glBindRenderbuffer(GL_RENDERBUFFER, pixelRBO);
     glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, lowResWidth, lowResHeight);

     //resize bloom buffer
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
     }

     glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void attachMenu(HWND hwnd)
{
     HMENU menubar = CreateMenu();
     HMENU subMenu = CreatePopupMenu();

     AppendMenuW(menubar, MF_STRING, IDM_wireframe, L"Toggle wireframe");
     AppendMenuW(menubar, MF_STRING, IDM_lighting, L"Lighting");
     AppendMenuW(menubar, MF_POPUP, IDM_fog, L"Fog");
     AppendMenuW(menubar, MF_POPUP, (UINT_PTR)subMenu, L"Post-Processing");
     AppendMenuW(subMenu, MF_STRING, IDM_pixel, L"Resolution");
     AppendMenuW(subMenu, MF_STRING, IDM_vig, L"Vignette");
     // AppendMenuW(subMenu, MF_STRING, IDM_3, L"Darkness Effects");
     AppendMenuW(subMenu, MF_STRING, IDM_bloom, L"Bloom");
     // AppendMenuW(subMenu, MF_STRING, IDM_3, L"Chromatic Aberration");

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

//TODO prevent overdraw with z-prepass or deferred rendering
//TODO ssao
//TODO IGN low step count raymarching (volumetric lighting)

int main()
{
     srand(time(0));

     glfwInit();
     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

     // glfw window creation
     GLFWwindow *window = glfwCreateWindow(1200, 1000, "𝖘𝖆𝖉𝖌𝖗𝖑_𝟎𝟕'𝖘 𝖇𝖊𝖆𝖚𝖙𝖎𝖋𝖚𝖑 𝖘𝖙𝖞𝖑𝖎𝖟𝖊𝖉 𝖘𝖍𝖆𝖉𝖊𝖗", NULL, NULL);
     g_window = window;
     hwnd = glfwGetWin32Window(window);

     // menu
     attachMenu(hwnd);
     HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtr(hwnd, GWLP_HINSTANCE));

     RECT clientRect;
     if (GetClientRect(hwnd, &clientRect))
     {
          SCR_WIDTH = clientRect.right - clientRect.left;
          SCR_HEIGHT = clientRect.bottom - clientRect.top;
     }
     else
     {
          std::cerr << "Failed to get client rect.\n";
     };

     lowResWidth = SCR_WIDTH / pixelScale;
     lowResHeight = SCR_HEIGHT / pixelScale;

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

     IMGUI_CHECKVERSION();
     ImGui::CreateContext();
     ImGui_ImplGlfw_InitForOpenGL(window, true);
     ImGui_ImplOpenGL3_Init("#version 460");

     //window corners
     DWM_WINDOW_CORNER_PREFERENCE preference = DWMWCP_ROUNDSMALL;
     DwmSetWindowAttribute(
         hwnd,
         DWMWA_WINDOW_CORNER_PREFERENCE,
         &preference,
         sizeof(preference));

     playRandomSong();

     glEnable(GL_DEPTH_TEST);
     glEnable(GL_STENCIL_TEST);

     Shader lightingShader("/shaders/vert.glsl", "/shaders/frag.glsl");
     Shader lightCubeShader("/shaders/vert.glsl", "/shaders/lightSource-frag.glsl");
     Shader pixelShader("/shaders/effects/screen.vert.glsl", "/shaders/effects/pixel.frag.glsl");
     Shader bloomShader("/shaders/effects/screen.vert.glsl", "/shaders/effects/hdr/bloom.frag.glsl");
     Shader blurShader("/shaders/effects/screen.vert.glsl", "/shaders/effects/blur.frag.glsl");
     Shader bloomBlendShader("/shaders/effects/screen.vert.glsl", "/shaders/effects/hdr/bloomBlend.frag.glsl");
     Shader vignetteShader("/shaders/effects/screen.vert.glsl", "/shaders/effects/vig.frag.glsl");
     Shader outlineShader("/shaders/effects/outline/outline.vert.glsl", "/shaders/effects/outline/singleColor.frag.glsl");

     glm::vec3 cubePositions[] = {
         glm::vec3(0.0f, 0.0f, -2.0f),
         glm::vec3(2.0f, 5.0f, -15.0f),
         glm::vec3(-1.5f, -2.2f, -2.5f),
         glm::vec3(-3.8f, -2.0f, -12.3f),
         glm::vec3(2.4f, -0.4f, -3.5f),
         glm::vec3(-1.7f, 3.0f, -7.5f),
         glm::vec3(1.3f, -2.0f, -2.5f),
         glm::vec3(1.5f, 2.0f, -2.5f),
         glm::vec3(1.5f, 0.2f, -1.5f),
         glm::vec3(-1.3f, 1.0f, -1.5f)};

     unsigned int VBO, cubeVAO, EBO;
     glGenVertexArrays(1, &cubeVAO);
     glGenBuffers(1, &VBO);
     glGenBuffers(1, &EBO);

     // upload vertex + index data
     glBindBuffer(GL_ARRAY_BUFFER, VBO);
     glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

     // cubeVAO
     glBindVertexArray(cubeVAO);
     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeIndices), cubeIndices, GL_STATIC_DRAW);
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);
     glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
     glEnableVertexAttribArray(1);

     // lightCubeVAO — same VBO, same position attrib
     unsigned int lightCubeVAO;
     glGenVertexArrays(1, &lightCubeVAO);
     glBindVertexArray(lightCubeVAO);
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);
     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

     glBindBuffer(GL_ARRAY_BUFFER, 0);
     glBindVertexArray(0);

     // sphere
     GenerateSphere(0.5f, 12, 12);

     unsigned int sphereVAO, sphereVBO, sphereNormalVBO, sphereEBO;
     glGenVertexArrays(1, &sphereVAO);
     glGenBuffers(1, &sphereVBO);
     glGenBuffers(1, &sphereNormalVBO);
     glGenBuffers(1, &sphereEBO);

     glBindVertexArray(sphereVAO);

     glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
     glBufferData(GL_ARRAY_BUFFER, sphereVertices.size() * sizeof(glm::vec3), sphereVertices.data(), GL_STATIC_DRAW);
     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
     glEnableVertexAttribArray(0);

     glBindBuffer(GL_ARRAY_BUFFER, sphereNormalVBO);
     glBufferData(GL_ARRAY_BUFFER, sphereNormals.size() * sizeof(glm::vec3), sphereNormals.data(), GL_STATIC_DRAW);
     glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
     glEnableVertexAttribArray(1);

     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphereIndices.size() * sizeof(unsigned int), sphereIndices.data(), GL_STATIC_DRAW);

     glBindBuffer(GL_ARRAY_BUFFER, 0);
     glBindVertexArray(0);

     // texture
     unsigned int texture1, texture2;
     // texture 1
     glGenTextures(1, &texture1);
     glBindTexture(GL_TEXTURE_2D, texture1);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     // load image, create texture and generate mipmaps
     int width, height, nrChannels;
     stbi_set_flip_vertically_on_load(true);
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
     glGenTextures(1, &texture2);
     glBindTexture(GL_TEXTURE_2D, texture2);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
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

     lightingShader.use();
     lightingShader.setVec3("fogColor", fogColor);
     lightingShader.setFloat("fogDistance", fogDistance);

     const float frustrumNear = 0.1f;
     const float frustrumFar = 100.0f;
     lightingShader.setVec2("nearFar", frustrumNear, frustrumFar);

     glUniform1i(glGetUniformLocation(lightingShader.ID, "texture1"), 0);
     lightingShader.setInt("texture2", 1);

     // glm::vec3 lightColor(0.8f, 0.75f, 0.663f);
     glm::vec3 lightColor(2.0f, 2.0f, 2.0f);
     lightingShader.setVec3("objectColor", 0.3f, 0.3f, 0.3f);
     lightingShader.setVec3("ambientColor", 0.0f, 0.0f, 1.0f);
     lightingShader.setFloat("ambientBrightness", ambientBrightness);
     lightingShader.setVec3("light.color", lightColor);
     lightingShader.setVec3("light.position", lightPos);
     lightingShader.setFloat("light.constant", 1.0f);
     lightingShader.setFloat("light.linear", 0.09f);
     lightingShader.setFloat("light.quadratic", 0.032f);

     lightCubeShader.use();
     lightCubeShader.setVec3("lightColor", lightColor);

     // pixelation post-processing

     float quadVertices[] = {
          // positions   // texCoords
          -1.0f, 1.0f, 0.0f, 1.0f,
          -1.0f, -1.0f, 0.0f, 0.0f,
          1.0f, -1.0f, 1.0f, 0.0f,

          -1.0f, 1.0f, 0.0f, 1.0f,
          1.0f, -1.0f, 1.0f, 0.0f,
          1.0f, 1.0f, 1.0f, 1.0f};

     unsigned int quadVBO;
     glGenVertexArrays(1, &quadVAO);
     glGenBuffers(1, &quadVBO);
     glBindVertexArray(quadVAO);
     glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
     glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
     glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
     glEnableVertexAttribArray(0);
     glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
     glEnableVertexAttribArray(1);
     glBindVertexArray(0);

     glGenFramebuffers(1, &pixelFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);

     glGenTextures(1, &pixelColorTexture);
     glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     if (sharpUpscaleEnabled){
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
     }
     else {
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
     }
     glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pixelColorTexture, 0);

     glGenRenderbuffers(1, &pixelRBO);
     glBindRenderbuffer(GL_RENDERBUFFER, pixelRBO);
     glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, lowResWidth, lowResHeight);
     glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, pixelRBO);

     // if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
     //      std::cout << "ERROR: pixelation framebuffer is not complete!" << std::endl;
     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     pixelShader.use();
     pixelShader.setInt("screenTexture", 0);

     glEnable(GL_DEPTH_TEST);
     glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

     glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

     bloomShader.use();
     bloomShader.setInt("screenTexture", 0);

     blurShader.use();
     blurShader.setInt("image", 0);

     bloomBlendShader.use();
     bloomBlendShader.setInt("scene", 0);
     bloomBlendShader.setInt("bloomBlur", 1);

     // bloom: floating point framebuffer to hold the scene color + bright-pass extraction
     glGenFramebuffers(1, &hdrFBO);
     glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
     glGenTextures(2, colorBuffers);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
          glTexImage2D(
              GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
          // attach texture to framebuffer
          glFramebufferTexture2D(
              GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, colorBuffers[i], 0);
     }
     unsigned int attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
     glDrawBuffers(2, attachments);

     if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
          std::cout << "ERROR: hdr framebuffer is not complete!" << std::endl;

     // bloom: ping-pong framebuffers used to blur the bright-pass buffer
     glGenFramebuffers(2, pingpongFBO);
     glGenTextures(2, pingpongBuffer);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
          glFramebufferTexture2D(
              GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pingpongBuffer[i], 0);

          if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
               std::cout << "ERROR: pingpong framebuffer is not complete!" << std::endl;
     }
     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     // renders and presents one frame; kept separate from the loop below so WM_SIZE can
     // call it directly while Windows' modal resize loop has the main loop frozen
     g_renderFrame = [&]()
     {
          // render the scene into the low-res framebuffer
          glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);
          glViewport(0, 0, lowResWidth, lowResHeight);
          glEnable(GL_DEPTH_TEST);
          glClearColor(0.286f, 0.369f, 0.361f, 1.0f); // bgcolor
          glClearColor(0.31f, 0.49f, 0.463f, 1.0f);
          // TODO why desaturated
          //  glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // bgcolor
          // TODO make the ambient light based on this
           glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, texture1);
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, texture2);

          lightingShader.use();

          glm::mat4 view = camera.GetViewMatrix();
          glm::mat4 model = glm::mat4(1.0f);

          // use the low-res buffer's own aspect ratio, not SCR_WIDTH/SCR_HEIGHT — lowResWidth/lowResHeight
          // are each truncated independently when SCR_WIDTH/SCR_HEIGHT don't divide evenly by pixelScale,
          // so their ratio can drift slightly from the full-res one, stretching everything rendered here
          glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), static_cast<float>(lowResWidth) / static_cast<float>(lowResHeight), frustrumNear, frustrumFar);

          int modelLoc = glGetUniformLocation(lightingShader.ID, "model");
          glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
          int viewLoc = glGetUniformLocation(lightingShader.ID, "view");
          glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
          int projectionLoc = glGetUniformLocation(lightingShader.ID, "projection");
          glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

          lightingShader.setVec3("viewPos", camera.Position);

          // write 1 into the stencil buffer wherever the outlined objects (cubes + sphere) are drawn
          glStencilFunc(GL_ALWAYS, 1, 0xFF);
          glStencilMask(0xFF);

          glBindVertexArray(cubeVAO);

          //the 10 cubes
          glm::mat4 cubeModels[10];
          for (unsigned int i = 0; i < 10; i++)
          {
               glm::mat4 model = glm::mat4(1.0f);
               model = glm::translate(model, cubePositions[i]);
               float angle = 20.0f * i + (float)glfwGetTime() * 50.0f;
               model = glm::rotate(model, glm::radians(angle), glm::vec3(1.0f, 0.3f, 0.5f));
               cubeModels[i] = model;
               lightingShader.setMat4("model", model);

               glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
          }
          // glBindVertexArray(0);

          // sphere
          glBindVertexArray(sphereVAO);
          model = glm::mat4(1.0f);
          model = glm::translate(model, glm::vec3(1.0f, 0.0f, 0.0f));
          model = glm::rotate(model, glm::radians(20.0f + (float)glfwGetTime() * 50.0f), glm::vec3(1.0f, 0.3f, 0.5f));
          glm::mat4 sphereModel = model;
          lightingShader.setMat4("model", model);

          glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);

          // camera cube is excluded from the outline, so don't let it write to the stencil buffer
          glStencilMask(0x00);
          lightCubeShader.use();
          lightCubeShader.setMat4("projection", projection);
          lightCubeShader.setMat4("view", view);
          model = glm::mat4(1.0f);
          model = glm::translate(model, lightPos);
          model = glm::scale(model, glm::vec3(0.2f)); // a smaller cube
          lightCubeShader.setMat4("model", model);

          glBindVertexArray(lightCubeVAO);
          glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

          // stencil outline: redraw the cubes + sphere in a solid color, pushed outward in
          // screen space by outline-vert.glsl, but only where the stencil buffer does NOT
          // already hold this frame's silhouette
          glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
          glStencilMask(0x00);

          //ssao
          // glGenTextures(1, &gPosition);
          // glBindTexture(GL_TEXTURE_2D, gPosition);
          // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
          // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
          // std::uniform_real_distribution<float> randomFloats(0.0, 1.0); // random floats between [0.0, 1.0]
          // std::default_random_engine generator;
          // std::vector<glm::vec3> ssaoKernel;
          // for (unsigned int i = 0; i < 64; ++i)
          // {
          //      glm::vec3 sample(
          //          randomFloats(generator) * 2.0 - 1.0,
          //          randomFloats(generator) * 2.0 - 1.0,
          //          randomFloats(generator));
          //      sample = glm::normalize(sample);
          //      sample *= randomFloats(generator);
          //      ssaoKernel.push_back(sample);
          // }

          // depth test stays on: the outline only shifts x/y in screen space (see
          // outline-vert.glsl), so its depth still matches the surface it came from,
          // which lets nearer objects like the light cube correctly occlude it
          outlineShader.use();
          outlineShader.setMat4("view", view);
          outlineShader.setMat4("projection", projection);
          outlineShader.setVec2("viewportSize", glm::vec2((float)lowResWidth, (float)lowResHeight));
          outlineShader.setFloat("outlineWidthPixels", outlineWidthPixels);
          outlineShader.setVec2("nearFar", frustrumNear, frustrumFar);
          outlineShader.setVec3("fogColor", fogColor);
          outlineShader.setFloat("ambientBrightness", ambientBrightness);
          outlineShader.setFloat("fogDistance", fogDistance);

          glBindVertexArray(cubeVAO);
          for (unsigned int i = 0; i < 10; i++)
          {
               outlineShader.setMat4("model", cubeModels[i]);
               glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
          }

          glBindVertexArray(sphereVAO);
          outlineShader.setMat4("model", sphereModel);
          glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);

          glStencilMask(0xFF);
          glStencilFunc(GL_ALWAYS, 1, 0xFF);

          // buffer while extracting the bright areas into colorBuffers[1] for bloom
          glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
          glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
          glDisable(GL_DEPTH_TEST);
          glClear(GL_COLOR_BUFFER_BIT);

          bloomShader.use();
          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
          RenderQuad();

          // blur the bright-pass buffer back and forth across the ping-pong buffers
          bool horizontal = true, first_iteration = true;
          blurShader.use();
          for (unsigned int i = 0; i < bloomBlurIterations; i++)
          {
               glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]);
               blurShader.setInt("horizontal", horizontal);
               glBindTexture(
                   GL_TEXTURE_2D, first_iteration ? colorBuffers[1] : pingpongBuffer[!horizontal]);
               RenderQuad();
               horizontal = !horizontal;
               if (first_iteration)
                    first_iteration = false;
          }

          // composite the scene + blurred bloom back onto the screen
          glBindFramebuffer(GL_FRAMEBUFFER, 0);
          glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
          glClear(GL_COLOR_BUFFER_BIT);

          // slow eye adaptation FIXME
          // glActiveTexture(GL_TEXTURE0);
          // glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);

          // glGenerateMipmap(GL_TEXTURE_2D); // Generate mipmaps every frame
          // glm::vec3 luminescence;
          // glGetTexImage(GL_TEXTURE_2D, 10, GL_RGB, GL_FLOAT, &luminescence);                                // Read the value from the lowest mip level
          // const float lum = 0.2126f * luminescence.r + 0.7152f * luminescence.g + 0.0722f * luminescence.b; // Calculate a weighted average

          // const float adjSpeed = 0.05f;
          // sceneExposure = glm::mix(sceneExposure, 0.5f / lum * sceneExposureMultiplier, adjSpeed); // Gradually adjust the exposure
          // sceneExposure = glm::clamp(sceneExposure, sceneExposureRange.x, sceneExposureRange.y);  // Don't let it go over or under a specified min/max range

          bloomBlendShader.use();
          bloomBlendShader.setFloat("uExposure", sceneExposure);
          glActiveTexture(GL_TEXTURE0);
          glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);
          glActiveTexture(GL_TEXTURE1);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[!horizontal]);
          RenderQuad();

          // vignette
          vignetteShader.use();
          glEnable(GL_BLEND);
          glBlendFunc(GL_DST_COLOR, GL_ZERO);
          glDrawArrays(GL_TRIANGLES, 0, 6);
          glDisable(GL_BLEND);

          ImGui_ImplOpenGL3_NewFrame();
          ImGui_ImplGlfw_NewFrame();
          ImGui::NewFrame();

          if (showImGuiDemo)
               ImGui::ShowDemoWindow(&showImGuiDemo);

          ImGui::Render();
          ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
     };

     // render loop
     while (!glfwWindowShouldClose(window))
     {
          currentFrame = (float)glfwGetTime();
          deltaTime = currentFrame - lastFrame;
          lastFrame = currentFrame;

          processInput(window);
          g_renderFrame();

          glfwSwapBuffers(window);
          glfwPollEvents();
     }

     g_renderFrame = nullptr;

     // clean up
     glDeleteVertexArrays(1, &cubeVAO);
     glDeleteVertexArrays(1, &lightCubeVAO);
     glDeleteVertexArrays(1, &sphereVAO);
     glDeleteBuffers(1, &VBO);
     glDeleteBuffers(1, &EBO);
     glDeleteBuffers(1, &sphereVBO);
     glDeleteBuffers(1, &sphereEBO);

     glDeleteVertexArrays(1, &quadVAO);
     glDeleteBuffers(1, &quadVBO);
     glDeleteFramebuffers(1, &pixelFBO);
     glDeleteTextures(1, &pixelColorTexture);
     glDeleteRenderbuffers(1, &pixelRBO);

     glDeleteFramebuffers(1, &hdrFBO);
     glDeleteTextures(2, colorBuffers);
     glDeleteFramebuffers(2, pingpongFBO);
     glDeleteTextures(2, pingpongBuffer);

     mciSendStringW(L"close bgmusic", NULL, 0, NULL);

     ImGui_ImplOpenGL3_Shutdown();
     ImGui_ImplGlfw_Shutdown();
     ImGui::DestroyContext();

     glfwTerminate();
     return 0;
}

// process all input
void processInput(GLFWwindow *window)
{
     bool escIsPressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
     int mouseState = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
     bool locked = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
     if (escIsPressed && locked)
     {
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
     }
     if (mouseState == GLFW_PRESS && !locked)
     {
          double x, y;
          glfwGetCursorPos(window, &x, &y);
          lastX = (float)x;
          lastY = (float)y;
          firstMouse = false;
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
     }

     if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
          camera.ProcessKeyboard(FORWARD, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
          camera.ProcessKeyboard(BACKWARD, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
          camera.ProcessKeyboard(LEFT, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
          camera.ProcessKeyboard(RIGHT, deltaTime);
     
     static bool shiftWasPressed = false;
     bool shiftPressed = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
     if (shiftPressed && !shiftWasPressed)
          camera.IncreaseSpeed();
     if (!shiftPressed)
          camera.ResetSpeed();
     shiftWasPressed = shiftPressed;
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn)
{
     if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
          return;
     float xpos = static_cast<float>(xposIn);
     float ypos = static_cast<float>(yposIn);

     if (firstMouse)
     {
          lastX = xpos;
          lastY = ypos;
          firstMouse = false;
     }

     float xoffset = xpos - lastX;
     float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

     lastX = xpos;
     lastY = ypos;

     camera.ProcessMouseMovement(xoffset, yoffset);
}